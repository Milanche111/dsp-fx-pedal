#pragma once

#include <algorithm>

#include "Effect.h"
#include <cstddef>
#include <vector>

constexpr float MAXDELAYTIME = 5.0f;

class Delay : public Effect {
  public:
    explicit Delay(float sampleRate = 48000.0f, float delayTime = 0.3f, float feedback = 0.3f,
                   float mix = 0.5f) {
        setSampleRate(sampleRate);
        setDelayTime(delayTime);
        setFeedback(feedback);
        setMix(mix);
        m_writeIndex = 0;
    }

    void setDelayTime(float delayTime) {
        m_delayTime = std::clamp(delayTime, 0.001f, MAXDELAYTIME);
        m_delaySamples = static_cast<int>(m_delayTime * m_sampleRate);
    }
    float getDelayTime() const { return m_delayTime; }
    void setFeedback(float feedback) { m_feedback = std::clamp(feedback, 0.0f, 0.95f); }
    float getFeedback() const { return m_feedback; }
    void setMix(float mix) { m_mix = std::clamp(mix, 0.0f, 1.0f); }
    float getMix() const { return m_mix; }
    void setSampleRate(float sampleRate) override {
        m_sampleRate = sampleRate;
        m_delaySamples = static_cast<int>(m_delayTime * m_sampleRate);
        m_buffer = std::vector<float>(static_cast<int>(MAXDELAYTIME * m_sampleRate) + 1, 0.0f);
        m_writeIndex = 0;
    };
    float getSampleRate() const { return m_sampleRate; }

    float process(float input) override {
        int readIndex = m_writeIndex - m_delaySamples;
        if (readIndex < 0) {
            readIndex += m_buffer.size();
        }

        float delayed = m_buffer[readIndex];

        m_buffer[m_writeIndex] = input + delayed * m_feedback;

        m_writeIndex = (m_writeIndex + 1) % m_buffer.size();

        return (1.0f - m_mix) * input + m_mix * delayed;
    }

    void reset() override {
        std::fill(m_buffer.begin(), m_buffer.end(), 0.0f);
        m_writeIndex = 0;
    }

  private:
    std::vector<float> m_buffer;
    int m_delaySamples = 0;
    int m_writeIndex = 0;
    float m_sampleRate = 48000.0f;
    float m_delayTime = 0.3f;
    float m_feedback = 0.3f;
    float m_mix = 0.5f;
};
