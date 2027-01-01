/* FlitzSound - lossless sound compression and media player.
 * Copyright (C) 2026 Stratos (strmt7)
 * SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * Stable C ABI over the C++ core, for the Windows (P/Invoke) and Android
 * (JNI) shells. Rules: opaque ownership via fs_free, error codes instead
 * of exceptions, no STL types across the boundary. Versioned: check
 * fs_abi_version() against FS_ABI_VERSION at startup.
 */
#ifndef FLITZSOUND_C_H
#define FLITZSOUND_C_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FS_ABI_VERSION 1u

/* .fls format version written by this build (docs/FORMAT.md).
 * Independent of the software version and of FS_ABI_VERSION. */
#define FS_FORMAT_MAJOR 0u
#define FS_FORMAT_MINOR 1u

typedef enum fs_status {
    FS_OK = 0,
    FS_ERR_INVALID_ARGUMENT = 1,
    FS_ERR_CORRUPT = 2,
    FS_ERR_UNSUPPORTED = 3,
    FS_ERR_INTERNAL = 4
} fs_status;

typedef struct fs_stream_info {
    uint16_t format_major;
    uint16_t format_minor;
    uint32_t sample_rate;
    uint8_t channels;
    uint8_t bits_per_sample;
    uint32_t channel_mask;
    uint64_t total_samples; /* Per channel; 0 = unknown length or
                             * empty (indistinguishable, see FORMAT.md). */
    uint32_t frame_samples;
} fs_stream_info;

/* Decoded audio: planar int32 samples, channel-major
 * (planar[ch * total_samples + n]). Free with fs_free_audio. */
typedef struct fs_audio {
    uint32_t sample_rate;
    uint8_t channels;
    uint8_t bits_per_sample;
    uint32_t channel_mask;
    uint64_t total_samples;
    int32_t* planar;
} fs_audio;

uint32_t fs_abi_version(void);
const char* fs_version_string(void);

/* Last error message for the calling thread; valid until the next
 * FlitzSound call on that thread. Never NULL. */
const char* fs_last_error(void);

fs_status fs_probe(const uint8_t* data, size_t size, fs_stream_info* out_info);

/* Decodes a complete .fls file, verifying frame CRCs and the PCM
 * SHA-256. Fails closed on corruption. */
fs_status fs_decode(const uint8_t* data, size_t size, fs_audio* out_audio);

/* Decodes only [start_sample, start_sample + sample_count) per channel
 * (seek). Requires a known total_samples; for a total_samples == 0
 * file only the empty range at 0 succeeds. Frame CRCs verified;
 * whole-file PCM hash cannot be verified for a partial range. Same
 * ownership as fs_decode. Section-history files (must-understand
 * bit 0, docs/FORMAT.md) decode forward from the first frame, so a
 * late range costs a decode of everything before it. */
fs_status fs_decode_range(const uint8_t* data, size_t size, uint64_t start_sample,
                          uint64_t sample_count, fs_audio* out_audio);
void fs_free_audio(fs_audio* audio);

/* Encodes planar int32 PCM (channel-major, as in fs_audio) into a
 * complete .fls file. effort 0..10 (10 = archival epoch trial); at
 * effort >= 8 repeated sections may be coded against earlier PCM
 * (section history, docs/FORMAT.md), giving up independent frame
 * decodability for those files. The result is verified by
 * readback inside the core before it is returned. Free *out_data with
 * fs_free. Tags are "NAME=value" UTF-8 strings, may be NULL when
 * tag_count is 0. */
fs_status fs_encode(uint32_t sample_rate, uint8_t channels, uint8_t bits_per_sample,
                    uint32_t channel_mask, const int32_t* planar, uint64_t total_samples,
                    int effort, const char* const* tags, size_t tag_count,
                    uint8_t** out_data, size_t* out_size);
void fs_free(void* ptr);

/* Reads tags as "NAME=value" UTF-8 strings. On success *out_tags is an
 * array of *out_count malloc-owned strings; free with fs_free_tags.
 * Zero tags yields *out_tags = NULL, *out_count = 0. */
fs_status fs_read_tags(const uint8_t* data, size_t size, char*** out_tags,
                       size_t* out_count);
void fs_free_tags(char** tags, size_t count);

/* Length-bearing tags for managed/foreign-language bridges. Unlike the
 * legacy NUL-terminated fs_read_tags interface, this preserves every
 * byte of a standard UTF-8 "NAME=value" tag, including embedded U+0000.
 * A tag's bytes are not NUL-terminated; use length, never strlen.
 * On success free the array and all tag bytes together with
 * fs_free_sized_tags. Zero tags yields NULL and zero. With both output
 * arguments valid, errors also leave NULL and zero. This is additive:
 * the legacy symbols, FS_ABI_VERSION and the .fls format are unchanged. */
typedef struct fs_sized_tag {
    uint8_t* bytes;
    size_t length;
} fs_sized_tag;
fs_status fs_read_tags_sized(const uint8_t* data, size_t size, fs_sized_tag** out_tags,
                             size_t* out_count);
void fs_free_sized_tags(fs_sized_tag* tags, size_t count);

/* Reads the embedded picture (JPEG/PNG/WebP, max 2 MiB, magic-sniffed
 * and mime-checked on read; malformed blocks are FS_ERR_CORRUPT).
 * No picture is not an error: FS_OK with *out_data = NULL,
 * *out_size = 0, *out_mime = NULL. On success both outputs are
 * malloc-owned; free each with fs_free. */
fs_status fs_read_picture(const uint8_t* data, size_t size, uint8_t** out_data,
                          size_t* out_size, char** out_mime);

/* Streaming decoder for player pipelines: feed arbitrary chunks, get
 * back completed frames as one fs_audio (possibly empty). Frame CRCs
 * verified as frames complete; fs_decoder_finish verifies truncation
 * and the PCM SHA-256. */
typedef struct fs_decoder fs_decoder;
fs_status fs_decoder_create(fs_decoder** out_decoder);
void fs_decoder_destroy(fs_decoder* decoder);
fs_status fs_decoder_feed(fs_decoder* decoder, const uint8_t* data, size_t size,
                          fs_audio* out_audio);
fs_status fs_decoder_info(fs_decoder* decoder, fs_stream_info* out_info);
fs_status fs_decoder_finish(fs_decoder* decoder);

/* Streaming encoder for recording/transcode pipelines: unknown total
 * length, header total_samples=0, each frame verified by decoding
 * before emission. feed takes planar int32 channel-major samples;
 * output bytes are malloc-owned, free with fs_free. */
typedef struct fs_encoder fs_encoder;
fs_status fs_encoder_create(uint32_t sample_rate, uint8_t channels,
                            uint8_t bits_per_sample, uint32_t channel_mask,
                            int effort, const char* const* tags,
                            size_t tag_count, fs_encoder** out_encoder);
void fs_encoder_destroy(fs_encoder* encoder);
fs_status fs_encoder_feed(fs_encoder* encoder, const int32_t* planar,
                          uint64_t sample_count, uint8_t** out_data,
                          size_t* out_size);
fs_status fs_encoder_finish(fs_encoder* encoder, uint8_t** out_data,
                            size_t* out_size);

#ifdef __cplusplus
}
#endif

#endif /* FLITZSOUND_C_H */
