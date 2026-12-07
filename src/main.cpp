#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <atomic>
#include <iostream>
#include <string>

#include "Delay.h"
#include "EffectChain.h"
#include "LowPassFilter.h"
#include "Overdrive.h"
#include "PluckEnvelope.h"
#include "SineOsc.h"
#include "Tremolo.h"

enum class Source { Synth, File };

struct AudioState {
    SineOsc osc{48000.0f, 220.0f};
    SineOsc fifth{48000.0f, 330.0f};
    PluckEnvelope pluck{48000.0f, 0.5f, 0.7f};

    ma_decoder decoder{};
    bool hasFile = false;

    EffectChain chain;

    std::atomic<Source> source{Source::Synth};
    std::atomic<bool> loop{false};

    Source lastSource = Source::Synth;
};

void data_callback(ma_device *device, void *output, const void *input, ma_uint32 frameCount) {
    AudioState *s = static_cast<AudioState *>(device->pUserData);
    float *out = static_cast<float *>(output);

    Source src = s->source.load();
    if (src != s->lastSource) {
        if (src == Source::File) {
            ma_decoder_seek_to_pcm_frame(&s->decoder, 0);
        }
        s->lastSource = src;
    }

    if (src == Source::Synth) {
        for (ma_uint32 i = 0; i < frameCount; i++) {
            out[i] = 0.5f * (s->osc.next() + s->fifth.next()) * s->pluck.next();
        }
    } else {
        ma_uint64 framesRead = 0;
        ma_decoder_read_pcm_frames(&s->decoder, out, frameCount, &framesRead);
        if (framesRead < frameCount) {
            if (s->loop.load()) {
                ma_decoder_seek_to_pcm_frame(&s->decoder, 0);
            }
            // delay might overflow so we play nothing for a few seconds
            for (ma_uint64 i = framesRead; i < frameCount; i++) {
                out[i] = 0.0f;
            }
        }
    }

    for (ma_uint32 i = 0; i < frameCount; i++) {
        out[i] = s->chain.apply(out[i]) * 0.2f;
    }

    (void)input;
}

int main(int argc, char **argv) {
    Tremolo trem(0.5f, 48000.0f, 4.0f);
    Overdrive od(ClipMode::Soft, 1.0f, 0.5f);
    LowPassFilter lpf(48000.0f, 4000.0f);
    Delay delay(48000.0f, 0.3f, 0.2f, 0.1f);

    AudioState state;
    state.chain = EffectChain{&trem, &od, &lpf, &delay};

    if (argc > 1) {
        ma_decoder_config decCfg = ma_decoder_config_init(ma_format_f32, 1, 48000);
        if (ma_decoder_init_file(argv[1], &decCfg, &state.decoder) == MA_SUCCESS) {
            state.hasFile = true;
        } else {
            std::cerr << "cannot open " << argv[1] << ", only synth available\n";
        }
    }

    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.sampleRate = 48000;
    config.playback.format = ma_format_f32;
    config.playback.channels = 1;
    config.dataCallback = data_callback;
    config.pUserData = &state;

    ma_device device;
    if (ma_device_init(NULL, &config, &device) != MA_SUCCESS) {
        std::cerr << "miniaudio device init failed\n";
        if (state.hasFile)
            ma_decoder_uninit(&state.decoder);
        return -1;
    }

    ma_device_start(&device);

    std::cout << "Commands (then Enter):\n"
              << "  s  synth + tremolo\n"
              << "  f  file" << (state.hasFile ? "" : " (no file loaded)") << "\n"
              << "  l  toggle loop for file\n"
              << "  q  quit\n";

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "q") {
            break;
        } else if (line == "s") {
            state.source.store(Source::Synth);
            std::cout << "-> synth\n";
        } else if (line == "f") {
            if (state.hasFile) {
                state.source.store(Source::File);
                std::cout << "-> file\n";
            } else {
                std::cout << "no file loaded, run: " << argv[0] << " gitara.wav\n";
            }
        } else if (line == "l") {
            bool l = !state.loop.load();
            state.loop.store(l);
            std::cout << "loop " << (l ? "on" : "off") << "\n";
        }
    }

    ma_device_uninit(&device);
    if (state.hasFile)
        ma_decoder_uninit(&state.decoder);
    return 0;
}