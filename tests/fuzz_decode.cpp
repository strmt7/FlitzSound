// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Fuzz target for the decoder/parser surface. With libFuzzer:
//   clang++ -fsanitize=fuzzer,address,undefined tests/fuzz_decode.cpp ...
// Without it, builds a standalone deterministic mutation runner used in
// CI: it encodes seed files, applies seeded byte mutations/truncations,
// and requires every input to either decode or throw — never crash,
// never read out of bounds (sanitizers enforce this in the CI job).
//
// Two campaigns run standalone:
//  1. Raw mutations of the whole file (header included). These mostly
//     break frame CRCs, so they exercise the container parser.
//  2. CRC-valid crafted frames: frame payloads are mutated/spliced/
//     replaced and the frame CRC-32C is recomputed, so the decoder
//     reaches the deep paths (segment tree, predictors, NLMS/sign-sign
//     cascade, entropy coders) with adversarial-but-CRC-valid data.
//     This is the campaign that audits overflow safety of the cascade
//     accumulation under in-cap residual sequences.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "flitzsound/bit_io.hpp"
#include "flitzsound/codec.hpp"
#include "flitzsound/hash.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    const std::vector<uint8_t> bytes(data, data + size);
    try {
        (void)flitzsound::probe(bytes);
    } catch (const std::exception&) {
    }
    try {
        const flitzsound::AudioBuffer audio = flitzsound::decode(bytes);
        (void)flitzsound::canonical_pcm_bytes(audio);
    } catch (const std::exception&) {
    }
    try {
        (void)flitzsound::decode_range(bytes, 0, 16);
    } catch (const std::exception&) {
    }
    try {
        (void)flitzsound::read_picture(bytes);
    } catch (const std::exception&) {
    }
    try {
        flitzsound::StreamDecoder decoder;
        const size_t split = size / 3;
        (void)decoder.feed(data, split);
        (void)decoder.feed(data + split, size - split);
        decoder.finish();
    } catch (const std::exception&) {
    }
    return 0;
}

