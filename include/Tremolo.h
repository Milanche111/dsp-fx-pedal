#pragma once

#include <algorithm>

#include "Effect.h"
#include "SineOsc.h"

class Tremolo : public Effect {
public:
    explicit Tremolo(float depth = 0.5f, float sampleRate = 48000.0f, float rate = 4.0f)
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
        Effect::setSampleRate(sampleRate);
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
        float effect_gain = 1.0f - m_depth * (1.0f - normalized_lfo);
        return effect_gain * input;
    }

private:
    SineOsc m_lfo;
    float m_depth;
};
