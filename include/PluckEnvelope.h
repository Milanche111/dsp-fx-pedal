#pragma once

#include <algorithm>
#include <cmath>

constexpr float LN = -6.907755f;

class PluckEnvelope {
  public:
    explicit PluckEnvelope(float sampleRate = 48000.0f,
                           float decay = 1.0f,    // seconds
                           float interval = 1.0f) // seconds
        : m_sampleRate(sampleRate) {
        setDecay(decay);
        setInterval(interval);
    }

    float next() {
        if (m_sampleCounter == 0) {
            m_value = 1.0f;
        }
        float ret_value = m_value;
        m_value *= m_decayCoeff;
        m_sampleCounter++;
        if (m_sampleCounter >= m_intervalSamples) {
            m_sampleCounter -= m_intervalSamples;
        }
        return ret_value;
    }

    void setDecay(float seconds) {
        m_decay = std::max(0.001f, seconds);
        m_decayCoeff = std::exp(LN / (m_decay * m_sampleRate));
    }
    float getDecay() const { return m_decay; } // seconds
    void setInterval(float seconds) {
        m_interval = std::max(0.001f, seconds);
        m_intervalSamples = static_cast<int>(m_interval * m_sampleRate);
    }
    float getInterval() const { return m_interval; } // seconds
    void setSampleRate(float sampleRate) {
        m_sampleRate = sampleRate;
        setDecay(m_decay);
        setInterval(m_interval);
    }
    float getSampleRate() const { return m_sampleRate; }

  private:
    float m_value = 1.0f;
    float m_sampleRate;
    float m_decay = 0.0f;
    float m_interval = 0.0f;
    float m_decayCoeff = 0.0f;
    int m_sampleCounter = 0;
    int m_intervalSamples = 0;
};
