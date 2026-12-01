#pragma once

#include <algorithm>
#include <cmath>

#include "DspConstants.h"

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
        m_freq = std::clamp(freq, 0.0f, m_sampleRate * 0.5f); // [0, Nyquist]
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
