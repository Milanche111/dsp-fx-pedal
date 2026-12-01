#include <cstdio>
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <cmath>
#include <iostream>
#include <algorithm>
#include <vector>

constexpr float PI    = 3.14159265358979323846f;
constexpr float TWOPI = 2.0f * PI;

class SineOsc {
public:
    explicit SineOsc(float sampleRate = 48000.0f, float freq = 440.0f)
    : m_sampleRate(sampleRate) {
        setFreq(freq);
      }

    float next() {
        float phase = m_phase;
        m_phase += m_phaseIncrement;
        if (m_phase >= 1.0f)
            m_phase -= 1.0f;
        return std::sin(phase * TWOPI);
    }

    void setFreq(float freq) {
        m_freq = std::clamp(freq, 0.0f, m_sampleRate * 0.5f); //[0, Nyquist]
        m_phaseIncrement = m_freq / m_sampleRate;
    }
    float getFreq() const {
        return m_freq;
    }

    void setSampleRate(float sampleRate) {
        m_sampleRate = sampleRate;
        setFreq(m_freq);
    }
    float getSampleRate() const {
        return m_sampleRate;
    }

private:
    float m_sampleRate;
    float m_freq = 0;
    float m_phaseIncrement = 0;
    float m_phase = 0;

};

class Effect {
public:
    virtual ~Effect() = default;

    explicit Effect(float sampleRate = 48000.0f) : m_sampleRate(sampleRate) {}

    virtual float process(float input) = 0;
    virtual void setSampleRate(float sampleRate) {
        m_sampleRate = sampleRate;
    }
    virtual void reset() {}

    void setBypass(bool bypass) {
        m_bypass = bypass;
    }
    bool isBypassed() const {
        return m_bypass;
    }

    float apply(float input) {
        if(m_bypass) {
            return input;
        }
        else {
            return process(input);
        }
    }

private:
    bool m_bypass = false;
protected: 
    float m_sampleRate = 48000.0f;
};

class Tremolo : public Effect {
public:
    explicit Tremolo(float depth = 0.5f, float sampleRate = 48000.0f,float rate = 4.0f)
    : Effect(sampleRate), m_lfo(sampleRate, rate) {
        setDepth(depth);
    }
    
    void setRate(float rate) {
        m_lfo.setFreq(rate);
    }
    float getRate() const {
        return m_lfo.getFreq();
    }
    void setSampleRate(float sampleRate) override {
        m_lfo.setSampleRate(sampleRate);
    }
    float getSampleRate() const {
        return m_lfo.getSampleRate();
    }
    void setDepth(float depth) {
        m_depth = std::clamp(depth, 0.0f, 1.0f);
    }
    float getDepth() const {
        return m_depth;
    }

    float process(float input) override {
        float normalized_lfo = (m_lfo.next() + 1.0f) / 2.0f;
        float effect_gain = 1.0f - m_depth * (1-normalized_lfo);
        return effect_gain * input;
    }

private:
    SineOsc m_lfo;
    float m_depth;
};

enum class ClipMode {
    Soft, Hard
};

class Overdrive : public Effect {
public:
    explicit Overdrive(ClipMode clipMode = ClipMode::Soft, float drive = 5.0f, float level = 0.5f) 
    : m_clipMode(clipMode) {
        setDrive(drive);
        setLevel(level);
    }

    void setClipMode(ClipMode clipMode) {
        m_clipMode = clipMode;
    }
    ClipMode getClipMode() const {
        return m_clipMode;
    }
    void setDrive(float drive) {
        m_drive = std::clamp(drive, 1.0f, 50.0f);
    }
    float getDrive() const {
        return m_drive;
    }
    void setLevel(float level) {
        m_level = std::clamp(level, 0.0f, 1.0f);
    }
    float getLevel() const {
        return m_level;
    }

    float process(float input) override {
        if(m_clipMode == ClipMode::Hard) {
            return std::clamp(m_drive * input, -1.0f, 1.0f) * m_level;
        }
        else{
            return std::tanh(m_drive * input) * m_level;
        }
    }

private:
    ClipMode m_clipMode;
    float m_drive;
    float m_level;
};

class LowPassFilter : public Effect {
public:
    explicit LowPassFilter(float sampleRate = 48000.0f, float cutoff = 4000.0f) 
    : Effect(sampleRate) {
        setCutoff(cutoff);
    }

    void setCutoff(float cutoff) {
        m_cutoff = std::clamp(cutoff, 20.0f, m_sampleRate * 0.5f);
        m_alpha = 1.0f - std::exp(-TWOPI * m_cutoff / m_sampleRate);
    }
    float getCutoff() const {
        return m_cutoff;
    }
    void setSampleRate(float sampleRate) override {
        m_sampleRate = sampleRate;
        setCutoff(m_cutoff);
    }
    float getSampleRate() const {
        return m_sampleRate;
    }

    void reset() override {
        m_prevOut = 0.0f;
    }

    float process(float input) override {
        float output = m_prevOut + m_alpha * (input - m_prevOut);
        m_prevOut = output;
        return output;
    }

private:
    float m_cutoff;
    float m_alpha;
    float m_prevOut = 0.0f;
};

class EffectChain {
public:
    EffectChain(std::initializer_list<Effect*> effects = {}) {
        for(Effect* effect : effects) {
            addEffect(effect);
        }
    }

    void addEffect(Effect* effect) {
        if(effect != nullptr) {
            m_effects.push_back(effect);
        }
    }

    float apply(float input) {
        float output = input;
        for(Effect* effect: m_effects) {
            output = effect->apply(output);
        }
        return output;
    }

    void setSampleRate(float sampleRate) {
        for(Effect* effect: m_effects) {
            effect->setSampleRate(sampleRate);
        }
    }

    void reset() {
        for(Effect* effect: m_effects) {
            effect->reset();
        }
    }

private:
    std::vector<Effect*> m_effects;
};

struct AudioState {
    SineOsc osc;
    SineOsc fifth;
    EffectChain chain;
};

void data_callback(ma_device* device, void* output, const void* input, ma_uint32 frameCount) {
    AudioState* audioState = static_cast<AudioState*>(device->pUserData);
    float* out = static_cast<float*>(output);

    for(ma_uint32 i = 0; i < frameCount; i++)
    {
        out[i] = audioState -> chain.apply(0.5f * (audioState->osc.next() + audioState->fifth.next())) * 0.2f;
    }

    (void)input;
}

int main() {
    Tremolo trem(0.5f, 48000.0f, 4.0f);
    Overdrive od(ClipMode::Soft, 10.0f, 0.5f);
    LowPassFilter lpf(48000.0f, 4000.0f);
    AudioState audioState {
        SineOsc(48000.0f, 220.0f), SineOsc(48000.0f, 330.0f), EffectChain{&trem, &od, &lpf}
    };
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.sampleRate = 48000;
    config.playback.format = ma_format_f32;
    config.playback.channels = 1;
    config.dataCallback = data_callback;
    config.pUserData = &audioState;

    ma_device device;
    if(ma_device_init(NULL, &config, &device) != 0) {
        std::cerr << "miniaudio device init failed \n";
        return -1;
    }

    ma_result result = ma_device_start(&device);

    std::cout << "miniaudio start result: " << result << "\n";

    std::cin.get();

    ma_device_uninit(&device);

    return 0;
}

