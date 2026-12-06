#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <iostream>

#include "Delay.h"
#include "EffectChain.h"
#include "LowPassFilter.h"
#include "Overdrive.h"
#include "PluckEnvelope.h"
#include "SineOsc.h"
#include "Tremolo.h"

struct AudioState {
    SineOsc osc;
    SineOsc fifth;
    PluckEnvelope pluck;
    EffectChain chain;
};

void data_callback(ma_device *device, void *output, const void *input, ma_uint32 frameCount) {
    AudioState *audioState = static_cast<AudioState *>(device->pUserData);
    float *out = static_cast<float *>(output);

    for (ma_uint32 i = 0; i < frameCount; i++) {
        out[i] =
            audioState->chain.apply(0.5f * (audioState->osc.next() + audioState->fifth.next()) *
                                    audioState->pluck.next()) *
            0.2f;
    }

    (void)input;
}

int main() {
    Tremolo trem(0.0f, 48000.0f, 4.0f);
    Overdrive od(ClipMode::Soft, 20.0f, 0.5f);
    LowPassFilter lpf(48000.0f, 4000.0f);
    Delay delay(48000.0f, 0.3f, 0.5f, 0.3f);
    AudioState audioState{SineOsc(48000.0f, 220.0f), SineOsc(48000.0f, 330.0f),
                          PluckEnvelope(48000.0f, 0.5f, 0.7f),
                          EffectChain{&trem, &od, &lpf, &delay}};

    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.sampleRate = 48000;
    config.playback.format = ma_format_f32;
    config.playback.channels = 1;
    config.dataCallback = data_callback;
    config.pUserData = &audioState;

    ma_device device;
    if (ma_device_init(NULL, &config, &device) != 0) {
        std::cerr << "miniaudio device init failed\n";
        return -1;
    }

    ma_result result = ma_device_start(&device);
    std::cout << "miniaudio start result: " << result << "\n";

    std::cin.get();

    ma_device_uninit(&device);

    return 0;
}
