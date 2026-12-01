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

void data_callback(ma_device* device, void* output, const void* input, ma_uint32 frameCount) {
    SineOsc* osc = static_cast<SineOsc*>(device->pUserData);
    float* out = static_cast<float*>(output);

    for(ma_uint32 i = 0; i < frameCount; i++)
    {
        out[i] = osc->next() * 0.2f;
    }

    (void)input;
}

int main() {
    SineOsc oscilator(48000.0f, 440.0f);

    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.sampleRate = 48000.0f;
    config.playback.format = ma_format_f32;
    config.playback.channels = 1;
    config.dataCallback = data_callback;
    config.pUserData = &oscilator;

    ma_device device;
    ma_device_init(NULL, &config, &device);

    ma_result result = ma_device_start(&device);

    std::cout << "miniaudio start result: " << result << "\n";

    std::cin.get();

    ma_device_uninit(&device);

    return 0;
}

