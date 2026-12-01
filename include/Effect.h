#pragma once

class Effect {
public:
    explicit Effect(float sampleRate = 48000.0f)
    : m_sampleRate(sampleRate) {}

    virtual ~Effect() = default;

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
        if (m_bypass) {
            return input;
        }
        return process(input);
    }

private:
    bool m_bypass = false;

protected:
    float m_sampleRate = 48000.0f;
};
