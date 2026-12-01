#pragma once

#include <algorithm>
#include <cmath>

#include "Effect.h"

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
        if (m_clipMode == ClipMode::Hard) {
            return std::clamp(m_drive * input, -1.0f, 1.0f) * m_level;
        }
        return std::tanh(m_drive * input) * m_level;
    }

private:
    ClipMode m_clipMode;
    float m_drive;
    float m_level;
};
