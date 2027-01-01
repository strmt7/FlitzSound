// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "flitzsound/flitzsound_c.h"

#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>

#include "flitzsound/codec.hpp"

/* Software version, generated from the repo-root VERSION file.
 * The fallback keeps non-CMake builds (e.g. Android JNI CMake that
 * has not wired the generated header yet) compiling; release
 * builds must never report it -- the release workflow smoke-tests
 * `flitzsound --version` against VERSION. */
#if __has_include("flitzsound/version.hpp")
#include "flitzsound/version.hpp"
#else
#define FLITZSOUND_VERSION "0.0.0-dev"
#endif

namespace {
thread_local std::string g_last_error;

fs_status fail(fs_status status, const char* message) noexcept {
    // Even reporting an allocation failure must not throw across the C ABI.
    try {
        g_last_error = message ? message : "unknown error";
    } catch (...) {
        g_last_error.clear();
    }
    return status;
}

template <typename Fn>
fs_status guard(Fn&& fn) {
    try {
        g_last_error.clear();
        return fn();
    } catch (const std::invalid_argument& e) {
        return fail(FS_ERR_INVALID_ARGUMENT, e.what());
    } catch (const std::bad_alloc&) {
        return fail(FS_ERR_INTERNAL, "out of memory");
    } catch (const std::exception& e) {
        return fail(FS_ERR_CORRUPT, e.what());
    } catch (...) {
        return fail(FS_ERR_INTERNAL, "unknown internal error");
    }
}
} // namespace

