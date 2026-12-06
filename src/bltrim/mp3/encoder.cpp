#include "bltrim/mp3/encoder.h"

#include <lame.h>
#include <stb_vorbis.h>

#include <cstddef>
#include <cstdlib>
#include <memory>

namespace bltrim {

namespace {

using Samples = std::unique_ptr<short, decltype(&std::free)>;
using Encoder = std::unique_ptr<lame_global_flags, decltype(&lame_close)>;

// interleaved 16-bit samples, as stb_vorbis decodes them
struct Pcm {
    Samples samples{nullptr, &std::free};
    int frames{0};
    int channels{0};
    int sample_rate{0};
};

Pcm decode_ogg(std::span<const uint8_t> ogg) {
    Pcm pcm{};
    short* samples{nullptr};
    pcm.frames = stb_vorbis_decode_memory(
        ogg.data(),
        static_cast<int>(ogg.size()),
        &pcm.channels,
        &pcm.sample_rate,
        &samples
    );
    pcm.samples.reset(samples);

    if (
        pcm.frames <= 0
        || samples == nullptr
        || pcm.channels < 1
        || pcm.channels > 2
    ) {
        return Pcm{};
    }
    return pcm;
}

Encoder create_encoder(const Pcm& pcm, uint32_t quality) {
    constexpr int MONO_KBPS{80};
    constexpr int STEREO_KBPS{128};

    Encoder lame{lame_init(), &lame_close};
    lame_set_num_channels(lame.get(), pcm.channels);
    lame_set_in_samplerate(lame.get(), pcm.sample_rate);
    lame_set_mode(lame.get(), (pcm.channels == 1) ? MONO : JOINT_STEREO);
    lame_set_brate(lame.get(), (pcm.channels == 1) ? MONO_KBPS : STEREO_KBPS);
    lame_set_quality(lame.get(), static_cast<int>(quality));
    lame_set_bWriteVbrTag(lame.get(), 0);

    if (lame_init_params(lame.get()) < 0) {
        return Encoder{nullptr, &lame_close};
    }
    return lame;
}

std::vector<uint8_t> encode(lame_global_flags* lame, const Pcm& pcm) {
    // lame.h:694 - `mp3buf_size in bytes = 1.25*num_samples + 7200`
    const size_t sample_size_est = ((static_cast<size_t>(pcm.frames) * 5) / 4) + 7200;
    std::vector<uint8_t> mp3(sample_size_est);
    const int size = static_cast<int>(mp3.size());
    short* samples = pcm.samples.get();

    int written{0};
    if (pcm.channels == 1) {
        written = lame_encode_buffer(lame, samples, nullptr, pcm.frames, mp3.data(), size);
    } else {
        written = lame_encode_buffer_interleaved(lame, samples, pcm.frames, mp3.data(), size);
    }

    if (written < 0) {
        return std::vector<uint8_t>{};
    }

    const int flushed = lame_encode_flush(lame, mp3.data() + written, size - written);
    if (flushed < 0) {
        return std::vector<uint8_t>{};
    }

    mp3.resize(static_cast<size_t>(written) + static_cast<size_t>(flushed));
    return mp3;
}

}  // namespace

std::vector<uint8_t> ogg_to_mp3(std::span<const uint8_t> ogg, uint32_t quality) {
    const Pcm pcm = decode_ogg(ogg);
    if (pcm.frames == 0) {
        return std::vector<uint8_t>{};
    }

    const Encoder lame = create_encoder(pcm, quality);
    if (lame == nullptr) {
        return std::vector<uint8_t>{};
    }

    return encode(lame.get(), pcm);
}

}  // namespace bltrim
