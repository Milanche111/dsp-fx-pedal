#include <cstdio>
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <cmath>
#include <iostream>
#include <algorithm>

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

class Tremolo {
public:
    explicit Tremolo(float depth = 0.5f, float sampleRate = 48000.0f,float rate = 4.0f)
    : m_lfo(sampleRate, rate) {
        setDepth(depth);
    }
    
    void setRate(float rate) {
        m_lfo.setFreq(rate);
    }
    float getRate() const {
        return m_lfo.getFreq();
    }
    void setSampleRate(float sampleRate) {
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

    float process(float input) {
        float normalized_lfo = (m_lfo.next() + 1.0f) / 2.0f;
        float effect_gain = 1.0f - m_depth * (1-normalized_lfo);
        return effect_gain * input;
    }

private:
    SineOsc m_lfo;
    float m_depth;
};

struct AudioState {
    SineOsc osc;
    Tremolo trem;
};

void data_callback(ma_device* device, void* output, const void* input, ma_uint32 frameCount) {
    AudioState* audioState = static_cast<AudioState*>(device->pUserData);
    float* out = static_cast<float*>(output);

    for(ma_uint32 i = 0; i < frameCount; i++)
    {
        out[i] = audioState->trem.process(audioState->osc.next()) * 0.2f;
    }

    (void)input;
}

int main() {
    AudioState audioState;
    audioState.osc = SineOsc(48000.0f, 440.0f);
    audioState.trem = Tremolo(0.8f, 48000.0f, 5.0f);
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.sampleRate = 48000.0f;
    config.playback.format = ma_format_f32;
    config.playback.channels = 1;
    config.dataCallback = data_callback;
    config.pUserData = &audioState;

    ma_device device;
    ma_device_init(NULL, &config, &device);

    ma_result result = ma_device_start(&device);

    std::cout << "miniaudio start result: " << result << "\n";

    std::cin.get();

    ma_device_uninit(&device);

    return 0;
}

