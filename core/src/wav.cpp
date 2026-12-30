// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "flitzsound/wav.hpp"

#include <cstring>
#include <stdexcept>

namespace flitzsound {
namespace {

uint16_t get_u16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }
uint32_t get_u32(const uint8_t* p) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i) v |= static_cast<uint32_t>(p[i]) << (8 * i);
    return v;
}
void put_u16(std::vector<uint8_t>& out, uint16_t v) {
    out.push_back(static_cast<uint8_t>(v));
    out.push_back(static_cast<uint8_t>(v >> 8));
}
void put_u32(std::vector<uint8_t>& out, uint32_t v) {
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<uint8_t>(v >> (8 * i)));
}
void put_tag(std::vector<uint8_t>& out, const char* tag) {
    out.insert(out.end(), tag, tag + 4);
}

} // namespace

AudioBuffer read_wav(const std::vector<uint8_t>& bytes) {
    if (bytes.size() < 44 || std::memcmp(bytes.data(), "RIFF", 4) != 0 ||
        std::memcmp(bytes.data() + 8, "WAVE", 4) != 0)
        throw std::runtime_error("wav: not a RIFF/WAVE file");
    AudioBuffer audio;
    bool have_fmt = false;
    const uint8_t* data_ptr = nullptr;
    size_t data_len = 0;
    size_t pos = 12;
    while (pos + 8 <= bytes.size()) {
        const uint32_t chunk_len = get_u32(bytes.data() + pos + 4);
        const size_t chunk_data = pos + 8;
        if (chunk_data + chunk_len > bytes.size())
            throw std::runtime_error("wav: chunk overruns file");
        if (std::memcmp(bytes.data() + pos, "fmt ", 4) == 0) {
            if (chunk_len < 16) throw std::runtime_error("wav: fmt chunk too small");
            const uint16_t format = get_u16(bytes.data() + chunk_data);
            audio.channels = static_cast<uint8_t>(get_u16(bytes.data() + chunk_data + 2));
            audio.sample_rate = get_u32(bytes.data() + chunk_data + 4);
            audio.bits_per_sample = static_cast<uint8_t>(get_u16(bytes.data() + chunk_data + 14));
            if (format == 0xFFFE) { // WAVE_FORMAT_EXTENSIBLE
                if (chunk_len < 40) throw std::runtime_error("wav: extensible fmt too small");
                audio.channel_mask = get_u32(bytes.data() + chunk_data + 20);
                const uint16_t sub_format = get_u16(bytes.data() + chunk_data + 24);
                if (sub_format != 1) throw std::runtime_error("wav: only integer PCM is supported");
            } else if (format != 1) {
                throw std::runtime_error("wav: only integer PCM is supported");
            }
            have_fmt = true;
        } else if (std::memcmp(bytes.data() + pos, "data", 4) == 0) {
            data_ptr = bytes.data() + chunk_data;
            data_len = chunk_len;
        }
        pos = chunk_data + chunk_len + (chunk_len & 1);
    }
    if (!have_fmt || data_ptr == nullptr) throw std::runtime_error("wav: missing fmt or data chunk");
    if (audio.channels < 1 || audio.channels > 8) throw std::runtime_error("wav: bad channel count");
    // The .fls format refuses a channel mask that does not name
    // exactly `channels` of the 18 WAVEFORMATEXTENSIBLE positions
    // (docs/FORMAT.md); real-world WAV writers sometimes emit such
    // masks, so an inconsistent WAV mask is dropped to "unset"
    // here rather than failing the encode or propagating.
    if (audio.channel_mask != 0) {
        uint32_t bits = 0;
        for (uint32_t m = audio.channel_mask; m != 0; m &= m - 1) ++bits;
        if ((audio.channel_mask & ~0x3FFFFu) != 0 || bits != audio.channels)
            audio.channel_mask = 0;
    }
    if (audio.bits_per_sample != 8 && audio.bits_per_sample != 16 &&
        audio.bits_per_sample != 24 && audio.bits_per_sample != 32)
        throw std::runtime_error("wav: unsupported bit depth");
    const size_t bytes_per_sample = audio.bits_per_sample / 8;
    const size_t frame_bytes = bytes_per_sample * audio.channels;
    if (data_len % frame_bytes != 0) throw std::runtime_error("wav: data not frame aligned");
    const size_t frames = data_len / frame_bytes;
    audio.planar.assign(audio.channels, std::vector<int32_t>(frames, 0));
    for (size_t i = 0; i < frames; ++i) {
        for (size_t c = 0; c < audio.channels; ++c) {
            const uint8_t* p = data_ptr + i * frame_bytes + c * bytes_per_sample;
            int32_t value = 0;
            if (audio.bits_per_sample == 8) {
                value = static_cast<int32_t>(p[0]) - 128; // WAV 8-bit is unsigned.
            } else {
                uint32_t raw = 0;
                for (size_t b = 0; b < bytes_per_sample; ++b)
                    raw |= static_cast<uint32_t>(p[b]) << (8 * b);
                const int shift = 32 - audio.bits_per_sample;
                value = static_cast<int32_t>(raw << shift) >> shift;
            }
            audio.planar[c][i] = value;
        }
    }
    return audio;
}

std::vector<uint8_t> write_wav(const AudioBuffer& audio) {
    const size_t bytes_per_sample = audio.bits_per_sample / 8;
    const uint32_t data_len = static_cast<uint32_t>(audio.frames() * audio.channels * bytes_per_sample);
    std::vector<uint8_t> out;
    put_tag(out, "RIFF");
    put_u32(out, 36 + data_len);
    put_tag(out, "WAVE");
    put_tag(out, "fmt ");
    put_u32(out, 16);
    put_u16(out, 1);
    put_u16(out, audio.channels);
    put_u32(out, audio.sample_rate);
    put_u32(out, audio.sample_rate * audio.channels * static_cast<uint32_t>(bytes_per_sample));
    put_u16(out, static_cast<uint16_t>(audio.channels * bytes_per_sample));
    put_u16(out, audio.bits_per_sample);
    put_tag(out, "data");
    put_u32(out, data_len);
    for (uint64_t i = 0; i < audio.frames(); ++i) {
        for (size_t c = 0; c < audio.channels; ++c) {
            const int32_t value = audio.planar[c][static_cast<size_t>(i)];
            if (audio.bits_per_sample == 8) {
                out.push_back(static_cast<uint8_t>(value + 128));
            } else {
                const uint32_t raw = static_cast<uint32_t>(value);
                for (size_t b = 0; b < bytes_per_sample; ++b)
                    out.push_back(static_cast<uint8_t>(raw >> (8 * b)));
            }
        }
    }
    return out;
}

} // namespace flitzsound