#ifndef FS_FUZZ_LIBFUZZER
namespace {

uint32_t get_u32le(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}
void put_u32le(uint8_t* p, uint32_t v) {
    for (int i = 0; i < 4; ++i) p[i] = static_cast<uint8_t>(v >> (8 * i));
}

struct FrameRecord {
    size_t offset;       // Record start (samples field).
    uint32_t samples;
    size_t payload;      // Payload start.
    uint32_t payload_len;
};

// Walks the frame records of a well-formed seed file.
std::vector<FrameRecord> frame_records(const std::vector<uint8_t>& file) {
    std::vector<FrameRecord> out;
    size_t pos = get_u32le(file.data() + 20); // header_len
    while (pos + 12 <= file.size()) {
        FrameRecord rec;
        rec.offset = pos;
        rec.samples = get_u32le(file.data() + pos);
        rec.payload_len = get_u32le(file.data() + pos + 4);
        rec.payload = pos + 12;
        if (rec.payload + rec.payload_len > file.size()) break;
        out.push_back(rec);
        pos = rec.payload + rec.payload_len;
    }
    return out;
}

// Rebuilds `file` with frame `index`'s payload replaced (and optionally
// its sample count changed), recomputing the frame CRC-32C so the
// crafted frame passes integrity and reaches deep decode paths. The
// header (incl. total_samples and PCM SHA-256) is left untouched, so a
// fully decoded crafted file still fails the SHA check at the end —
// that outcome proves the whole frame decoded.
std::vector<uint8_t> splice_frame(const std::vector<uint8_t>& file,
                                  const std::vector<FrameRecord>& records,
                                  size_t index,
                                  const std::vector<uint8_t>& payload,
                                  uint32_t samples) {
    const FrameRecord& rec = records[index];
    std::vector<uint8_t> out;
    out.reserve(file.size() - rec.payload_len + payload.size());
    out.insert(out.end(), file.begin(),
               file.begin() + static_cast<std::ptrdiff_t>(rec.offset));
    uint8_t fields[12];
    put_u32le(fields, samples);
    put_u32le(fields + 4, static_cast<uint32_t>(payload.size()));
    put_u32le(fields + 8, flitzsound::crc32c(payload.data(), payload.size()));
    out.insert(out.end(), fields, fields + 12);
    out.insert(out.end(), payload.begin(), payload.end());
    out.insert(out.end(),
               file.begin() + static_cast<std::ptrdiff_t>(rec.payload +
                                                          rec.payload_len),
               file.end());
    return out;
}

struct Outcome {
    int decoded = 0;   // Full decode succeeded (SHA matched).
    int sha_fail = 0;  // Frames decoded, PCM SHA-256 mismatch at end.
    int rejected = 0;  // Threw during parse/decode (fail closed).
};

void exercise_crafted(const std::vector<uint8_t>& file, Outcome& outcome,
                      bool all_surfaces = false) {
    try {
        (void)flitzsound::decode(file);
        ++outcome.decoded;
    } catch (const std::exception& e) {
        if (std::strstr(e.what(), "SHA") != nullptr)
            ++outcome.sha_fail;
        else
            ++outcome.rejected;
    }
    // decode_range/StreamDecoder share decode_frame with decode();
    // exercise them periodically (and on every template) to keep the
    // sanitizer CI job's runtime bounded.
    if (!all_surfaces) return;
    try {
        (void)flitzsound::decode_range(file, 0, 64);
    } catch (const std::exception&) {
    }
    try {
        flitzsound::StreamDecoder decoder;
        const size_t split = file.size() / 3;
        (void)decoder.feed(file.data(), split);
        (void)decoder.feed(file.data() + split, file.size() - split);
        decoder.finish();
    } catch (const std::exception&) {
    }
}

// Crafted payload: LPC(1, coeff 0) + NLMS-256 + sign-sign-256 fed a
// constant huge Rice residual. The sign-sign weights pump to saturation
// while history magnitudes grow through the prediction feedback — the
// accumulation-overflow shape the CRC-valid campaign exists to audit.
// Stream 1 is never reached (stream 0 rejects or overflows first).
// nlms_mode: 0 classic stages, 1 fine-mu escape on both stages,
// 2 refused order code 7, 3 nested escape.
std::vector<uint8_t> cascade_pump_payload(int residuals, int64_t value,
                                          int rice_k,
                                          int ss_order_code = 5,
                                          int ss_step_code = 7,
                                          int nlms_mode = 0) {
    flitzsound::BitWriter w;
    w.write_bits(0, 3); // decorrelation: independent
    w.write_bits(0, 5); // stream 0 wasted bits
    w.write_bit(0);     // segment leaf
    w.write_bits(3, 3); // kind: LPC
    w.write_bits(1, 6); // order 1
    w.write_bits(12, 5); // shift 12
    w.write_se(0);       // coefficient 0
    w.write_bit(1);      // NLMS on
    if (nlms_mode == 1) {
        w.write_bits(6, 3);  // fine-mu escape
        w.write_bits(5, 3);  // order 256
        w.write_bits(1, 4);  // fine mu 384
    } else if (nlms_mode == 2) {
        w.write_bits(7, 3);  // refused NLMS order code
        w.write_bits(7, 3);
    } else if (nlms_mode == 3) {
        w.write_bits(6, 3);  // fine-mu escape
        w.write_bits(6, 3);  // nested escape: refused
        w.write_bits(1, 4);
    } else {
        w.write_bits(5, 3);  // order code 5 = 256
        w.write_bits(7, 3);  // mu code 7 = 16384
    }
    w.write_bit(1);      // second NLMS stage on
    if (nlms_mode == 1) {
        w.write_bits(6, 3);
        w.write_bits(5, 3);
        w.write_bits(13, 4); // fine mu 10240
    } else {
        w.write_bits(5, 3);
        w.write_bits(7, 3);
    }
    w.write_bit(1);      // sign-sign stage on
    w.write_bits(static_cast<uint64_t>(ss_order_code), 3);
    w.write_bits(static_cast<uint64_t>(ss_step_code), 3);
    w.write_bits(0, 2);  // residual method 0: Rice
    w.write_bits(static_cast<uint64_t>(rice_k), 5);
    const uint64_t mapped = value >= 0
                                ? static_cast<uint64_t>(value) * 2
                                : static_cast<uint64_t>(-value) * 2 - 1;
    for (int i = 0; i < residuals; ++i) {
        const uint64_t quotient = mapped >> rice_k;
        for (uint64_t q = 0; q < quotient; ++q) w.write_bit(0);
        w.write_bit(1);
        if (rice_k > 0) w.write_bits(mapped & ((1ull << rice_k) - 1), rice_k);
    }
    return w.finish();
}

// Crafted payload: kind 7 bar template with extreme lag/gain. With
// lag 2^20 the warm-up rule covers the whole segment (verbatim
// samples, zero residuals); with lag 4097 in an 8192-sample frame the
// gain-2 template feedback reconstructs from huge Rice residuals and
// must fail closed on the stream-width / e-magnitude checks, never
// overflow. Stream 1 is never reached.
std::vector<uint8_t> template_pump_payload(uint32_t samples, int lag,
                                           int64_t value, int rice_k) {
    flitzsound::BitWriter w;
    w.write_bits(0, 3); // decorrelation: independent
    w.write_bits(0, 5); // stream 0 wasted bits
    w.write_bit(0);     // segment leaf
    w.write_bits(7, 3); // kind: bar template + LPC
    w.write_ue(static_cast<uint64_t>(lag - 4097));
    w.write_se(2048);   // gain Q10 = 2.0 (maximum)
    w.write_bits(1, 6); // LPC order 1
    w.write_bits(12, 5); // shift 12
    w.write_se(4096);    // coefficient 1.0
    w.write_bit(0);      // no NLMS cascade
    const uint32_t warm =
        std::min<uint32_t>(samples, static_cast<uint32_t>(lag) + 1);
    for (uint32_t i = 0; i < warm; ++i)
        w.write_signed(32767, 16); // warm-up verbatim, full scale
    w.write_bits(0, 2); // residual method 0: Rice
    w.write_bits(static_cast<uint64_t>(rice_k), 5);
    const uint64_t mapped = value >= 0
                                ? static_cast<uint64_t>(value) * 2
                                : static_cast<uint64_t>(-value) * 2 - 1;
    for (uint32_t i = warm; i < samples; ++i) {
        const uint64_t quotient = mapped >> rice_k;
        for (uint64_t q = 0; q < quotient; ++q) w.write_bit(0);
        w.write_bit(1);
        if (rice_k > 0)
            w.write_bits(mapped & ((1ull << rice_k) - 1), rice_k);
    }
    return w.finish();
}

// Feature-presence guard: a seed that stops exercising the feature
// it exists for (encoder admission changes, material drift) must
// fail the fuzz run loudly instead of silently losing coverage.
void require_feature(bool present, const char* what) {
    if (!present) {
        std::fprintf(stderr, "fuzz seed feature missing: %s\n", what);
        std::exit(1);
    }
}

// Decorrelation mode (and sparse lane, when mode == 5) of the first
// frame payload: u3 mode, then u3 lane for the sparse wrapper.
std::pair<int, int> first_frame_mode_lane(const std::vector<uint8_t>& file) {
    const size_t header_len = get_u32le(file.data() + 20);
    const uint8_t first = file[header_len + 12];
    return {first >> 5, (first >> 2) & 7};
}

// Encodes with a residual dump and reports whether the dump
// contains `needle` (predictor kind / entropy method / cascade
// configuration actually chosen by the encoder for this seed).
bool dump_contains(const flitzsound::AudioBuffer& audio,
                   flitzsound::EncodeOptions options, const char* needle,
                   std::vector<uint8_t>* encoded_out = nullptr) {
    const char* path = "fuzz_seed_dump.jsonl";
    options.residual_dump_path = path;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    if (encoded_out) *encoded_out = encoded;
    std::string dump;
    if (FILE* in = std::fopen(path, "rb")) {
        char buffer[8192];
        size_t read = 0;
        while ((read = std::fread(buffer, 1, sizeof(buffer), in)) > 0)
            dump.append(buffer, read);
        std::fclose(in);
    }
    std::remove(path);
    return dump.find(needle) != std::string::npos;
}

flitzsound::AudioBuffer tonal_seed(int channels, int bits, size_t frames,
                                   uint32_t seed_value) {
    flitzsound::AudioBuffer audio;
    audio.sample_rate = 44100;
    audio.channels = channels;
    audio.bits_per_sample = bits;
    const double full = static_cast<double>(1ll << (bits - 2));
    std::mt19937 rng(seed_value);
    audio.planar.assign(static_cast<size_t>(channels),
                        std::vector<int32_t>(frames));
    for (size_t n = 0; n < frames; ++n) {
        const double t = static_cast<double>(n) / 44100.0;
        const double v = 0.6 * std::sin(2 * 3.14159265358979 * 440 * t) +
                         0.3 * std::sin(2 * 3.14159265358979 * 1234 * t) +
                         0.05 * (static_cast<double>(rng() % 2001) / 1000.0 - 1.0);
        audio.planar[0][n] = static_cast<int32_t>(v * full);
        if (channels > 1)
            audio.planar[1][n] = static_cast<int32_t>(v * full * 0.8);
    }
    return audio;
}

} // namespace