extern "C" {

uint32_t fs_abi_version(void) { return FS_ABI_VERSION; }

const char* fs_version_string(void) { return "FlitzSound " FLITZSOUND_VERSION; }

const char* fs_last_error(void) {
    return g_last_error.empty() ? "" : g_last_error.c_str();
}

fs_status fs_probe(const uint8_t* data, size_t size, fs_stream_info* out_info) {
    if (!data || !out_info) return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    return guard([&]() -> fs_status {
        const flitzsound::StreamInfo info =
            flitzsound::probe(std::vector<uint8_t>(data, data + size));
        out_info->format_major = info.format_major;
        out_info->format_minor = info.format_minor;
        out_info->sample_rate = info.sample_rate;
        out_info->channels = info.channels;
        out_info->bits_per_sample = info.bits_per_sample;
        out_info->channel_mask = info.channel_mask;
        out_info->total_samples = info.total_samples;
        out_info->frame_samples = info.frame_samples;
        return FS_OK;
    });
}

namespace {
fs_status decode_into(const uint8_t* data, size_t size, bool range, uint64_t start,
                      uint64_t count, fs_audio* out_audio) {
    if (!data || !out_audio) return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    std::memset(out_audio, 0, sizeof(*out_audio));
    return guard([&]() -> fs_status {
        const std::vector<uint8_t> bytes(data, data + size);
        const flitzsound::AudioBuffer audio =
            range ? flitzsound::decode_range(bytes, start, count)
                  : flitzsound::decode(bytes);
        const uint64_t frames = audio.frames();
        const size_t total = static_cast<size_t>(frames) * audio.channels;
        int32_t* planar = nullptr;
        if (total > 0) {
            planar = static_cast<int32_t*>(std::malloc(total * sizeof(int32_t)));
            if (!planar) return fail(FS_ERR_INTERNAL, "out of memory");
            for (uint8_t ch = 0; ch < audio.channels; ++ch)
                std::memcpy(planar + static_cast<size_t>(ch) * frames,
                            audio.planar[ch].data(),
                            static_cast<size_t>(frames) * sizeof(int32_t));
        }
        out_audio->sample_rate = audio.sample_rate;
        out_audio->channels = audio.channels;
        out_audio->bits_per_sample = audio.bits_per_sample;
        out_audio->channel_mask = audio.channel_mask;
        out_audio->total_samples = frames;
        out_audio->planar = planar;
        return FS_OK;
    });
}
} // namespace

fs_status fs_decode(const uint8_t* data, size_t size, fs_audio* out_audio) {
    return decode_into(data, size, false, 0, 0, out_audio);
}

fs_status fs_decode_range(const uint8_t* data, size_t size, uint64_t start_sample,
                          uint64_t sample_count, fs_audio* out_audio) {
    return decode_into(data, size, true, start_sample, sample_count, out_audio);
}

void fs_free_audio(fs_audio* audio) {
    if (!audio) return;
    std::free(audio->planar);
    std::memset(audio, 0, sizeof(*audio));
}

fs_status fs_encode(uint32_t sample_rate, uint8_t channels, uint8_t bits_per_sample,
                    uint32_t channel_mask, const int32_t* planar, uint64_t total_samples,
                    int effort, const char* const* tags, size_t tag_count,
                    uint8_t** out_data, size_t* out_size) {
    if (!out_data || !out_size || (total_samples > 0 && !planar) ||
        (tag_count > 0 && !tags))
        return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    *out_data = nullptr;
    *out_size = 0;
    return guard([&]() -> fs_status {
        flitzsound::AudioBuffer audio;
        audio.sample_rate = sample_rate;
        audio.channels = channels;
        audio.bits_per_sample = bits_per_sample;
        audio.channel_mask = channel_mask;
        audio.planar.assign(channels, {});
        for (uint8_t ch = 0; ch < channels; ++ch)
            audio.planar[ch].assign(planar + static_cast<size_t>(ch) * total_samples,
                                    planar + static_cast<size_t>(ch + 1) * total_samples);
        flitzsound::EncodeOptions options;
        options.effort = effort;
        for (size_t i = 0; i < tag_count; ++i) {
            const std::string tag = tags[i] ? tags[i] : "";
            const size_t eq = tag.find('=');
            if (eq == std::string::npos)
                return fail(FS_ERR_INVALID_ARGUMENT, "tag must be NAME=value");
            options.tags.emplace_back(tag.substr(0, eq), tag.substr(eq + 1));
        }
        const std::vector<uint8_t> bytes = flitzsound::encode(audio, options);
        uint8_t* out = static_cast<uint8_t*>(std::malloc(bytes.size()));
        if (!out) return fail(FS_ERR_INTERNAL, "out of memory");
        std::memcpy(out, bytes.data(), bytes.size());
        *out_data = out;
        *out_size = bytes.size();
        return FS_OK;
    });
}

void fs_free(void* ptr) { std::free(ptr); }

fs_status fs_read_tags(const uint8_t* data, size_t size, char*** out_tags,
                       size_t* out_count) {
    if (!data || !out_tags || !out_count)
        return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    *out_tags = nullptr;
    *out_count = 0;
    return guard([&]() -> fs_status {
        const flitzsound::StreamInfo info =
            flitzsound::probe(std::vector<uint8_t>(data, data + size));
        if (info.tags.empty()) return FS_OK;
        char** tags = static_cast<char**>(
            std::malloc(info.tags.size() * sizeof(char*)));
        if (!tags) return fail(FS_ERR_INTERNAL, "out of memory");
        size_t done = 0;
        for (const auto& [name, value] : info.tags) {
            const std::string tag = name + "=" + value;
            tags[done] = static_cast<char*>(std::malloc(tag.size() + 1));
            if (!tags[done]) {
                fs_free_tags(tags, done);
                return fail(FS_ERR_INTERNAL, "out of memory");
            }
            std::memcpy(tags[done], tag.c_str(), tag.size() + 1);
            ++done;
        }
        *out_tags = tags;
        *out_count = done;
        return FS_OK;
    });
}

void fs_free_tags(char** tags, size_t count) {
    if (!tags) return;
    for (size_t i = 0; i < count; ++i) std::free(tags[i]);
    std::free(tags);
}

fs_status fs_read_tags_sized(const uint8_t* data, size_t size, fs_sized_tag** out_tags,
                             size_t* out_count) {
    if (!out_tags || !out_count)
        return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    *out_tags = nullptr;
    *out_count = 0;
    if (!data) return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    return guard([&]() -> fs_status {
        // probe() parses the complete metadata header, not audio frames.
        // Copy only that bounded header, using the existing .fls length
        // geometry (fixed 24-byte prefix, little-endian extent at byte 20).
        constexpr size_t prefix_size = 24;
        constexpr uint32_t max_header_size = 64u << 20;
        if (size < prefix_size) return fail(FS_ERR_CORRUPT, "truncated header");
        const uint32_t header_size =
            static_cast<uint32_t>(data[20]) |
            (static_cast<uint32_t>(data[21]) << 8) |
            (static_cast<uint32_t>(data[22]) << 16) |
            (static_cast<uint32_t>(data[23]) << 24);
        if (header_size < prefix_size || header_size > max_header_size ||
            header_size > size)
            return fail(FS_ERR_CORRUPT, "invalid header length");
        const flitzsound::StreamInfo info =
            flitzsound::probe(std::vector<uint8_t>(data, data + header_size));
        if (info.tags.empty()) return FS_OK;
        constexpr size_t max_size = std::numeric_limits<size_t>::max();
        if (info.tags.size() > max_size / sizeof(fs_sized_tag))
            return fail(FS_ERR_INTERNAL, "tag array too large");
        fs_sized_tag* tags = static_cast<fs_sized_tag*>(
            std::malloc(info.tags.size() * sizeof(fs_sized_tag)));
        if (!tags) return fail(FS_ERR_INTERNAL, "out of memory");
        size_t done = 0;
        // No throwing operations after the array allocation; each acquired
        // element is retired exactly once on a known allocation failure.
        for (const auto& [name, value] : info.tags) {
            if (name.size() == max_size || value.size() > max_size - name.size() - 1) {
                fs_free_sized_tags(tags, done);
                return fail(FS_ERR_INTERNAL, "tag too large");
            }
            const size_t length = name.size() + 1 + value.size();
            uint8_t* bytes = static_cast<uint8_t*>(std::malloc(length));
            if (!bytes) {
                fs_free_sized_tags(tags, done);
                return fail(FS_ERR_INTERNAL, "out of memory");
            }
            std::memcpy(bytes, name.data(), name.size());
            bytes[name.size()] = '=';
            std::memcpy(bytes + name.size() + 1, value.data(), value.size());
            tags[done++] = {bytes, length};
        }
        *out_tags = tags;
        *out_count = done;
        return FS_OK;
    });
}

void fs_free_sized_tags(fs_sized_tag* tags, size_t count) {
    if (!tags) return;
    for (size_t i = 0; i < count; ++i) std::free(tags[i].bytes);
    std::free(tags);
}

fs_status fs_read_picture(const uint8_t* data, size_t size, uint8_t** out_data,
                          size_t* out_size, char** out_mime) {
    if (!data || !out_data || !out_size || !out_mime)
        return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    *out_data = nullptr;
    *out_size = 0;
    *out_mime = nullptr;
    return guard([&]() -> fs_status {
        const std::optional<flitzsound::Picture> picture =
            flitzsound::read_picture(std::vector<uint8_t>(data, data + size));
        if (!picture) return FS_OK;
        uint8_t* bytes =
            static_cast<uint8_t*>(std::malloc(picture->bytes.size()));
        if (!bytes) return fail(FS_ERR_INTERNAL, "out of memory");
        std::memcpy(bytes, picture->bytes.data(), picture->bytes.size());
        char* mime = static_cast<char*>(std::malloc(picture->mime.size() + 1));
        if (!mime) {
            std::free(bytes);
            return fail(FS_ERR_INTERNAL, "out of memory");
        }
        std::memcpy(mime, picture->mime.c_str(), picture->mime.size() + 1);
        *out_data = bytes;
        *out_size = picture->bytes.size();
        *out_mime = mime;
        return FS_OK;
    });
}

struct fs_decoder {
    flitzsound::StreamDecoder impl;
};

fs_status fs_decoder_create(fs_decoder** out_decoder) {
    if (!out_decoder) return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    *out_decoder = nullptr;
    return guard([&]() -> fs_status {
        *out_decoder = new fs_decoder();
        return FS_OK;
    });
}

void fs_decoder_destroy(fs_decoder* decoder) { delete decoder; }

fs_status fs_decoder_feed(fs_decoder* decoder, const uint8_t* data, size_t size,
                          fs_audio* out_audio) {
    if (!decoder || !out_audio || (!data && size > 0))
        return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    std::memset(out_audio, 0, sizeof(*out_audio));
    return guard([&]() -> fs_status {
        const std::vector<flitzsound::AudioBuffer> frames =
            decoder->impl.feed(data, size);
        uint64_t total_frames = 0;
        for (const auto& frame : frames) total_frames += frame.frames();
        if (frames.empty() || total_frames == 0) return FS_OK;
        const auto& first = frames.front();
        int32_t* planar = static_cast<int32_t*>(
            std::malloc(static_cast<size_t>(total_frames) * first.channels *
                        sizeof(int32_t)));
        if (!planar) return fail(FS_ERR_INTERNAL, "out of memory");
        for (uint8_t ch = 0; ch < first.channels; ++ch) {
            uint64_t at = 0;
            for (const auto& frame : frames) {
                std::memcpy(planar + static_cast<size_t>(ch) * total_frames + at,
                            frame.planar[ch].data(),
                            static_cast<size_t>(frame.frames()) * sizeof(int32_t));
                at += frame.frames();
            }
        }
        out_audio->sample_rate = first.sample_rate;
        out_audio->channels = first.channels;
        out_audio->bits_per_sample = first.bits_per_sample;
        out_audio->channel_mask = first.channel_mask;
        out_audio->total_samples = total_frames;
        out_audio->planar = planar;
        return FS_OK;
    });
}

fs_status fs_decoder_info(fs_decoder* decoder, fs_stream_info* out_info) {
    if (!decoder || !out_info) return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    return guard([&]() -> fs_status {
        if (!decoder->impl.header_ready())
            return fail(FS_ERR_CORRUPT, "header not yet received");
        const flitzsound::StreamInfo info = decoder->impl.info();
        out_info->format_major = info.format_major;
        out_info->format_minor = info.format_minor;
        out_info->sample_rate = info.sample_rate;
        out_info->channels = info.channels;
        out_info->bits_per_sample = info.bits_per_sample;
        out_info->channel_mask = info.channel_mask;
        out_info->total_samples = info.total_samples;
        out_info->frame_samples = info.frame_samples;
        return FS_OK;
    });
}

fs_status fs_decoder_finish(fs_decoder* decoder) {
    if (!decoder) return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    return guard([&]() -> fs_status {
        decoder->impl.finish();
        return FS_OK;
    });
}


struct fs_encoder {
    flitzsound::StreamEncoder impl;
    uint8_t channels;
    fs_encoder(uint32_t rate, uint8_t ch, uint8_t bits, uint32_t mask,
               const flitzsound::EncodeOptions& options)
        : impl(rate, ch, bits, mask, options), channels(ch) {}
};

namespace {
fs_status emit_bytes(const std::vector<uint8_t>& bytes, uint8_t** out_data,
                     size_t* out_size) {
    *out_data = nullptr;
    *out_size = bytes.size();
    if (bytes.empty()) return FS_OK;
    *out_data = static_cast<uint8_t*>(std::malloc(bytes.size()));
    if (!*out_data) return fail(FS_ERR_INTERNAL, "out of memory");
    std::memcpy(*out_data, bytes.data(), bytes.size());
    return FS_OK;
}
} // namespace

fs_status fs_encoder_create(uint32_t sample_rate, uint8_t channels,
                            uint8_t bits_per_sample, uint32_t channel_mask,
                            int effort, const char* const* tags,
                            size_t tag_count, fs_encoder** out_encoder) {
    if (!out_encoder || (tag_count > 0 && !tags))
        return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    *out_encoder = nullptr;
    return guard([&]() -> fs_status {
        flitzsound::EncodeOptions options;
        options.effort = effort;
        for (size_t i = 0; i < tag_count; ++i) {
            if (!tags[i]) return fail(FS_ERR_INVALID_ARGUMENT, "null tag");
            const std::string tag(tags[i]);
            const size_t eq = tag.find('=');
            if (eq == std::string::npos)
                return fail(FS_ERR_INVALID_ARGUMENT, "tag must be NAME=value");
            options.tags.emplace_back(tag.substr(0, eq), tag.substr(eq + 1));
        }
        *out_encoder = new fs_encoder(sample_rate, channels, bits_per_sample,
                                      channel_mask, options);
        return FS_OK;
    });
}

void fs_encoder_destroy(fs_encoder* encoder) { delete encoder; }

fs_status fs_encoder_feed(fs_encoder* encoder, const int32_t* planar,
                          uint64_t sample_count, uint8_t** out_data,
                          size_t* out_size) {
    if (!encoder || !out_data || !out_size || (!planar && sample_count > 0))
        return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    return guard([&]() -> fs_status {
        std::vector<std::vector<int32_t>> channels(
            encoder->channels,
            std::vector<int32_t>(static_cast<size_t>(sample_count)));
        if (sample_count > 0)
            for (uint8_t ch = 0; ch < encoder->channels; ++ch)
                std::memcpy(channels[ch].data(),
                            planar + static_cast<size_t>(ch) * sample_count,
                            static_cast<size_t>(sample_count) * sizeof(int32_t));
        return emit_bytes(
            encoder->impl.feed(channels, static_cast<size_t>(sample_count)),
            out_data, out_size);
    });
}

fs_status fs_encoder_finish(fs_encoder* encoder, uint8_t** out_data,
                            size_t* out_size) {
    if (!encoder || !out_data || !out_size)
        return fail(FS_ERR_INVALID_ARGUMENT, "null argument");
    return guard([&]() -> fs_status {
        return emit_bytes(encoder->impl.finish(), out_data, out_size);
    });
}

} // extern "C"
