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
        m_freq = std::clamp(freq, 0.0f, m_sampleRate * 0.5f);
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

int main() {
    SineOsc oscilator(48000.0f, 440.0f);

    for (int i = 0; i < 20; i++){
        std::cout << "Next value: " <<  oscilator.next() << "\n";
    }

    return 0;
}

