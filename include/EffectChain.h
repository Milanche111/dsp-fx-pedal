#pragma once

#include <initializer_list>
#include <vector>

#include "Effect.h"

class EffectChain {
  public:
    EffectChain(std::initializer_list<Effect *> effects = {}) {
        for (Effect *effect : effects) {
            addEffect(effect);
        }
    }

    void addEffect(Effect *effect) {
        if (effect != nullptr) {
            m_effects.push_back(effect);
        }
    }

    float apply(float input) {
        float output = input;
        for (Effect *effect : m_effects) {
            output = effect->apply(output);
        }
        return output;
    }

    void setSampleRate(float sampleRate) {
        for (Effect *effect : m_effects) {
            effect->setSampleRate(sampleRate);
        }
    }

    void reset() {
        for (Effect *effect : m_effects) {
            effect->reset();
        }
    }

  private:
    std::vector<Effect *> m_effects;
};
