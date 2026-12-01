#pragma once

#include <algorithm>
#include <cmath>

#include "DspConstants.h"
#include "Effect.h"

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
        Effect::setSampleRate(sampleRate);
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