int main(int argc, char** argv) {
    const int iterations = argc > 1 ? std::atoi(argv[1]) : 2000;
    const uint32_t seed_value =
        argc > 2 ? static_cast<uint32_t>(std::strtoul(argv[2], nullptr, 10))
                 : 12345u;
    // Optional third argument: CRC-valid campaign iterations
    // (defaults to the raw-mutation count). Lets a long crafted-frame
    // campaign run without inflating campaign 1.
    const int crc_iterations = argc > 3 ? std::atoi(argv[3]) : iterations;
    // Seed: a real encoded file with tags, two channels, several frames.
    flitzsound::AudioBuffer audio;
    audio.sample_rate = 44100;
    audio.channels = 2;
    audio.bits_per_sample = 16;
    audio.planar.assign(2, std::vector<int32_t>(50000));
    std::mt19937 rng(seed_value);
    for (size_t n = 0; n < 50000; ++n) {
        audio.planar[0][n] = static_cast<int32_t>(rng() % 20001) - 10000;
        audio.planar[1][n] = audio.planar[0][n] / 2;
    }
    flitzsound::EncodeOptions options;
    options.effort = 3;
    options.frame_samples = 8192;
    options.tags = {{"TITLE", "fuzz seed"}, {"ARTIST", "FlitzSound"}};
    // Minimal JPEG-magic picture so mutations also cover the picture
    // block parser (magic sniffing, mime match, size cap).
    flitzsound::Picture picture;
    picture.bytes = {0xFF, 0xD8, 0xFF, 0xE0, 0, 16, 'J', 'F', 'I', 'F', 0};
    picture.bytes.resize(512, 0xAB);
    picture.bytes[510] = 0xFF;
    picture.bytes[511] = 0xD9;
    options.picture = picture;
    const std::vector<uint8_t> seed = flitzsound::encode(audio, options);

    for (int i = 0; i < iterations; ++i) {
        std::vector<uint8_t> mutated = seed;
        const int mutations = 1 + static_cast<int>(rng() % 8);
        for (int m = 0; m < mutations; ++m) {
            switch (rng() % 5) {
                case 0:
                    mutated[rng() % mutated.size()] =
                        static_cast<uint8_t>(rng() % 256);
                    break;
                case 1:
                    mutated.resize(rng() % (mutated.size() + 1));
                    if (mutated.empty()) mutated.push_back(0);
                    break;
                case 2: {
                    const size_t pos = rng() % mutated.size();
                    mutated.insert(mutated.begin() + static_cast<std::ptrdiff_t>(pos),
                                   static_cast<uint8_t>(rng() % 256));
                    break;
                }
                case 3: {
                    // Structured: stomp a 4- or 8-byte field with an
                    // extreme length/count value (header, block, frame
                    // and seek-table fields all get hit over a run).
                    static const uint64_t kExtreme[] = {
                        0, 1, 0x7FFFFFFFull, 0x80000000ull, 0xFFFFFFFFull,
                        0xFFFFFFFFFFFFFFFFull, 0x3D800030D40ull, 65536, 768000};
                    const uint64_t value = kExtreme[rng() % 9];
                    const size_t width = (rng() % 2) ? 8 : 4;
                    if (mutated.size() > width) {
                        const size_t pos = rng() % (mutated.size() - width);
                        for (size_t b = 0; b < width; ++b)
                            mutated[pos + b] =
                                static_cast<uint8_t>(value >> (8 * b));
                    }
                    break;
                }
                default: {
                    // Bit flips in a small window.
                    const size_t pos = rng() % mutated.size();
                    mutated[pos] ^= static_cast<uint8_t>(1u << (rng() % 8));
                    break;
                }
            }
        }
        LLVMFuzzerTestOneInput(mutated.data(), mutated.size());
    }
    // Pure garbage inputs.
    for (int i = 0; i < iterations / 4; ++i) {
        std::vector<uint8_t> garbage(rng() % 4096);
        for (auto& b : garbage) b = static_cast<uint8_t>(rng() % 256);
        LLVMFuzzerTestOneInput(garbage.data(), garbage.size());
    }
    // Campaign 2: CRC-valid crafted frames. Seeds cover effort 5/6
    // (NLMS + sign-sign leaves), 16/24/32-bit, mono/stereo.
    struct SeedFile {
        std::vector<uint8_t> file;
        std::vector<FrameRecord> records;
    };
    std::vector<SeedFile> seeds;
    const struct {
        int channels, bits, effort;
    } kSeedConfigs[] = {{2, 16, 6}, {2, 24, 6}, {1, 16, 5}, {2, 32, 5}};
    for (const auto& cfg : kSeedConfigs) {
        flitzsound::EncodeOptions seed_options;
        seed_options.effort = cfg.effort;
        seed_options.frame_samples = 2048;
        SeedFile s;
        const flitzsound::AudioBuffer seed_audio =
            tonal_seed(cfg.channels, cfg.bits, 2048, seed_value + cfg.bits);
        if (seeds.empty()) {
            // The effort-6 stereo seed must actually contain bitplane
            // (method 3) leaves with the NLMS cascade, or the
            // CRC-valid campaign is not auditing those paths.
            require_feature(
                dump_contains(seed_audio, seed_options,
                              "\"entropy_method\":3", &s.file),
                "bitplane method-3 leaf in tonal seed");
            require_feature(
                dump_contains(seed_audio, seed_options,
                              "\"enabled\":true"),
                "NLMS cascade leaf in tonal seed");
        } else {
            s.file = flitzsound::encode(seed_audio, seed_options);
        }
        s.records = frame_records(s.file);
        seeds.push_back(std::move(s));
    }
    // Sparse-PCM lane seeds (mode-5 wrappers: grid / mu-law index /
    // A-law index / decimation repeat-by-2 and interpolation), so
    // CRC-valid mutations reach every wrapper inverse path, not only
    // plain frames. Lane admission is asserted per seed: exact-size
    // admission means a seed whose material stops winning would
    // otherwise silently degrade to a plain frame.
    {
        flitzsound::EncodeOptions seed_options;
        seed_options.effort = 5;
        seed_options.frame_samples = 8192;
        // Block-grid: per-512-block quantization, w varying 1..6.
        flitzsound::AudioBuffer grid = tonal_seed(2, 16, 8192, seed_value + 7);
        for (size_t b = 0; b < 8192 / 512; ++b) {
            const int w = 1 + static_cast<int>(b % 6);
            for (size_t i = b * 512; i < (b + 1) * 512; ++i)
                for (int c = 0; c < 2; ++c)
                    grid.planar[c][i] = (grid.planar[c][i] >> w) << w;
        }
        // G.711 levels: snap tonal samples to the mu-law / A-law
        // decode tables (docs/FORMAT.md formulas).
        auto snap_to_levels = [](flitzsound::AudioBuffer& audio, bool mulaw) {
            std::vector<int32_t> levels;
            for (int code = 0; code < 256; ++code) {
                int magnitude = 0;
                bool negative = false;
                if (mulaw) {
                    const int u = ~code & 0xFF;
                    magnitude =
                        ((((u & 0x0F) << 3) + 0x84) << ((u >> 4) & 7)) - 0x84;
                    negative = (u & 0x80) != 0;
                } else {
                    const int u = code ^ 0x55;
                    const int exp = (u >> 4) & 7;
                    const int mant = u & 0x0F;
                    magnitude = exp == 0 ? (mant << 4) + 8
                                : exp == 1 ? (mant << 4) + 0x108
                                           : ((mant << 4) + 0x108)
                                                 << (exp - 1);
                    negative = (u & 0x80) != 0;
                }
                levels.push_back(negative ? -magnitude : magnitude);
            }
            std::sort(levels.begin(), levels.end());
            levels.erase(std::unique(levels.begin(), levels.end()),
                         levels.end());
            for (auto& channel : audio.planar)
                for (int32_t& v : channel) {
                    const auto it =
                        std::lower_bound(levels.begin(), levels.end(), v);
                    v = it == levels.end() ? levels.back() : *it;
                }
        };
        flitzsound::AudioBuffer mulaw = tonal_seed(2, 16, 8192, seed_value + 8);
        snap_to_levels(mulaw, true);
        flitzsound::AudioBuffer alaw = tonal_seed(2, 16, 8192, seed_value + 10);
        snap_to_levels(alaw, false);
        // Repeat-by-2 upsampling.
        flitzsound::AudioBuffer repeat = tonal_seed(2, 16, 8192, seed_value + 9);
        for (int c = 0; c < 2; ++c)
            for (size_t i = 0; i < 8192; i += 2)
                repeat.planar[c][i + 1] = repeat.planar[c][i];
        // Linear-interpolation-by-2 upsampling (frame-final odd is
        // the stored explicit sample).
        flitzsound::AudioBuffer interp = tonal_seed(2, 16, 8192, seed_value + 11);
        for (int c = 0; c < 2; ++c) {
            for (size_t j = 0; j + 1 < 8192 / 2; ++j)
                interp.planar[c][2 * j + 1] = static_cast<int32_t>(
                    (static_cast<int64_t>(interp.planar[c][2 * j]) +
                     interp.planar[c][2 * j + 2]) >>
                    1);
            interp.planar[c][8191] = c == 0 ? 12345 : -23456;
        }
        const struct {
            const flitzsound::AudioBuffer* audio;
            int lane;
            const char* what;
        } kSparseSeeds[] = {{&grid, 0, "sparse grid lane 0 seed"},
                            {&mulaw, 1, "sparse mu-law lane 1 seed"},
                            {&alaw, 2, "sparse A-law lane 2 seed"},
                            {&repeat, 3, "sparse decimation lane 3 seed"},
                            {&interp, 3, "sparse interpolation lane 3 seed"}};
        for (const auto& sparse : kSparseSeeds) {
            SeedFile s;
            s.file = flitzsound::encode(*sparse.audio, seed_options);
            const auto [mode, lane] = first_frame_mode_lane(s.file);
            require_feature(mode == 5 && lane == sparse.lane, sparse.what);
            s.records = frame_records(s.file);
            seeds.push_back(std::move(s));
        }
    }
    // Synth-program seed (kind-6 leaves): sustained multi-partial
    // pad, the shape test_synth_program / the synth-pad conformance
    // vector prove admits kind 6 at effort 8. Presence is asserted
    // from the residual dump, not assumed from the material.
    // 8192 frames (not 32768): effort-8 seed encoding trials the
    // mode-3 mlp48 submode per leaf, and CRC-valid mutations decode
    // it; at 32768 the sanitizer fuzz smoke timed out (2026-12-19).
    {
        const size_t frames = 8192;
        flitzsound::AudioBuffer pad;
        pad.sample_rate = 44100;
        pad.channels = 2;
        pad.bits_per_sample = 16;
        pad.planar.assign(2, std::vector<int32_t>(frames));
        std::mt19937 pad_rng(7);
        std::uniform_int_distribution<int> noise(-30, 30);
        const double freqs[2][6] = {{110.0, 220.7, 331.3, 442.9, 554.1, 661.7},
                                    {130.8, 261.9, 392.4, 523.5, 654.3, 785.9}};
        for (size_t i = 0; i < frames; ++i) {
            const double t = static_cast<double>(i) / 44100.0;
            for (int c = 0; c < 2; ++c) {
                double v = 0.0;
                for (int k = 0; k < 6; ++k) {
                    const double env =
                        0.55 + 0.45 * std::sin(2 * 3.14159265358979 *
                                                   (0.13 + 0.07 * k) * t +
                                               1.3 * k + c);
                    v += env * (9000.0 / (k + 1)) *
                         std::sin(2 * 3.14159265358979 * freqs[c][k] * t +
                                  0.7 * k);
                }
                pad.planar[c][i] = static_cast<int32_t>(v + noise(pad_rng));
            }
        }
        flitzsound::EncodeOptions seed_options;
        seed_options.effort = 8;
        seed_options.frame_samples = static_cast<uint32_t>(frames);
        SeedFile s;
        require_feature(dump_contains(pad, seed_options,
                                      "\"predictor_kind\":6", &s.file),
                        "kind-6 synth leaf in pad seed");
        s.records = frame_records(s.file);
        seeds.push_back(std::move(s));
    }
    // Payload pool for splicing across seeds/frames.
    std::vector<std::vector<uint8_t>> payload_pool;
    for (const auto& s : seeds)
        for (const auto& rec : s.records)
            payload_pool.emplace_back(
                s.file.begin() + static_cast<std::ptrdiff_t>(rec.payload),
                s.file.begin() +
                    static_cast<std::ptrdiff_t>(rec.payload + rec.payload_len));

    Outcome outcome;
    // Deterministic crafted templates first (cascade pump shapes).
    {
        const SeedFile& s = seeds[0];
        const struct {
            int64_t value;
            int k;
        } kPumps[] = {{1ll << 36, 31}, {-(1ll << 36), 31},
                      {1ll << 40, 31}, {1ll << 30, 20}};
        for (const auto& pump : kPumps) {
            const std::vector<uint8_t> payload =
                cascade_pump_payload(1023, pump.value, pump.k);
            exercise_crafted(
                splice_frame(s.file, s.records, 0, payload, 1024), outcome,
                true);
        }
        // Archival long sign-sign pumps: dense 1024, combiner 1024,
        // and the refused long step code 7.
        for (auto [order_code, step_code] :
             {std::pair{7, 0}, std::pair{7, 5}, std::pair{6, 4},
              std::pair{7, 7}}) {
            const std::vector<uint8_t> payload = cascade_pump_payload(
                1023, 1ll << 40, 31, order_code, step_code);
            exercise_crafted(
                splice_frame(s.file, s.records, 0, payload, 1024), outcome,
                true);
        }
        // Kind 7 template pumps: max-lag warm-up path and gain-2
        // feedback from huge residuals.
        exercise_crafted(
            splice_frame(s.file, s.records, 0,
                         template_pump_payload(1024, 1 << 20, 0, 0), 1024),
            outcome, true);
        exercise_crafted(
            splice_frame(s.file, s.records, 0,
                         template_pump_payload(8192, 4097, 1ll << 36, 31),
                         8192),
            outcome, true);
        exercise_crafted(
            splice_frame(s.file, s.records, 0,
                         template_pump_payload(8192, 4097, -(1ll << 36),
                                               31),
                         8192),
            outcome, true);
        // Fine-mu escape pumps (both stages) and the refused NLMS
        // order code 7 / nested escape.
        for (int nlms_mode : {1, 2, 3}) {
            const std::vector<uint8_t> payload = cascade_pump_payload(
                1023, 1ll << 40, 31, 5, 7, nlms_mode);
            exercise_crafted(
                splice_frame(s.file, s.records, 0, payload, 1024), outcome,
                true);
        }
        // Container hardening templates (2026-12-18): payload-length
        // claim beyond the format cap, seek-table byte offset lying
        // about the record chain, and a huge claimed total_samples.
        // Every surface must refuse from the headers alone -- in
        // particular decode_range with a huge requested count must
        // not allocate from the untrusted total, and StreamDecoder
        // must not buffer toward the claimed payload.
        {
            auto block_payload = [](const std::vector<uint8_t>& file,
                                    uint32_t type) {
                const uint32_t header_len = get_u32le(file.data() + 20);
                size_t pos = 24;
                while (pos + 8 <= header_len) {
                    const uint32_t block_len = get_u32le(file.data() + pos + 4);
                    if (get_u32le(file.data() + pos) == type) return pos + 8;
                    pos += 8 + block_len;
                }
                return file.size();
            };
            const uint32_t header_len = get_u32le(seed.data() + 20);
            std::vector<uint8_t> payload_claim = seed;
            put_u32le(payload_claim.data() + header_len + 4, 0xFFFFFFFFu);
            exercise_crafted(payload_claim, outcome, true);
            std::vector<uint8_t> seek_lie = seed;
            const size_t seek_at = block_payload(seek_lie, 0x00000003);
            const uint32_t seek_count = get_u32le(seek_lie.data() + seek_at);
            require_feature(seek_count > 1, "multi-entry seek table seed");
            uint8_t* last_byte_offset =
                seek_lie.data() + seek_at + 4 + 20 * (seek_count - 1) + 8;
            last_byte_offset[0] =
                static_cast<uint8_t>(last_byte_offset[0] + 1);
            exercise_crafted(seek_lie, outcome, true);
            std::vector<uint8_t> huge_total = seed;
            const size_t info_at = block_payload(huge_total, 0x80000001);
            for (int i = 0; i < 8; ++i)
                huge_total[info_at + 10 + i] =
                    static_cast<uint8_t>((1ull << 40) >> (8 * i));
            exercise_crafted(huge_total, outcome, true);
            try {
                (void)flitzsound::decode_range(huge_total, 0, 1ull << 40);
            } catch (const std::exception&) {
            }
        }
    }
    for (int i = 0; i < crc_iterations; ++i) {
        const SeedFile& s = seeds[rng() % seeds.size()];
        const size_t index = rng() % s.records.size();
        const FrameRecord& rec = s.records[index];
        std::vector<uint8_t> payload(
            s.file.begin() + static_cast<std::ptrdiff_t>(rec.payload),
            s.file.begin() +
                static_cast<std::ptrdiff_t>(rec.payload + rec.payload_len));
        uint32_t samples = rec.samples;
        switch (rng() % 8) {
            case 0: { // Byte mutations inside the payload.
                const int mutations = 1 + static_cast<int>(rng() % 16);
                for (int m = 0; m < mutations && !payload.empty(); ++m)
                    payload[rng() % payload.size()] =
                        static_cast<uint8_t>(rng() % 256);
                break;
            }
            case 1: { // Bit flips (small structural changes).
                const int mutations = 1 + static_cast<int>(rng() % 8);
                for (int m = 0; m < mutations && !payload.empty(); ++m)
                    payload[rng() % payload.size()] ^=
                        static_cast<uint8_t>(1u << (rng() % 8));
                break;
            }
            case 2: { // Run stomp: 0x00 / 0xFF / alternating window.
                if (!payload.empty()) {
                    const size_t pos = rng() % payload.size();
                    const size_t len = 1 + rng() % 64;
                    const uint8_t fill =
                        (rng() % 2) ? 0xFF : static_cast<uint8_t>(0x00);
                    for (size_t b = 0; b < len && pos + b < payload.size(); ++b)
                        payload[pos + b] = fill;
                }
                break;
            }
            case 3: // Splice a payload from another seed/frame.
                payload = payload_pool[rng() % payload_pool.size()];
                break;
            case 4: { // Truncate or extend the payload.
                if (rng() % 2 && payload.size() > 1) {
                    payload.resize(1 + rng() % payload.size());
                } else {
                    const size_t extra = rng() % 256;
                    for (size_t b = 0; b < extra; ++b)
                        payload.push_back(static_cast<uint8_t>(rng() % 256));
                }
                break;
            }
            case 5: { // Fully random / patterned payload.
                payload.assign(rng() % 4096, 0);
                const int pattern = static_cast<int>(rng() % 4);
                for (size_t b = 0; b < payload.size(); ++b)
                    payload[b] = pattern == 0 ? static_cast<uint8_t>(rng() % 256)
                                 : pattern == 1 ? 0xFF
                                 : pattern == 2 ? 0x00
                                                : static_cast<uint8_t>(b & 1 ? 0xAA : 0x55);
                if (payload.empty()) payload.push_back(0);
                break;
            }
            case 6: { // Sample-count mutation, payload intact.
                static const uint32_t kCounts[] = {1, 2, 17, 1024, 8191,
                                                   8192, 8193, 16384,
                                                   65536, 1u << 20,
                                                   (1u << 20) + 1, 0xFFFFFFFFu};
                samples = kCounts[rng() % 12];
                break;
            }
            default: { // Cascade pump with random magnitude/sign.
                const int shift = 24 + static_cast<int>(rng() % 17);
                const int64_t value = (rng() % 2 ? 1ll : -1ll) << shift;
                payload = cascade_pump_payload(1023, value, 31);
                samples = 1024;
                break;
            }
        }
        exercise_crafted(splice_frame(s.file, s.records, index, payload,
                                      samples),
                         outcome, i % 16 == 0);
    }
    std::printf("fuzz crc-valid: %d iterations, decoded %d, sha-fail %d, "
                "rejected %d, no crash\n",
                crc_iterations, outcome.decoded, outcome.sha_fail,
                outcome.rejected);
    std::printf("fuzz smoke: %d iterations (seed %u), no crash\n",
                iterations, seed_value);
    return 0;
}
#endif
