// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The .fls format is specified in docs/FORMAT.md. This file is the
// reference encoder/decoder. Decoding is integer-only and deterministic on
// every platform; floating point is used only inside the encoder's search,
// never in a way the decoder must reproduce.

#include "flitzsound/codec.hpp"

#include <algorithm>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <span>
#include <thread>
#include <tuple>
#include <stdexcept>
#include <unordered_map>

#if defined(_WIN32)
#include <io.h> // _commit/_fileno: fsync equivalent for checkpoint files
#else
#include <fcntl.h>  // open() for parent-directory fsync
#include <unistd.h> // fsync()
#endif

#include "flitzsound/bit_io.hpp"
#include "flitzsound/correction_table.hpp"
#include "flitzsound/cross_localmax_table.hpp"
#include "flitzsound/enhanced_tables.hpp"
#include "flitzsound/hash.hpp"
#include "flitzsound/learned_table_id.hpp"
#include "flitzsound/mode3_tables.hpp"
#include "flitzsound/range_coder.hpp"

namespace flitzsound {
namespace {

// ---------------------------------------------------------------------------
// Format constants (docs/FORMAT.md). Changing any of these is a format change.
// ---------------------------------------------------------------------------
constexpr char kMagic[8] = {'F', 'L', 'S', 'N', 'D', 0, 0, 1};
constexpr uint16_t kFormatMajor = 0; // Pre-1.0: format may still change.
constexpr uint16_t kFormatMinor = 1;
// Encoder-search version, bound into the checkpoint manifest
// fingerprint (see encode()). Bump this whenever a change to the
// encoder search can change output bytes for identical audio and
// options -- a new/changed lane, trial order, admission gate or
// trained table -- even when the format version does not move.
// Without the bump, resuming a checkpoint written by the older
// search would silently mix frame payloads from two searches
// (still lossless, byte-identical to neither); with it, the
// manifest mismatch fails closed and the encode restarts cleanly.
// This is a discipline, not a detection mechanism: nothing hashes
// the search code, so a search change that forgets the bump keeps
// the old hole. Format-version changes need no bump here; the
// fingerprint binds kFormatMajor/kFormatMinor separately.
constexpr uint32_t kEncoderSearchVersion = 1;
constexpr uint32_t kMaxChannels = 8;
constexpr uint32_t kMaxFrameSamples = 1u << 20;
constexpr int kMaxLpcOrder = 32;
constexpr int kMaxPitchLag = 4096;
// Kind 7 (bar template): long-lag template + LPC on the correction,
// lag above the pitch range up to the largest frame. The template is
// decoded history in the same frame, so frames stay independently
// decodable and seekable exactly as before.
constexpr int kMinTemplateLag = 4097;
constexpr int kMaxTemplateLag = 1 << 20;
// Section template (B12 generalization of kind 7, docs/FORMAT.md
// "Section history"): when the header must-understand bit 0 is set, a
// kind-7 leaf may reference decoded PCM history before its frame, at
// lags up to 2^23 samples (~190 s at 44.1 kHz). The template sample
// is the stream-coordinate value at the referenced absolute position
// under the current frame's decorrelation mode/coefficient and
// wasted-bits shift, so the reference is well-defined across frames
// whose decorrelation choices differ. Files without the flag keep
// the original frame-local kind-7 semantics exactly (lag <= 2^20,
// warm-up rule frame-relative), and decoders predating the flag
// refuse flagged files at the header, failing closed.
constexpr int kMaxSectionLag = 1 << 23;
constexpr uint32_t kMustUnderstandSectionHistory = 1u << 0;

// Hard cap on one frame record's payload, normative in
// docs/FORMAT.md: PCM bytes plus one byte per sample per channel of
// expansion headroom (decorrelation widens streams by at most 2
// bits; the reference encoder's exact-size portfolio includes
// verbatim leaves, so it never approaches this) plus 64 KiB for
// segment/synth/grid headers. The cap is what bounds a streaming
// decoder's buffer: a record header claiming more is refused as
// soon as its 12 bytes arrive, before any payload is buffered.
uint64_t max_frame_payload(uint32_t channels, uint32_t bits_per_sample,
                           uint32_t frame_len) {
    return static_cast<uint64_t>(channels) * frame_len *
               ((bits_per_sample + 8) / 8) +
           (64u << 10);
}

// Metadata block types (TLV). Types with the high bit set are critical:
// a decoder that does not understand one must refuse the file.
constexpr uint32_t kBlockStreamInfo = 0x80000001;
constexpr uint32_t kBlockTags = 0x00000002;
constexpr uint32_t kBlockSeekTable = 0x00000003;
constexpr uint32_t kBlockPadding = 0x00000004;
constexpr uint32_t kBlockPicture = 0x00000005;
// Critical: learned-table identity (docs/FORMAT.md "Table version").
// Payload is u32 table version + 32-byte SHA-256 of the decoder-known
// learned tables (tools/learned_table_id.py). Critical so decoders
// predating it refuse the file at the header instead of decoding
// with whatever tables they happen to carry.
constexpr uint32_t kBlockTableVersion = 0x80000006;
constexpr size_t kMaxPictureBytes = 2u << 20; // 2 MiB hard limit.

// Auto frame-size policy (frame_samples == 0), measured 2026-12-15 on
// pop/Komiku/Loyalty (44.1 kHz/16) + Haydn (48 kHz/24), 20 s excerpts,
// exact bytes (docs/CODEC.md "Long frames"). Frames reset NLMS/sign-sign
// weights, bitplane contexts and predictor side information, so longer
// frames compress better with diminishing returns; the cost is seek
// granularity and error containment (one frame is the smallest seekable /
// independently decodable unit), declared in the header seek table.
//   effort 0-4: rate-based, ~0.37 s at 44.1/48 kHz (16384) -- fast,
//               fine-grained seek.
//   effort 5:   65536 at 44.1/48 kHz (~1.5 s), -0.73% vs 16384 total.
//   effort 6-7: 131072 (~3 s).
//   effort 8-9: 262144 (~6 s, archival).
//   effort 10:  524288 (~12 s) for the streaming encoder, which cannot
//               look ahead; the whole-file encoder instead exact-trials
//               frame partitions per archival epoch (see encode()).
// Tiers scale with sample rate to hold those durations roughly constant,
// capped at kMaxFrameSamples. Explicit frame_samples always overrides.
uint32_t auto_frame_samples(int effort, uint32_t sample_rate) {
    if (effort < 5) {
        uint32_t frame = 4096;
        while (frame < 65536 && frame * 4 < sample_rate) frame *= 2;
        return frame;
    }
    // Target duration in half-seconds: e5 ~1.5 s, e6-7 ~3 s, e8-9 ~6 s,
    // e10 ~12 s.
    const uint32_t half_seconds =
        effort >= 10 ? 24 : effort >= 8 ? 12 : effort >= 6 ? 6 : 3;
    uint32_t frame = 16384;
    while (frame < kMaxFrameSamples &&
           static_cast<uint64_t>(frame) * 2 * 2 <=
               static_cast<uint64_t>(sample_rate) * half_seconds)
        frame *= 2;
    while (frame > 4096 &&
           static_cast<uint64_t>(frame) * 2 >
               static_cast<uint64_t>(sample_rate) * half_seconds * 2)
        frame /= 2;
    return frame;
}

// Segment-tree portfolio gates (large NLMS orders, sign-sign stage,
// pitch/cross-FIR candidates, DDS, split depth) are keyed on segment
// depth, which was calibrated when the auto frame was 16384 samples:
// depth d then meant a segment of 16384 >> d samples. With long auto
// frames the same absolute segment length sits deeper in the tree, so
// depth-keyed gates silently withdrew candidates from exactly the
// leaves that used them before -- measured 2026-12-16 on held-out
// 76_komiku_we_need_a_plan at effort 6: auto 131072 frame 1,540,670 B
// vs 1,506,832 B at frame 16384 (+2.25%), the worst of 8/33 e6
// regressions in the db534b6 rerun. Starting the tree at a negative
// gate depth offset by floor(log2(nominal_frame_samples / 16384))
// makes every gate a function of absolute segment length again (a
// segment of length L gets the portfolio a length-L segment had in
// a 16384 frame), while decorrelation, wasted-bits and predictor
// history still persist across the whole long frame. The nominal
// frame size is used, not the actual length, so a partial final
// frame gets the same portfolio as full frames (measured better
// than actual-length gating on 76/75/92_komiku/jesse e6 final
// frames: -2,744/-1,926/-156 B). Nominal frames of at most 16384
// samples keep gate depth 0, so explicit small-frame behaviour is
// unchanged. Encoder-only; the format is unchanged (actual tree
// depth can now reach 10 for a 2^20 frame split to 1024-sample
// leaves, still far under the decoder's 32-level refusal).
int segment_gate_depth(size_t nominal_frame_samples) {
    int depth = 0;
    for (size_t ref = 16384; ref * 2 <= nominal_frame_samples; ref *= 2) --depth;
    return depth;
}

void put_u16(std::vector<uint8_t>& out, uint16_t v) {
    out.push_back(static_cast<uint8_t>(v));
    out.push_back(static_cast<uint8_t>(v >> 8));
}
void put_u32(std::vector<uint8_t>& out, uint32_t v) {
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<uint8_t>(v >> (8 * i)));
}
void put_u64(std::vector<uint8_t>& out, uint64_t v) {
    for (int i = 0; i < 8; ++i) out.push_back(static_cast<uint8_t>(v >> (8 * i)));
}
uint16_t get_u16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }
uint32_t get_u32(const uint8_t* p) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i) v |= static_cast<uint32_t>(p[i]) << (8 * i);
    return v;
}
uint64_t get_u64(const uint8_t* p) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) v |= static_cast<uint64_t>(p[i]) << (8 * i);
    return v;
}

// Embedded picture validation, shared by encoder (invalid_argument)
// and decoder (runtime_error via the caller wrapping the message).
// Only JPEG/PNG/WebP, identified by magic bytes alone; the declared
// mime, when present, must match the sniffed type exactly. No URL
// form exists in the format, so nothing here can trigger a fetch.
const char* sniff_picture_mime(const uint8_t* data, size_t size) {
    if (size >= 3 && data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF)
        return "image/jpeg";
    static constexpr uint8_t kPngMagic[8] = {0x89, 0x50, 0x4E, 0x47,
                                             0x0D, 0x0A, 0x1A, 0x0A};
    if (size >= 8 && std::memcmp(data, kPngMagic, 8) == 0) return "image/png";
    if (size >= 12 && std::memcmp(data, "RIFF", 4) == 0 &&
        std::memcmp(data + 8, "WEBP", 4) == 0)
        return "image/webp";
    return nullptr;
}

// Returns an error message, or nullptr when the picture is valid.
// On success *mime_out (if given) receives the sniffed mime.
const char* validate_picture(const uint8_t* data, size_t size,
                             const std::string& declared_mime,
                             std::string* mime_out) {
    if (size == 0) return "picture is empty";
    if (size > kMaxPictureBytes) return "picture exceeds 2 MiB limit";
    const char* sniffed = sniff_picture_mime(data, size);
    if (!sniffed) return "picture is not JPEG, PNG or WebP (bad magic)";
    if (!declared_mime.empty() && declared_mime != sniffed)
        return "picture mime does not match image magic";
    if (mime_out) *mime_out = sniffed;
    return nullptr;
}

int64_t clamp_i64(int64_t v, int64_t lo, int64_t hi) { return std::max(lo, std::min(hi, v)); }

// Floor division by 2^shift for possibly negative values, defined exactly
// (arithmetic shift of negative numbers is implementation-defined pre-C++20
// and we do not rely on it anywhere in the normative decode path).
int64_t floor_div_pow2(int64_t v, int shift) {
    if (shift == 0) return v;
    if (v >= 0) return v >> shift;
    // Unsigned magnitude: -v would overflow for INT64_MIN, which crafted
    // residual sequences can approach through the NLMS cascade.
    const uint64_t mag = static_cast<uint64_t>(-(v + 1)) + 1;
    return -static_cast<int64_t>((mag + ((1ull << shift) - 1)) >> shift);
}

// ---------------------------------------------------------------------------
// Residual entropy coding: two methods, encoder keeps the smaller.
// ---------------------------------------------------------------------------

// Method 0: Rice coding with a single parameter per segment.
// Chooses the Rice parameter exactly as before (mean-based estimate,
// neighbours checked) and also returns the exact coded bit count, so
// callers never need a separate estimation pass over the residuals.
size_t best_rice_bits(const int64_t* data, size_t count, int& k_out) {
    if (count == 0) {
        k_out = 0;
        return 0;
    }
    double mean = 0;
    for (size_t i = 0; i < count; ++i) {
        const int64_t r = data[i];
        const uint64_t mag = r >= 0 ? static_cast<uint64_t>(r)
                                    : static_cast<uint64_t>(-(r + 1)) + 1;
        mean += static_cast<double>(mag);
    }
    mean /= static_cast<double>(count);
    int k = mean > 0.5 ? static_cast<int>(std::floor(std::log2(mean))) : 0;
    k = std::max(0, std::min(30, k));
    // Check neighbours in one pass; the mean-based estimate can be off by one.
    size_t quotient_bits[3] = {0, 0, 0};
    const bool lo_valid = k >= 1;
    const bool hi_valid = k <= 29;
    for (size_t j = 0; j < count; ++j) {
        const int64_t r = data[j];
        const uint64_t mag = r >= 0 ? static_cast<uint64_t>(r)
                                    : static_cast<uint64_t>(-(r + 1)) + 1;
        const uint64_t mapped = mag * 2 - (r < 0 ? 1 : 0);
        if (lo_valid) quotient_bits[0] += static_cast<size_t>(mapped >> (k - 1));
        quotient_bits[1] += static_cast<size_t>(mapped >> k);
        if (hi_valid) quotient_bits[2] += static_cast<size_t>(mapped >> (k + 1));
    }
    size_t bits[3];
    for (int i = 0; i < 3; ++i) {
        const int cand = k - 1 + i;
        bits[i] = (cand >= 0 && cand <= 30)
                      ? quotient_bits[i] + count * (1 + static_cast<size_t>(cand))
                      : SIZE_MAX;
    }
    int best = k;
    size_t best_bits = bits[1];
    for (int i = 0; i < 3; ++i) {
        const int cand = k - 1 + i;
        if (cand >= 0 && cand <= 30 && bits[i] < best_bits) {
            best_bits = bits[i];
            best = cand;
        }
    }
    k_out = best;
    return best_bits;
}

size_t best_rice_bits(const std::vector<int64_t>& residuals, int& k_out) {
    return best_rice_bits(residuals.data(), residuals.size(), k_out);
}

void write_rice(BitWriter& w, const int64_t* residuals, size_t count, int k) {
    for (size_t i = 0; i < count; ++i) {
        const int64_t r = residuals[i];
        const uint64_t mapped = r >= 0 ? static_cast<uint64_t>(r) * 2
                                       : static_cast<uint64_t>(-r) * 2 - 1;
        uint64_t quotient = mapped >> k;
        while (quotient > 0) {
            const int chunk = static_cast<int>(std::min<uint64_t>(quotient, 64));
            w.write_bits(0, chunk);
            quotient -= static_cast<uint64_t>(chunk);
        }
        w.write_bit(1);
        if (k > 0) w.write_bits(mapped & ((1ull << k) - 1), k);
    }
}

int64_t read_rice_one(BitReader& r, int k) {
    uint64_t quotient = 0;
    while (r.read_bit() == 0) {
        ++quotient;
        // Bound the mapped value before shifting: quotient << k must
        // not wrap, and coded residuals are capped at 2^62 (see
        // read_residuals) so reconstruction arithmetic cannot overflow.
        if (quotient > (1ull << 62) >> k)
            throw std::runtime_error("flsound: Rice quotient too large");
    }
    const uint64_t mapped = (quotient << k) | (k > 0 ? r.read_bits(k) : 0);
    if (mapped % 2 == 0) return static_cast<int64_t>(mapped / 2);
    return -static_cast<int64_t>((mapped + 1) / 2);
}

// Method 1: context-adaptive binary arithmetic coding. Contexts are keyed by
// a local scale estimate (integer EMA of |residual|), so quiet and loud
// passages get separate probability models. All adaptation is integer-only.
struct ResidualContextModel {
    static constexpr int kBuckets = 28;
    AdaptiveProb zero[kBuckets];
    AdaptiveProb sign[kBuckets];
    AdaptiveProb length_bit[kBuckets][12]; // Unary length of Exp-Golomb code.
    AdaptiveProb suffix_bit[16];
    int64_t ema_q8 = 256; // EMA of |r|, scaled by 256. Starts at 1.0.

    int bucket() const {
        const uint64_t v = static_cast<uint64_t>(ema_q8 >> 8) + 1;
        return std::min(kBuckets - 1, std::bit_width(v) - 1);
    }
    void observe(int64_t r) {
        // Coded residuals are capped at 2^62, so |r| << 8 would
        // overflow; clamp the magnitude first. The bucket index
        // saturates far below this, so legitimate files (residuals
        // bounded by stream width plus predictor gain) are unaffected.
        uint64_t mag = r >= 0 ? static_cast<uint64_t>(r)
                              : static_cast<uint64_t>(-(r + 1)) + 1;
        if (mag > (1ull << 54)) mag = 1ull << 54;
        const int64_t mag_q8 = static_cast<int64_t>(mag << 8);
        ema_q8 += (mag_q8 - ema_q8) >> 5;
        if (ema_q8 < 0) ema_q8 = 0;
    }
};

// byte_limit: abandon (return empty) once emitted bytes exceed it;
// the finished stream can only grow, so a trial that crosses the
// incumbent's size can never be selected. SIZE_MAX = no limit.
std::vector<uint8_t> encode_residuals_arith(const std::vector<int64_t>& residuals,
                                            size_t byte_limit = SIZE_MAX) {
    BinaryRangeEncoder enc;
    enc.reserve(residuals.size());
    ResidualContextModel model;
    size_t index = 0;
    for (int64_t r : residuals) {
        if ((++index & 1023) == 0 && enc.bytes_emitted() > byte_limit)
            return {};
        const int b = model.bucket();
        const int is_zero = (r == 0) ? 1 : 0;
        enc.encode_bit(is_zero, model.zero[b].p1);
        model.zero[b].update(is_zero);
        if (!is_zero) {
            const int sign_bit = r < 0 ? 1 : 0;
            enc.encode_bit(sign_bit, model.sign[b].p1);
            model.sign[b].update(sign_bit);
            uint64_t m = static_cast<uint64_t>(r >= 0 ? r : -r) - 1; // >= 0
            // Exp-Golomb: unary length, then suffix bits.
            const uint64_t code_num = m + 1;
            const int length = std::bit_width(code_num) - 1;
            for (int i = 0; i < length; ++i) {
                AdaptiveProb& ctx = model.length_bit[b][std::min(i, 11)];
                enc.encode_bit(0, ctx.p1);
                ctx.update(0);
            }
            {
                AdaptiveProb& ctx = model.length_bit[b][std::min(length, 11)];
                enc.encode_bit(1, ctx.p1);
                ctx.update(1);
            }
            for (int i = length - 1; i >= 0; --i) {
                const int bit = static_cast<int>((code_num >> i) & 1u);
                AdaptiveProb& ctx = model.suffix_bit[std::min(i, 15)];
                enc.encode_bit(bit, ctx.p1);
                ctx.update(bit);
            }
        }
        model.observe(r);
    }
    return enc.finish();
}

std::vector<int64_t> decode_residuals_arith(const std::vector<uint8_t>& data, size_t count) {
    BinaryRangeDecoder dec(data.data(), data.size());
    ResidualContextModel model;
    std::vector<int64_t> out;
    out.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        const int b = model.bucket();
        const int is_zero = dec.decode_bit(model.zero[b].p1);
        model.zero[b].update(is_zero);
        int64_t r = 0;
        if (!is_zero) {
            const int sign_bit = dec.decode_bit(model.sign[b].p1);
            model.sign[b].update(sign_bit);
            int length = 0;
            for (;;) {
                AdaptiveProb& ctx = model.length_bit[b][std::min(length, 11)];
                const int bit = dec.decode_bit(ctx.p1);
                ctx.update(bit);
                if (bit) break;
                ++length;
                if (length > 62) throw std::runtime_error("flsound: residual magnitude too large");
            }
            uint64_t code_num = 1ull << length;
            for (int j = length - 1; j >= 0; --j) {
                AdaptiveProb& ctx = model.suffix_bit[std::min(j, 15)];
                const int bit = dec.decode_bit(ctx.p1);
                ctx.update(bit);
                if (bit) code_num |= (1ull << j);
            }
            const int64_t magnitude = static_cast<int64_t>(code_num); // m + 1 = |r|
            r = sign_bit ? -magnitude : magnitude;
        }
        model.observe(r);
        out.push_back(r);
    }
    return out;
}

// Method 3: bitplane context arithmetic (SAC/PAQ-style online context
// mixing groundwork). Zigzag residuals coded plane by plane, MSB first;
// contexts key on plane, own higher-bit significance, and neighbour
// significance (known at decode time because higher planes of the whole
// segment decode first). Integer-only adaptation, exact-size admission
// against the other methods, so it can never make a file larger.
// Sliding-window maximum of bit_width(z) over neighbours within
// +-8 samples, excluding the centre; the local-max bucket is
// clamp(window_max - plane - 1, 0, 7). Decoder-causal: at plane p
// the partial z values carry exactly the bits above p, so their
// bit widths give the same bucket as the full values.
// Cross-channel coded residuals of stream 0, retained by sample
// index within the frame so stream 1's bitplane coder (mode 2) can
// condition on them. `known` is false for warm-up samples and
// constant/verbatim leaves; those use the unknown cross bucket.
struct CrossResiduals {
    std::vector<uint64_t> z;
    std::vector<char> known;
    void resize(size_t n) { z.assign(n, 0); known.assign(n, 0); }
    void store(size_t index, int64_t residual) {
        if (index >= z.size()) return;
        z[index] = residual >= 0
                       ? static_cast<uint64_t>(residual) * 2
                       : static_cast<uint64_t>(-residual) * 2 - 1;
        known[index] = 1;
    }
    bool known_at(size_t index) const {
        return index < z.size() && known[index];
    }
    uint64_t z_at(size_t index) const { return z[index]; }
    int64_t r_at(size_t index) const {
        const uint64_t v = z[index];
        return (v % 2 == 0) ? static_cast<int64_t>(v / 2)
                            : -static_cast<int64_t>((v + 1) / 2);
    }
    int bucket(size_t index, int plane) const {
        if (index >= z.size() || !known[index]) return 16;
        const uint64_t cz = z[index];
        const int mag = std::min(7, std::bit_width(cz >> (plane + 1)));
        return mag * 2 + static_cast<int>((cz >> plane) & 1u);
    }
};

struct WindowMax {
    int counts[64] = {};
    int cur_max = 0;
    void reset(const std::vector<int>& bw) {
        std::memset(counts, 0, sizeof counts);
        cur_max = 0;
        const int n = static_cast<int>(bw.size());
        for (int j = 1; j <= 8 && j < n; ++j) add(bw[j]);
    }
    void add(int v) {
        ++counts[v];
        if (v > cur_max) cur_max = v;
    }
    void remove(int v) {
        if (--counts[v] == 0 && v == cur_max)
            while (cur_max > 0 && counts[cur_max] == 0) --cur_max;
    }
    void advance(const std::vector<int>& bw, int i) {
        const int n = static_cast<int>(bw.size());
        if (i - 8 >= 0) remove(bw[i - 8]);
        add(bw[i]);
        if (i + 1 < n) remove(bw[i + 1]);
        if (i + 1 + 8 < n) add(bw[i + 1 + 8]);
    }
    int bucket(int plane) const {
        return std::max(0, std::min(7, cur_max - plane - 1));
    }
};

struct BitplaneModel {
    // Per-leaf exact choice (u1 in method 3 header): encoder trials
    // the plain model (flag 0) against the enhanced model (flag 1)
    // and keeps the smaller complete payload. Enhanced =
    // ICM count-state primary/second probabilities + ISSE table +
    // integer ISSE logit stage + learned correction table +
    // local-max correction table, adaptation rate shift 6.
    // Joint held-out measurement 2026-12-16 (tools/joint_stack_probe,
    // fresh effort-5 dumps, frozen performer split): -0.314% exact
    // bits vs the previous correction-flag model, 33/33 tracks.
    // The ctx-EMA bias stage measured in the same stack hurt
    // (-0.265% with it) and is not part of the bundle.
    bool enhanced = false;
    // Mode 2 (enhanced + cross-channel online context, second
    // stereo stream only): cross contexts mixed in before the ISSE
    // logit stage, cross-trained local-max table. Held-out
    // 2026-12-16: -0.467% vs previous model, -0.154% vs enhanced
    // alone, 27/33 tracks (tools/joint_cross_probe.cpp).
    bool cross_enabled = false;
    AdaptiveProb cross[24][17];
    // [plane bucket][self_sig][prev_sig][next_sig]
    AdaptiveProb ctx[24][2][2][2];
    // Second model: [plane bucket][prev higher-bit magnitude bucket].
    AdaptiveProb ctx2[24][8];
    // SSE secondary model: [plane bucket][primary probability bucket].
    AdaptiveProb sse[24][16];
    // Enhanced state: ICM count states, ISSE table keyed by
    // [bucket][primary prob bucket][primary-context bit history 3],
    // ISSE logit weights per count state (512, plane-class 1).
    struct CountState {
        uint16_t c0 = 0, c1 = 0;
        int prob() const { // alpha = 0.05, exact rational
            const uint64_t num = (20ull * c1 + 1) * 32768;
            const uint64_t den = 20ull * (c0 + c1) + 2;
            return static_cast<int>(
                std::max<uint64_t>(1, std::min<uint64_t>(32767, num / den)));
        }
        void update(int bit) {
            if (bit) { if (c1 < 60000) ++c1; }
            else { if (c0 < 60000) ++c0; }
            if (c0 + c1 > 256) { c0 >>= 1; c1 >>= 1; }
        }
        int state_id(int last) const {
            return (std::min<int>(c0, 15) * 16 +
                    std::min<int>(c1, 15)) * 2 + last;
        }
    };
    CountState cs_ctx[24][8], cs_ctx2[24][8];
    AdaptiveProb isse[24][16][8];
    uint16_t hist_ctx[24][8] = {};
    uint8_t last_ctx[24][8] = {};
    int32_t iw0[512], iw1[512]; // Q16 ISSE logit weights
    // Pending-bit state for update().
    AdaptiveProb* pend_prob = nullptr;
    AdaptiveProb* pend_second = nullptr;
    AdaptiveProb* pend_sse = nullptr;
    AdaptiveProb* pend_isse = nullptr;
    AdaptiveProb* pend_cross = nullptr;
    int pend_bucket = 0, pend_cidx = 0, pend_pmb = 0, pend_sid = 0;
    int pend_p = 0;
    // Pre-update component probabilities (mode-3 mlp features).
    int pend_isse_prob = 16384;
    int pend_cross_prob = 16384;
    int32_t pend_ix = 0;
    // Cold-start prior (decoder-known constant): SSE/ISSE contexts
    // start at their primary-probability bucket centre instead of 0.5.
    BitplaneModel() {
        for (int b = 0; b < 24; ++b)
            for (int pb = 0; pb < 16; ++pb) {
                sse[b][pb].p1 = static_cast<uint32_t>(pb * 2048 + 1024);
                for (int h = 0; h < 8; ++h)
                    isse[b][pb][h].p1 =
                        static_cast<uint32_t>(pb * 2048 + 1024);
            }
        for (int i = 0; i < 512; ++i) { iw0[i] = 65536; iw1[i] = 0; }
    }
    static int odds_scale(int p, int delta_q) {
        if (delta_q == 0 || p == 0) return p;
        const uint64_t factor =
            detail::kCorrectionExpQ16[delta_q + 127];
        const uint64_t num = static_cast<uint64_t>(p) * factor;
        const uint64_t out =
            (num * 32768) /
            (num + static_cast<uint64_t>(32768 - p) * 65536);
        return static_cast<int>(
            std::max<uint64_t>(1, std::min<uint64_t>(32767, out)));
    }
    // Probability for the next bit; call update(bit) after coding it.
    int probability(int bucket, int self_sig, int cidx, int pmb,
                    int lm_bucket, AdaptiveProb& prob,
                    AdaptiveProb& second, int cross_bucket = 16) {
        const int pb = std::min(15, static_cast<int>(prob.p1 >> 11));
        pend_prob = &prob;
        pend_second = &second;
        pend_sse = &sse[bucket][pb];
        pend_isse = nullptr;
        pend_cross = nullptr;
        pend_bucket = bucket;
        pend_cidx = cidx;
        pend_pmb = pmb;
        if (!enhanced) {
            pend_p = static_cast<int>(
                (2 * prob.p1 + second.p1 + pend_sse->p1) >> 2);
            return pend_p;
        }
        pend_isse = &isse[bucket][pb][hist_ctx[bucket][cidx] & 7];
        pend_isse_prob = static_cast<int>(pend_isse->p1);
        pend_cross_prob = 16384;
        int p_mix;
        if (cross_enabled) {
            pend_cross = &cross[bucket][cross_bucket];
            pend_cross_prob = static_cast<int>(pend_cross->p1);
            p_mix = (2 * cs_ctx[bucket][cidx].prob() +
                     cs_ctx2[bucket][pmb].prob() +
                     static_cast<int>(pend_isse->p1) +
                     2 * static_cast<int>(pend_cross->p1)) /
                    6;
        } else {
            p_mix = (2 * cs_ctx[bucket][cidx].prob() +
                     cs_ctx2[bucket][pmb].prob() +
                     static_cast<int>(pend_isse->p1)) >> 2;
        }
        p_mix = std::max(1, std::min(32767, p_mix));
        // Integer ISSE logit stage (lr 0.005, Q16 weights, Q12
        // logit / Q15 sigmoid tables in enhanced_tables.hpp).
        pend_sid = cs_ctx[bucket][cidx].state_id(last_ctx[bucket][cidx]);
        pend_ix = detail::kLogitQ12[p_mix];
        int64_t a_q12 = (static_cast<int64_t>(iw0[pend_sid]) * pend_ix >> 16) +
                        (iw1[pend_sid] >> 4);
        a_q12 = std::max<int64_t>(-32768, std::min<int64_t>(32768, a_q12));
        p_mix = detail::kSigmoidQ15[(a_q12 >> 4) + 2048];
        pend_p = p_mix;
        // Learned correction table, then local-max table, both
        // int8 logit deltas applied by integer odds scaling.
        const int p_corr = odds_scale(
            p_mix, detail::kCorrectionDeltaQ[p_mix >> 10][bucket][self_sig]);
        return odds_scale(
            p_corr,
            cross_enabled
                ? detail::kCrossLocalMaxDeltaQ[p_mix >> 10][bucket]
                                              [self_sig][lm_bucket]
                : detail::kLocalMaxDeltaQ[p_mix >> 10][bucket][self_sig]
                                         [lm_bucket]);
    }
    void update(int bit) {
        const int rate = enhanced ? 6 : 5;
        pend_prob->update(bit, rate);
        pend_second->update(bit, rate);
        pend_sse->update(bit, rate);
        if (!enhanced) return;
        pend_isse->update(bit); // rate shift 5
        if (pend_cross) pend_cross->update(bit);
        const int64_t err_q12 = (pend_p >> 3) - (bit ? 4096 : 0);
        iw1[pend_sid] -= static_cast<int32_t>(err_q12 * 4 / 50);
        iw0[pend_sid] -=
            static_cast<int32_t>(err_q12 * pend_ix / 51200);
        iw0[pend_sid] = std::max(0, std::min(262144, iw0[pend_sid]));
        iw1[pend_sid] = std::max(-262144, std::min(262144, iw1[pend_sid]));
        cs_ctx[pend_bucket][pend_cidx].update(bit);
        cs_ctx2[pend_bucket][pend_pmb].update(bit);
        last_ctx[pend_bucket][pend_cidx] = static_cast<uint8_t>(bit);
        hist_ctx[pend_bucket][pend_cidx] = static_cast<uint16_t>(
            ((hist_ctx[pend_bucket][pend_cidx] << 1) | bit) & 0xFFFF);
    }
    static int prev_mag_bucket(uint64_t prev_z, int plane) {
        return std::min(7, std::bit_width(prev_z >> (plane + 1)));
    }
};

std::vector<uint8_t> encode_residuals_bitplane(
    const std::vector<int64_t>& residuals, int& max_plane_out,
    bool enhanced, size_t byte_limit = SIZE_MAX,
    const CrossResiduals* cross = nullptr, size_t cross_offset = 0) {
    std::vector<uint64_t> z(residuals.size());
    std::vector<int> bw(residuals.size());
    uint64_t max_z = 0;
    for (size_t i = 0; i < residuals.size(); ++i) {
        const int64_t r = residuals[i];
        z[i] = r >= 0 ? static_cast<uint64_t>(r) * 2
                      : static_cast<uint64_t>(-r) * 2 - 1;
        bw[i] = std::bit_width(z[i]);
        max_z = std::max(max_z, z[i]);
    }
    const int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    max_plane_out = max_plane;
    BinaryRangeEncoder enc;
    enc.reserve(residuals.size());
    BitplaneModel model;
    model.enhanced = enhanced;
    model.cross_enabled = enhanced && cross != nullptr;
    std::vector<uint8_t> significant(residuals.size(), 0);
    WindowMax wm;
    for (int plane = max_plane; plane >= 0; --plane) {
        if (enc.bytes_emitted() > byte_limit) return {};
        const int bucket = std::min(plane, 23);
        wm.reset(bw);
        int prev_sig = 0;
        uint64_t prev_z = 0;
        for (size_t i = 0; i < z.size(); ++i) {
            const int bit = static_cast<int>((z[i] >> plane) & 1u);
            const int self_sig = significant[i];
            const int next_sig =
                i + 1 < z.size() ? significant[i + 1] : 0;
            AdaptiveProb& prob =
                model.ctx[bucket][self_sig][prev_sig][next_sig];
            const int pmb = BitplaneModel::prev_mag_bucket(prev_z, plane);
            AdaptiveProb& second = model.ctx2[bucket][pmb];
            const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
            enc.encode_bit(bit, model.probability(
                                    bucket, self_sig, cidx, pmb,
                                    wm.bucket(plane), prob, second,
                                    cross ? cross->bucket(cross_offset + i,
                                                          plane)
                                          : 16));
            model.update(bit);
            if (bit) significant[i] = 1;
            prev_sig = significant[i];
            prev_z = z[i];
            wm.advance(bw, static_cast<int>(i));
        }
    }
    return enc.finish();
}

std::vector<int64_t> decode_residuals_bitplane(
    const std::vector<uint8_t>& data, size_t count, int max_plane,
    bool enhanced, const CrossResiduals* cross = nullptr,
    size_t cross_offset = 0) {
    if (max_plane < 0 || max_plane > 62)
        throw std::runtime_error("flsound: invalid bitplane count");
    BinaryRangeDecoder dec(data.data(), data.size());
    BitplaneModel model;
    model.enhanced = enhanced;
    model.cross_enabled = enhanced && cross != nullptr;
    std::vector<uint64_t> z(count, 0);
    std::vector<int> bw(count, 0); // bit_width of partial z
    std::vector<uint8_t> significant(count, 0);
    WindowMax wm;
    for (int plane = max_plane; plane >= 0; --plane) {
        const int bucket = std::min(plane, 23);
        wm.reset(bw);
        AdaptiveProb (*ctx)[2][2] = model.ctx[bucket];
        AdaptiveProb* ctx2 = model.ctx2[bucket];
        int prev_sig = 0;
        int prev_bw = 0;
        const uint64_t plane_bit = 1ull << plane;
        for (size_t i = 0; i < count; ++i) {
            const int self_sig = significant[i];
            const int next_sig =
                i + 1 < count ? significant[i + 1] : 0;
            AdaptiveProb& prob = ctx[self_sig][prev_sig][next_sig];
            const int mag_bucket =
                std::min(7, std::max(0, prev_bw - plane - 1));
            AdaptiveProb& second = ctx2[mag_bucket];
            const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
            const int bit = dec.decode_bit_unchecked(static_cast<uint32_t>(
                model.probability(bucket, self_sig, cidx, mag_bucket,
                                  wm.bucket(plane), prob, second,
                                  cross ? cross->bucket(cross_offset + i,
                                                        plane)
                                        : 16)));
            model.update(bit);
            if (bit) {
                z[i] |= plane_bit;
                if (!significant[i]) bw[i] = plane + 1;
                significant[i] = 1;
            }
            prev_sig = significant[i];
            prev_bw = bw[i];
            wm.advance(bw, static_cast<int>(i));
        }
    }
    std::vector<int64_t> out(count);
    for (size_t i = 0; i < count; ++i)
        out[i] = (z[i] % 2 == 0) ? static_cast<int64_t>(z[i] / 2)
                                 : -static_cast<int64_t>((z[i] + 1) / 2);
    return out;
}

// ---- Method 3 mode 3: probability bundle + mlp48 union ----
// Submode 0 (bundle): soft contexts, confidence-weighted mixing,
// key-7 cross contexts, warm starts and a significance-density
// delta table, fitted on the corpus-387 train+validation splits
// (docs/ADAPTATION.md; corpus-387 held-out -0.1805% alone,
// union with mlp48 -0.3203% exact, wave-6 round 2026-12-20).
// Submode 1 (mlp48): shipped enhanced(+cross) probability plus
// an integer mlp48x2 logit delta over 64 integer decoder-causal
// features (docs/NEURAL.md). The encoder exact-trials both
// submodes per leaf (bundle at effort >= 5, mlp48 at archival
// effort >= 8; see write_residuals) against every other method
// and keeps the smallest complete payload, so no leaf regresses.
// All arithmetic is integer and deterministic; tables are the
// format constants in mode3_tables.hpp.
struct EntropyMeta {
    int stream = 0;
    int stream_bits = 16;  // Pre-wasted-bits stream width.
    int wasted = 0;
    int decorr = 0;
    int depth = 0;  // Segment-tree depth (decoder recursion).
    int pred_kind = 0;
    int order = 0;
    bool nlms = false;
    int nlms_order = 0;
    bool stage2 = false;
    bool signsign = false;
};

int64_t mode3_round_div(int64_t num, int64_t den) {
    return num >= 0 ? (num + den / 2) / den
                    : -((-num + den / 2) / den);
}
int mode3_clamp_feat(int64_t q) {
    return static_cast<int>(
        std::max<int64_t>(-127, std::min<int64_t>(127, q)));
}
// round(256 * log2(v + 1)), integer mantissa interpolation with
// LUT[i] = round(256 * log2(1 + i/16)).
int mode3_log2_q8_plus1(uint64_t v) {
    if (v == 0) return 0;
    const uint64_t x = v + 1;
    const int k = std::bit_width(x) - 1;
    const uint64_t mant = x - (1ull << k);
    const int t = k >= 8 ? static_cast<int>(mant >> (k - 8))
                         : static_cast<int>(mant << (8 - k));
    static constexpr int kLut[17] = {0, 22, 44, 63, 82, 100, 118, 134,
                                     150, 165, 179, 193, 207, 220,
                                     232, 244, 256};
    const int idx = t >> 4, frac = t & 15;
    return k * 256 + kLut[idx] +
           ((kLut[idx + 1] - kLut[idx]) * frac + 8) / 16;
}
int mode3_odds512(int p, int delta_q9) {
    if (delta_q9 == 0 || p == 0) return p;
    delta_q9 = std::max(-2048, std::min(2048, delta_q9));
    const uint64_t factor = detail::kMode3OddsQ16[delta_q9 + 2048];
    const uint64_t num = static_cast<uint64_t>(p) * factor;
    const uint64_t out =
        (num * 32768) /
        (num + static_cast<uint64_t>(32768 - p) * 65536);
    return static_cast<int>(
        std::max<uint64_t>(1, std::min<uint64_t>(32767, out)));
}
int mode3_mantissa_frac_q8(uint64_t v) {
    if (v == 0) return 0;
    const int k = std::bit_width(v);
    if (k <= 1) return 0;
    const uint64_t base = 1ull << (k - 1);
    return static_cast<int>(((v - base) << 8) >> (k - 1));
}

// Fractional-rate adaptive probability (Q20 state), bundle model.
struct Mode3AP {
    uint32_t p1 = 16384;
    uint32_t state = 16384u << 5;
    uint32_t visits = 0;
    void set_p(uint32_t p) { p1 = p; state = p << 5; }
    void update_frac(int bit, int num, int weight) {
        ++visits;
        const int64_t target = bit ? (32768LL << 5) : 0;
        const int64_t diff = target - static_cast<int64_t>(state);
        int64_t step = diff * num * weight;  // / 65536, truncating
        step = step >= 0 ? step >> 16 : -((-step) >> 16);
        state = static_cast<uint32_t>(static_cast<int64_t>(state) + step);
        p1 = std::max(1u, std::min(32767u, state >> 5));
    }
};
int mode3_rate_num(int num, int asym_q8, uint32_t visits) {
    int64_t n = static_cast<int64_t>(num) * asym_q8 / 256;
    if (visits < 128) n = n * 2;  // early_visits/early_mult
    return static_cast<int>(std::max<int64_t>(1, std::min<int64_t>(96, n)));
}
// Generalized count state (Q8 pseudo-counts, alpha = 0.1).
struct Mode3CountState {
    int32_t q0 = 0, q1 = 0;
    int prob() const {
        const int64_t num = static_cast<int64_t>(q1) * 1000 + 100 * 256;
        const int64_t den =
            static_cast<int64_t>(q0 + q1) * 1000 + 100 * 512;
        return static_cast<int>(std::max<int64_t>(
            1, std::min<int64_t>(32767, num * 32768 / den)));
    }
    void update(int bit, int weight) {
        if (bit) q1 += weight; else q0 += weight;
        if (q0 + q1 > 256 * 256) {
            q0 = q0 * 128 >> 8;
            q1 = q1 * 128 >> 8;
        }
    }
    int c0() const { return std::min(60000, q0 >> 8); }
    int c1() const { return std::min(60000, q1 >> 8); }
    int total_q() const { return q0 + q1; }
};

struct Mode3BundleModel {
    Mode3AP ctx[24][8];
    Mode3AP isse[24][16][8];
    Mode3AP cross[24][65];
    Mode3CountState cs_ctx[24][8], cs_ctx2[24][8];
    uint16_t hist_ctx[24][8] = {};
    uint8_t last_ctx[24][8] = {};
    int32_t iw0[512], iw1[512];
    bool cross_enabled = false;
    // Pending update state.
    Mode3AP* pend_ctx = nullptr;
    Mode3AP* pend_isse = nullptr;
    Mode3AP* pend_isse2 = nullptr;
    int pend_isse_frac = 0;
    Mode3AP* pend_cross = nullptr;
    Mode3AP* pend_cross2 = nullptr;
    int pend_cross_frac = 0;
    int pend_bucket = 0, pend_cidx = 0, pend_pmb = 0, pend_sid = 0;
    int pend_p_logit = 0;
    int32_t pend_ix = 0;
    int pend_pmb_frac = 0;
    Mode3BundleModel() {
        for (int b = 0; b < 24; ++b) {
            for (int j = 0; j < 8; ++j) {
                ctx[b][j].set_p(detail::kMode3WarmCtx[b][j]);
                cs_ctx[b][j].q1 = detail::kMode3CsCtxQ1[b][j];
                cs_ctx[b][j].q0 = 1024 - cs_ctx[b][j].q1;
                cs_ctx2[b][j].q1 = detail::kMode3CsCtx2Q1[b][j];
                cs_ctx2[b][j].q0 = 1024 - cs_ctx2[b][j].q1;
            }
            for (int pb = 0; pb < 16; ++pb)
                for (int h = 0; h < 8; ++h)
                    isse[b][pb][h].set_p(detail::kMode3WarmIsse[b][pb][h]);
            for (int j = 0; j < 65; ++j)
                cross[b][j].set_p(detail::kMode3WarmCross7[b][j]);
        }
        for (int i = 0; i < 512; ++i) {
            iw0[i] = detail::kMode3Iw0[i];
            iw1[i] = detail::kMode3Iw1[i];
        }
    }
    // cross_known/cz describe stream 0's coded residual at this
    // sample (only read when cross_enabled). lm/lm_frac are the
    // local-max bucket and mantissa fraction; dens_feat is the
    // significance-density feature bucket (0..8).
    int probability(int bucket, int self_sig, int cidx, int pmb,
                    int pmb_frac, int lm, int lm_frac, int dens_feat,
                    bool cross_known, uint64_t cz, int plane) {
        pend_bucket = bucket;
        pend_cidx = cidx;
        pend_pmb = pmb;
        pend_pmb_frac = pmb_frac;
        pend_ctx = &ctx[bucket][cidx];
        const int pb =
            std::min(15, static_cast<int>(pend_ctx->p1 >> 11));
        pend_isse = &isse[bucket][pb][hist_ctx[bucket][cidx] & 7];
        pend_isse2 = nullptr;
        pend_isse_frac = 0;
        int p_isse = static_cast<int>(pend_isse->p1);
        if (pb < 15) {
            pend_isse_frac =
                static_cast<int>((pend_ctx->p1 & 2047) >> 3);
            pend_isse2 =
                &isse[bucket][pb + 1][hist_ctx[bucket][cidx] & 7];
            p_isse = ((256 - pend_isse_frac) * p_isse +
                      pend_isse_frac *
                          static_cast<int>(pend_isse2->p1)) >>
                     8;
        }
        const int p_primary = cs_ctx[bucket][cidx].prob();
        int p_second;
        if (pmb < 7) {
            const int pa = cs_ctx2[bucket][pmb].prob();
            const int pbv = cs_ctx2[bucket][pmb + 1].prob();
            p_second =
                ((256 - pmb_frac) * pa + pmb_frac * pbv) >> 8;
        } else {
            p_second = cs_ctx2[bucket][pmb].prob();
        }
        int64_t wsum = 0, psum = 0;
        auto add_comp = [&](int p, int w, uint32_t visits, int conf_k) {
            if (conf_k > 0)
                w = static_cast<int>(static_cast<int64_t>(w) * visits /
                                     (visits + conf_k));
            psum += static_cast<int64_t>(w) * p;
            wsum += w;
        };
        add_comp(p_primary, 384,
                 static_cast<uint32_t>(cs_ctx[bucket][cidx].total_q() >> 8),
                 512);
        add_comp(p_second, 256,
                 static_cast<uint32_t>(cs_ctx2[bucket][pmb].total_q() >> 8),
                 512);
        add_comp(p_isse, 128, pend_isse->visits, 0);
        pend_cross = nullptr;
        pend_cross2 = nullptr;
        pend_cross_frac = 0;
        if (cross_enabled) {
            const uint64_t cross_higher = cz >> (plane + 1);
            const int mag_raw = std::bit_width(cross_higher);
            const int cross_mag = std::min(7, mag_raw);
            const int cross_bit = static_cast<int>((cz >> plane) & 1u);
            const int idx = cross_known
                                ? (std::min(15, mag_raw) * 2 + cross_bit) * 2 +
                                      self_sig
                                : 64;
            pend_cross = &cross[bucket][idx];
            int p_cross = static_cast<int>(pend_cross->p1);
            if (cross_known && mag_raw < 15) {
                pend_cross_frac = mode3_mantissa_frac_q8(cross_higher);
                pend_cross2 = &cross[bucket][idx + 4];
                p_cross = ((256 - pend_cross_frac) * p_cross +
                           pend_cross_frac *
                               static_cast<int>(pend_cross2->p1)) >>
                          8;
            }
            int wc = 512;
            if (cross_known && cross_mag >= 4) wc = 24576;
            if (cross_known && cross_mag == 0) wc = 512;
            add_comp(p_cross, wc, pend_cross->visits, 128);
        }
        int p_mix = wsum ? static_cast<int>(psum / wsum) : 16384;
        p_mix = std::max(1, std::min(32767, p_mix));
        pend_sid = (std::min(cs_ctx[bucket][cidx].c0(), 15) * 16 +
                    std::min(cs_ctx[bucket][cidx].c1(), 15)) *
                       2 +
                   last_ctx[bucket][cidx];
        pend_ix = detail::kLogitQ12[p_mix];
        int64_t a_q12 =
            (static_cast<int64_t>(iw0[pend_sid]) * pend_ix >> 16) +
            (iw1[pend_sid] >> 4);
        a_q12 = std::max<int64_t>(-32768, std::min<int64_t>(32768, a_q12));
        p_mix = detail::kSigmoidQ15[(a_q12 >> 4) + 2048];
        pend_p_logit = p_mix;
        const int pb32 = p_mix >> 10;
        const int dc =
            detail::kCorrectionDeltaQ[pb32][bucket][self_sig] * 8;
        int p_final = mode3_odds512(p_mix, dc);
        const int dl_q = cross_enabled
                             ? detail::kCrossLocalMaxDeltaQ[pb32][bucket]
                                                           [self_sig][lm]
                             : detail::kLocalMaxDeltaQ[pb32][bucket]
                                                      [self_sig][lm];
        int dl = dl_q * 8;
        if (lm < 7) {
            const int dl2_q =
                cross_enabled
                    ? detail::kCrossLocalMaxDeltaQ[pb32][bucket][self_sig]
                                                  [lm + 1]
                    : detail::kLocalMaxDeltaQ[pb32][bucket][self_sig]
                                             [lm + 1];
            dl = ((256 - lm_frac) * dl + lm_frac * dl2_q * 8) >> 8;
        }
        p_final = mode3_odds512(p_final, dl);
        const int sc = cross_enabled ? 1 : 0;
        const int step = detail::kMode3FeatDeltaStep[sc][p_final >> 10]
                                                    [bucket][self_sig]
                                                    [dens_feat];
        const int d512 = static_cast<int>(
            mode3_round_div(static_cast<int64_t>(step) * 16 * 512, 1000));
        p_final = mode3_odds512(p_final, d512);
        return std::max(1, std::min(32767, p_final));
    }
    void update(int bit) {
        pend_ctx->update_frac(
            bit, mode3_rate_num(4, 256, pend_ctx->visits), 256);
        const int isse_num =
            mode3_rate_num(4, 256, pend_isse->visits);
        if (pend_isse2) {
            // Both soft contexts share the primary context's rate
            // numerator (probe semantics, docs/FORMAT.md).
            pend_isse->update_frac(bit, isse_num, 256 - pend_isse_frac);
            pend_isse2->update_frac(bit, isse_num, pend_isse_frac);
        } else {
            pend_isse->update_frac(bit, isse_num, 256);
        }
        if (pend_cross) {
            const int asym = bit ? 256 : 192;
            const int n =
                mode3_rate_num(6, asym, pend_cross->visits);
            if (pend_cross2) {
                pend_cross->update_frac(bit, n, 256 - pend_cross_frac);
                pend_cross2->update_frac(bit, n, pend_cross_frac);
            } else {
                pend_cross->update_frac(bit, n, 256);
            }
        }
        const int64_t err = (pend_p_logit >> 3) - (bit ? 4096 : 0);
        iw1[pend_sid] -= static_cast<int32_t>(err / 10);
        iw0[pend_sid] -=
            static_cast<int32_t>(err * pend_ix / 40960);
        iw0[pend_sid] = std::max(0, std::min(262144, iw0[pend_sid]));
        iw1[pend_sid] =
            std::max(-262144, std::min(262144, iw1[pend_sid]));
        cs_ctx[pend_bucket][pend_cidx].update(bit, 256);
        if (pend_pmb < 7) {
            cs_ctx2[pend_bucket][pend_pmb].update(bit,
                                                  256 - pend_pmb_frac);
            cs_ctx2[pend_bucket][pend_pmb + 1].update(bit,
                                                      pend_pmb_frac);
        } else {
            cs_ctx2[pend_bucket][pend_pmb].update(bit, 256);
        }
        last_ctx[pend_bucket][pend_cidx] = static_cast<uint8_t>(bit);
        hist_ctx[pend_bucket][pend_cidx] = static_cast<uint16_t>(
            ((hist_ctx[pend_bucket][pend_cidx] << 1) | bit) & 0xFFFF);
    }
};

// Integer mlp48x2 inference: int8 weights, int32 accumulators,
// int64 requant, GELU LUT with interpolation, delta in
// 1/512-logit units clamped to +-2048 (tools/ai_mlp_int_export.py
// is the normative specification; overflow bounds there).
int mode3_mlp_delta_q9(const int8_t feat[64]) {
    auto gelu = [](int32_t a_q12) {
        const int32_t a = std::max(-32768, std::min(32768, a_q12));
        const int idx = (a + 32768) >> 4;
        if (idx >= 4096) return static_cast<int32_t>(detail::kMode3GeluQ10[4096]);
        const int frac = (a + 32768) & 15;
        const int32_t lo = detail::kMode3GeluQ10[idx];
        const int32_t hi = detail::kMode3GeluQ10[idx + 1];
        return lo + (((hi - lo) * frac) >> 4);
    };
    int32_t h0[48], h1[48];
    for (int o = 0; o < 48; ++o) {
        int32_t acc = 0;
        for (int i = 0; i < 64; ++i)
            acc += static_cast<int32_t>(detail::kMode3MlpW0[o][i]) *
                   feat[i];
        const int64_t a_q =
            ((static_cast<int64_t>(acc) * detail::kMode3MlpMult0[o] +
              256) >>
             9) +
            detail::kMode3MlpBias0[o];
        h0[o] = gelu(static_cast<int32_t>(a_q));
    }
    for (int o = 0; o < 48; ++o) {
        int32_t acc = 0;
        for (int i = 0; i < 48; ++i)
            acc += static_cast<int32_t>(detail::kMode3MlpW1[o][i]) * h0[i];
        const int64_t a_q =
            ((static_cast<int64_t>(acc) * detail::kMode3MlpMult1[o] +
              2048) >>
             12) +
            detail::kMode3MlpBias1[o];
        h1[o] = gelu(static_cast<int32_t>(a_q));
    }
    int32_t acc = 0;
    for (int i = 0; i < 48; ++i)
        acc += static_cast<int32_t>(detail::kMode3MlpW2[i]) * h1[i];
    const int64_t d =
        ((static_cast<int64_t>(acc) * detail::kMode3MlpMult2[0] +
          131072) >>
         18) +
        detail::kMode3MlpBias2[0];
    return static_cast<int>(std::max<int64_t>(-2048, std::min<int64_t>(2048, d)));
}


// Sliding-window maximum over neighbours |j-i| <= w, j != i.
template <typename T>
void mode3_window_max_excl(const std::vector<T>& v, int w,
                           std::vector<T>& out) {
    const size_t n = v.size();
    out.assign(n, T{});
    if (n == 0) return;
    std::vector<T> left(n), right(n);
    std::vector<size_t> dq;
    dq.reserve(n);
    size_t head = 0;
    for (size_t i = 0; i < n; ++i) {
        // Window [i-w, i-1].
        while (dq.size() > head && dq[head] + static_cast<size_t>(w) < i)
            ++head;
        left[i] = dq.size() > head ? v[dq[head]] : T{};
        while (dq.size() > head && v[dq.back()] <= v[i]) dq.pop_back();
        dq.push_back(i);
    }
    dq.clear();
    head = 0;
    for (size_t ii = n; ii-- > 0;) {
        while (dq.size() > head &&
               dq[head] > ii + static_cast<size_t>(w))
            ++head;
        right[ii] = dq.size() > head ? v[dq[head]] : T{};
        while (dq.size() > head && v[dq.back()] <= v[ii]) dq.pop_back();
        dq.push_back(ii);
    }
    for (size_t i = 0; i < n; ++i) out[i] = std::max(left[i], right[i]);
}

// Mode 3 processes one leaf within a frame. Do not rely on an outer
// caller's inferred allocation/offset range in the bitplane kernel.
constexpr bool mode3_geometry_valid(size_t n, size_t cross_offset,
                                    bool cross_enabled) noexcept {
    return n <= kMaxFrameSamples &&
           (!cross_enabled ||
            (cross_offset <= kMaxFrameSamples &&
             n <= kMaxFrameSamples - cross_offset));
}
constexpr int64_t kMode3MaxLogQ8 = 64 * 256;
constexpr int64_t kMode3CrossWindow = 17;
static_assert(kMode3CrossWindow * kMode3MaxLogQ8 <=
              std::numeric_limits<int>::max());
static_assert((int64_t{kMaxFrameSamples} + 16) * kMode3MaxLogQ8 <=
              std::numeric_limits<int64_t>::max());
static_assert(mode3_geometry_valid(0, 0, false));
static_assert(mode3_geometry_valid(kMaxFrameSamples, 0, true));
static_assert(mode3_geometry_valid(1, kMaxFrameSamples - 1, true));
static_assert(mode3_geometry_valid(0, kMaxFrameSamples, true));
static_assert(!mode3_geometry_valid(kMaxFrameSamples + 1, 0, false));
static_assert(!mode3_geometry_valid(1, kMaxFrameSamples, true));
static_assert(!mode3_geometry_valid(0, kMaxFrameSamples + 1, true));
static_assert(!mode3_geometry_valid(std::numeric_limits<size_t>::max(),
                                    std::numeric_limits<size_t>::max(), true));

// Prefixes can exceed INT_MAX on long frames, although the difference
// over seventeen samples is bounded (log2 of an int64_t magnitude).
constexpr int mode3_cross_window_delta(int64_t lower, int64_t upper) {
    if (lower < 0 || upper < lower ||
        upper - lower > kMode3CrossWindow * kMode3MaxLogQ8)
        throw std::runtime_error("flsound: invalid mode3 cross-log window");
    return static_cast<int>(upper - lower);
}
static_assert(mode3_cross_window_delta(0, 0) == 0);
static_assert(mode3_cross_window_delta(2147483648LL, 2147762176LL) == 278528);

// Shared encode/decode loop for mode 3. kSubmode 0 = bundle,
// 1 = mlp48. Encode: z holds zigzag residuals, returns payload
// bytes (empty if abandoned past byte_limit). Decode: z is
// filled from payload; count is the residual count.
template <bool kEncode, int kSubmode>
std::vector<uint8_t> mode3_bitplane_loop(
    std::vector<uint64_t>& z, int max_plane,
    const CrossResiduals* cross, size_t cross_offset,
    const EntropyMeta& meta,
    const std::vector<uint8_t>* payload, size_t byte_limit) {
    const size_t n = z.size();
    const bool cross_enabled = cross != nullptr;
    if (!mode3_geometry_valid(n, cross_offset, cross_enabled))
        throw std::runtime_error("flsound: invalid mode3 leaf geometry");
    // Cross leaf arrays (stream 0 zigzag/raw/known at this leaf).
    std::vector<uint64_t> cz_leaf;
    std::vector<int64_t> cr_leaf;
    std::vector<char> ck_leaf;
    std::vector<int> cross_log_sum;  // mlp feature 43 window sums
    if (cross_enabled) {
        cz_leaf.assign(n, 0);
        cr_leaf.assign(n, 0);
        ck_leaf.assign(n, 0);
        for (size_t i = 0; i < n; ++i) {
            const size_t idx = cross_offset + i;
            if (cross->known_at(idx)) {
                ck_leaf[i] = 1;
                cz_leaf[i] = cross->z_at(idx);
                cr_leaf[i] = cross->r_at(idx);
            }
        }
        if constexpr (kSubmode == 1) {
            // Energy window reaches 8 samples past the leaf on
            // both sides, into the frame's cross residuals.
            const int64_t base = static_cast<int64_t>(cross_offset) - 8;
            const size_t ext_n = n + 16;
            std::vector<int64_t> pref(ext_n + 1, 0);
            for (size_t k = 0; k < ext_n; ++k) {
                const int64_t idx = base + static_cast<int64_t>(k);
                int v = 0;
                if (idx >= 0 &&
                    cross->known_at(static_cast<size_t>(idx))) {
                    const int64_t r = cross->r_at(static_cast<size_t>(idx));
                    v = mode3_log2_q8_plus1(
                        r >= 0 ? static_cast<uint64_t>(r)
                               : static_cast<uint64_t>(-(r + 1)) + 1);
                }
                pref[k + 1] = pref[k] + v;
            }
            cross_log_sum.assign(n, 0);
            for (size_t i = 0; i < n; ++i)
                cross_log_sum[i] = mode3_cross_window_delta(pref[i], pref[i + 17]);
        }
    }
    Mode3BundleModel bundle;
    bundle.cross_enabled = cross_enabled;
    BitplaneModel enh;
    enh.enhanced = true;
    enh.cross_enabled = cross_enabled;
    BinaryRangeEncoder enc;
    if constexpr (kEncode) enc.reserve(n / 2 + 64);
    std::optional<BinaryRangeDecoder> dec;
    if constexpr (!kEncode) dec.emplace(payload->data(), payload->size());
    std::vector<uint8_t> significant(n, 0);
    std::vector<int> sig_pref(n + 1, 0);
    std::vector<uint8_t> hb(n, 0);
    std::vector<uint64_t> higher_val(n, 0);
    std::vector<uint8_t> lm8, lm2, lm32;
    std::vector<uint64_t> lm8_val;
    std::vector<int> hlog(n, 0);
    std::vector<int64_t> hlog_pref(n + 1, 0);
    // Coding-order history (mlp features).
    int prev_bits[16] = {};
    int bit_ema_q10 = 512;
    int run_bit = -1, run_len = 0;
    for (int plane = max_plane; plane >= 0; --plane) {
        if constexpr (kEncode) {
            if (enc.bytes_emitted() > byte_limit) return {};
        }
        const int bucket = std::min(plane, 23);
        sig_pref[0] = 0;
        for (size_t i = 0; i < n; ++i)
            sig_pref[i + 1] = sig_pref[i] + significant[i];
        const int sig_total = sig_pref[n];
        for (size_t i = 0; i < n; ++i) {
            const uint64_t hv = z[i] >> (plane + 1);
            higher_val[i] = hv;
            hb[i] = static_cast<uint8_t>(
                std::min(7, std::bit_width(hv)));
            if constexpr (kSubmode == 1) hlog[i] = mode3_log2_q8_plus1(hv);
        }
        mode3_window_max_excl(hb, 8, lm8);
        mode3_window_max_excl(higher_val, 8, lm8_val);
        if constexpr (kSubmode == 1) {
            mode3_window_max_excl(hb, 2, lm2);
            mode3_window_max_excl(hb, 32, lm32);
            hlog_pref[0] = 0;
            for (size_t i = 0; i < n; ++i)
                hlog_pref[i + 1] = hlog_pref[i] + hlog[i];
        }
        int prev_sig = 0;
        uint64_t prev_z = 0;
        long plane_ones = 0;
        long since_sig = 0;
        for (size_t i = 0; i < n; ++i) {
            if constexpr (kEncode && kSubmode == 1) {
                if ((i & 1023) == 0 && enc.bytes_emitted() > byte_limit)
                    return {};
            }
            const int self_sig = significant[i];
            const int next_sig =
                (i + 1 < n) ? significant[i + 1] : 0;
            const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
            const uint64_t prev_higher = prev_z >> (plane + 1);
            const int pmb =
                std::min(7, std::bit_width(prev_higher));
            const int pmb_frac = mode3_mantissa_frac_q8(prev_higher);
            const bool cross_known =
                cross_enabled && ck_leaf[i] != 0;
            const uint64_t cz = cross_enabled ? cz_leaf[i] : 0;
            int p_final;
            if constexpr (kSubmode == 0) {
                const size_t lo = i > 8 ? i - 8 : 0;
                const size_t hi = std::min(n, i + 9);
                const int dens = sig_pref[hi] - sig_pref[lo] - self_sig;
                const int dens_feat = std::min(8, dens / 2);
                p_final = bundle.probability(
                    bucket, self_sig, cidx, pmb, pmb_frac, lm8[i],
                    mode3_mantissa_frac_q8(lm8_val[i]), dens_feat,
                    cross_known, cz, plane);
            } else {
                const int cross_mag =
                    cross_known
                        ? std::min(7, std::bit_width(cz >> (plane + 1)))
                        : 0;
                const int cross_bit =
                    cross_known
                        ? static_cast<int>((cz >> plane) & 1u)
                        : 0;
                const int cross_bucket =
                    cross_known ? cross_mag * 2 + cross_bit : 16;
                const int p_enh = enh.probability(
                    bucket, self_sig, cidx, pmb, lm8[i],
                    enh.ctx[bucket][self_sig][prev_sig][next_sig],
                    enh.ctx2[bucket][pmb], cross_bucket);
                int8_t feat[64];
                auto F = [&](int idx, int64_t q) {
                    feat[idx] =
                        static_cast<int8_t>(mode3_clamp_feat(q));
                };
                auto logit_feat = [](int p) {
                    p = std::max(1, std::min(32767, p));
                    return mode3_clamp_feat(
                        mode3_round_div(detail::kLogitQ12[p], 256));
                };
                auto clog_feat = [](int64_t v) {
                    const uint64_t mag =
                        v >= 0 ? static_cast<uint64_t>(v)
                               : static_cast<uint64_t>(-(v + 1)) + 1;
                    const int64_t q =
                        mode3_round_div(mode3_log2_q8_plus1(mag), 128);
                    return mode3_clamp_feat(v < 0 ? -q : q);
                };
                auto higher = [&](size_t j) -> uint64_t {
                    return j < n ? higher_val[j] : 0;
                };
                auto mag7 = [](uint64_t h) -> int64_t {
                    return mode3_round_div(
                        32LL * std::min(7, std::bit_width(h)), 7);
                };
                auto dens = [&](int W) -> int64_t {
                    const size_t lo = i > static_cast<size_t>(W)
                                          ? i - static_cast<size_t>(W) : 0;
                    const size_t hi = std::min(n, i + W + 1);
                    return hi > lo
                        ? mode3_round_div(
                              32LL * (sig_pref[hi] - sig_pref[lo]),
                              static_cast<int64_t>(hi - lo))
                        : 0;
                };
                auto cross_at = [&](long off) -> int64_t {
                    if (!cross_enabled) return 0;
                    const long idx = static_cast<long>(cross_offset + i) + off;
                    if (idx < 0 ||
                        !cross->known_at(static_cast<size_t>(idx)))
                        return 0;
                    return cross->r_at(static_cast<size_t>(idx));
                };
                F(0, logit_feat(p_enh));
                F(1, plane * 2);
                F(2, (max_plane - plane) * 2);
                F(3, max_plane * 2);
                F(4, self_sig * 32);
                F(5, prev_sig * 32);
                F(6, next_sig * 32);
                F(7, (i >= 2 ? significant[i - 2] : 0) * 32);
                F(8, (i + 2 < n ? significant[i + 2] : 0) * 32);
                F(9, mag7(higher_val[i]));
                F(10, i ? mag7(higher_val[i - 1]) : 0);
                F(11, mag7(higher(i + 1)));
                F(12, mode3_round_div(32LL * lm8[i], 7));
                F(13, mode3_round_div(32LL * lm2[i], 7));
                F(14, mode3_round_div(32LL * lm32[i], 7));
                F(15, dens(8));
                F(16, dens(32));
                F(17, prev_bits[0] * 32);
                F(18, prev_bits[1] * 32);
                F(19, prev_bits[3] * 32);
                F(20, prev_bits[7] * 32);
                F(21, (bit_ema_q10 + 16) >> 5);
                F(22, (run_bit == 1 ? 1 : -1) *
                          ((std::min(run_len, 64) + 1) >> 1));
                F(23, n ? mode3_round_div(32LL * static_cast<int64_t>(i),
                                          static_cast<int64_t>(n))
                        : 0);
                F(24, std::min(meta.stream, 1) * 32);
                F(25, mode3_round_div(4LL * meta.stream_bits, 3));
                F(26, meta.wasted * 4);
                F(27, meta.decorr * 8);
                F(28, mode3_round_div(32LL * meta.pred_kind, 5));
                F(29, meta.order);
                F(30, meta.nlms ? 32 : 0);
                F(31, mode3_round_div(meta.nlms_order, 8));
                F(32, meta.stage2 ? 32 : 0);
                F(33, meta.signsign ? 32 : 0);
                F(34, mode3_round_div(
                          mode3_log2_q8_plus1(n ? n - 1 : 0), 128));
                F(35, mode3_round_div(16LL * std::max(meta.depth, 0), 3));
                F(36, cross_known ? 32 : 0);
                F(37, cross_known ? mag7(cz >> (plane + 1)) : 0);
                F(38, cross_known
                          ? static_cast<int>((cz >> plane) & 1u) * 32
                          : 0);
                F(39, cross_known && (cz >> (plane + 1)) ? 32 : 0);
                F(40, cross_known ? clog_feat(cr_leaf[i]) : 0);
                F(41, clog_feat(cross_at(-1)));
                F(42, clog_feat(cross_at(1)));
                F(43, cross_enabled
                          ? mode3_round_div(cross_log_sum[i], 17 * 128)
                          : 0);
                const int p_ctx = enh.cs_ctx[bucket][cidx].prob();
                const int p_ctx2 = enh.cs_ctx2[bucket][pmb].prob();
                const int p_isse = enh.pend_isse_prob;
                const int p_cross =
                    cross_enabled ? enh.pend_cross_prob : 16384;
                F(44, logit_feat(p_ctx));
                F(45, logit_feat(p_ctx2));
                F(46, logit_feat(p_isse));
                F(47, cross_enabled ? logit_feat(p_cross) : 0);
                {
                    const int comps[4] = {p_ctx, p_ctx2, p_isse,
                                          cross_enabled ? p_cross : p_ctx};
                    F(48, mode3_round_div(
                              *std::max_element(comps, comps + 4) -
                                  *std::min_element(comps, comps + 4),
                              1024));
                }
                F(49, mode3_round_div(
                          enh.cs_ctx[bucket][cidx].c0 +
                              enh.cs_ctx[bucket][cidx].c1, 8));
                F(50, enh.cs_ctx[bucket][cidx].c0 +
                              enh.cs_ctx[bucket][cidx].c1
                          ? mode3_round_div(
                                32LL * enh.cs_ctx[bucket][cidx].c1,
                                enh.cs_ctx[bucket][cidx].c0 +
                                    enh.cs_ctx[bucket][cidx].c1)
                          : 16);
                F(51, mode3_round_div(
                          enh.cs_ctx2[bucket][pmb].c0 +
                              enh.cs_ctx2[bucket][pmb].c1, 8));
                F(52, mode3_round_div(
                          32LL * (enh.hist_ctx[bucket][cidx] & 7), 7));
                F(53, mode3_round_div(enh.iw0[enh.pend_sid] - 65536,
                                      2048));
                F(54, mode3_round_div(enh.iw1[enh.pend_sid], 2048));
                F(55, mode3_round_div(hlog[i], 64));
                F(56, i ? mode3_round_div(hlog[i - 1], 64) : 0);
                F(57, mode3_round_div(
                          mode3_log2_q8_plus1(higher(i + 1)), 64));
                {
                    const size_t lo = i > 4 ? i - 4 : 0;
                    const size_t hi = std::min(n, i + 5);
                    const int64_t hm =
                        hlog_pref[hi] - hlog_pref[lo] - hlog[i];
                    const int hc = static_cast<int>(hi - lo) - 1;
                    F(58, hc ? mode3_round_div(hm, static_cast<int64_t>(hc) * 64)
                             : 0);
                }
                F(59, i ? mode3_round_div(32LL * plane_ones,
                                          static_cast<int64_t>(i))
                        : 0);
                F(60, n ? mode3_round_div(32LL * sig_total,
                                          static_cast<int64_t>(n))
                        : 0);
                F(61, mode3_round_div(std::min<long>(since_sig, 256), 8));
                F(62, cross_known && plane + 1 < 63
                          ? static_cast<int>((cz >> (plane + 1)) & 1u) * 32
                          : 0);
                F(63, cross_known && plane >= 1
                          ? static_cast<int>((cz >> (plane - 1)) & 1u) * 32
                          : 0);
                p_final = mode3_odds512(p_enh, mode3_mlp_delta_q9(feat));
            }
            int bit;
            if constexpr (kEncode) {
                bit = static_cast<int>((z[i] >> plane) & 1u);
                enc.encode_bit(bit, static_cast<uint32_t>(p_final));
            } else {
                bit = dec->decode_bit_unchecked(
                    static_cast<uint32_t>(p_final));
                if (bit) z[i] |= (1ull << plane);
            }
            if constexpr (kSubmode == 0) {
                bundle.update(bit);
            } else {
                enh.update(bit);
                for (int k = 15; k >= 1; --k)
                    prev_bits[k] = prev_bits[k - 1];
                prev_bits[0] = bit;
                bit_ema_q10 += ((bit * 1024 - bit_ema_q10) >> 5);
                if (bit == run_bit) ++run_len;
                else { run_bit = bit; run_len = 1; }
            }
            plane_ones += bit;
            if (self_sig) since_sig = 0;
            else ++since_sig;
            if (bit) significant[i] = 1;
            prev_sig = significant[i];
            prev_z = z[i];
        }
    }
    if constexpr (kEncode) {
        if (enc.bytes_emitted() > byte_limit) return {};
        return enc.finish();
    }
    return {};
}

std::vector<uint8_t> encode_residuals_mode3(
    const std::vector<int64_t>& residuals, int submode,
    const CrossResiduals* cross, size_t cross_offset,
    const EntropyMeta& meta, size_t byte_limit) {
    if (!mode3_geometry_valid(residuals.size(), cross_offset, cross != nullptr))
        throw std::runtime_error("flsound: invalid mode3 leaf geometry");
    std::vector<uint64_t> z(residuals.size());
    uint64_t max_z = 0;
    for (size_t i = 0; i < residuals.size(); ++i) {
        z[i] = residuals[i] >= 0
                       ? static_cast<uint64_t>(residuals[i]) * 2
                       : static_cast<uint64_t>(-residuals[i]) * 2 - 1;
        max_z = std::max(max_z, z[i]);
    }
    const int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    if (submode == 0)
        return mode3_bitplane_loop<true, 0>(z, max_plane, cross,
                                            cross_offset, meta,
                                            nullptr, byte_limit);
    return mode3_bitplane_loop<true, 1>(z, max_plane, cross,
                                        cross_offset, meta, nullptr,
                                        byte_limit);
}

// ---------------------------------------------------------------------------
// Bundled C4/C5 entropy lane (method 3, max-plane 63 escape;
// docs/EXTREME.md "C5/C7/C8/C4/C12 prototype results",
// docs/FORMAT.md "Bundled C4/C5 escape"). Mode 3 itself is the
// probability bundle / mlp48 union above, so C4/C5 uses the
// previously refused max-plane value 63 as its escape, followed
// by the actual u6 max plane; older decoders refuse it.
// C4 masked outlier separation: residuals above a per-leaf threshold
// are removed from the bitplane remainder (their positions are known
// from a gap-Rice list, so their bits are neither coded nor allowed
// to pollute context adaptation) and their signed excess over the
// threshold is coded separately. C5 joint stereo regression: the
// second stream's residual is first reduced by round(alpha * partner
// / 128) with a per-leaf alpha, partner being stream 0's same-sample
// coded residual (already retained for the cross context; unknown
// positions predict 0). Either or both may be present in one leaf.
// Held-out prototype (effort-5 dumps, exact admission): C4 masked
// -0.76% total, C5 per-leaf -0.235% of total; the combination was
// unmeasured there and is exact-trialled here. The encoder trials
// the bundle only on the incumbent leaf (effort >= 5) and emits it
// only when the complete leaf entropy encoding is strictly smaller
// than every other method's actual encoding, so it cannot regress
// a leaf. Decoders predating the escape refuse it, failing closed.
// ---------------------------------------------------------------------------

int64_t cross_residual_value(const CrossResiduals& cross, size_t index,
                             bool& known) {
    known = index < cross.z.size() && cross.known[index];
    if (!known) return 0;
    const uint64_t z = cross.z[index];
    return (z % 2 == 0) ? static_cast<int64_t>(z / 2)
                        : -static_cast<int64_t>((z + 1) / 2);
}

// round(alpha * partner / 128), ties away from zero (probe form).
int64_t c5_prediction(int alpha, int64_t partner) {
    // |alpha| <= 128 and |partner| <= 2^62 (residual cap), so the
    // magnitude form below stays inside uint64/int64 exactly.
    const uint64_t mag_a = static_cast<uint64_t>(alpha >= 0 ? alpha : -alpha);
    const uint64_t mag_p = partner >= 0
                               ? static_cast<uint64_t>(partner)
                               : static_cast<uint64_t>(-(partner + 1)) + 1;
    const uint64_t pred_mag =
        mag_a * (mag_p / 128) + (mag_a * (mag_p % 128) + 64) / 128;
    const int64_t pred = static_cast<int64_t>(pred_mag);
    return (alpha < 0) != (partner < 0) ? -pred : pred;
}

// Masked enhanced bitplane: mask[i] positions are known-zero; their
// bits are not coded and do not update contexts. Neighbour
// significance and the local-max window keep original positions
// (masked samples contribute zero significance / width), exactly as
// the held-out prototype. byte_limit abandons like the plain coder.
std::vector<uint8_t> encode_masked_bitplane(
    const std::vector<int64_t>& residuals, const std::vector<char>& mask,
    int& max_plane_out, size_t byte_limit = SIZE_MAX,
    const CrossResiduals* cross = nullptr, size_t cross_offset = 0) {
    std::vector<uint64_t> z(residuals.size());
    std::vector<int> bw(residuals.size());
    uint64_t max_z = 0;
    for (size_t i = 0; i < residuals.size(); ++i) {
        const int64_t r = mask[i] ? 0 : residuals[i];
        z[i] = r >= 0 ? static_cast<uint64_t>(r) * 2
                      : static_cast<uint64_t>(-r) * 2 - 1;
        bw[i] = std::bit_width(z[i]);
        max_z = std::max(max_z, z[i]);
    }
    const int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    max_plane_out = max_plane;
    BinaryRangeEncoder enc;
    enc.reserve(residuals.size());
    BitplaneModel model;
    model.enhanced = true;
    model.cross_enabled = cross != nullptr;
    std::vector<uint8_t> significant(residuals.size(), 0);
    WindowMax wm;
    for (int plane = max_plane; plane >= 0; --plane) {
        if (enc.bytes_emitted() > byte_limit) return {};
        const int bucket = std::min(plane, 23);
        wm.reset(bw);
        int prev_sig = 0;
        uint64_t prev_z = 0;
        for (size_t i = 0; i < z.size(); ++i) {
            if (!mask[i]) {
                const int bit = static_cast<int>((z[i] >> plane) & 1u);
                const int self_sig = significant[i];
                const int next_sig =
                    i + 1 < z.size() ? significant[i + 1] : 0;
                AdaptiveProb& prob =
                    model.ctx[bucket][self_sig][prev_sig][next_sig];
                const int pmb =
                    BitplaneModel::prev_mag_bucket(prev_z, plane);
                AdaptiveProb& second = model.ctx2[bucket][pmb];
                const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
                enc.encode_bit(bit, model.probability(
                                        bucket, self_sig, cidx, pmb,
                                        wm.bucket(plane), prob, second,
                                        cross ? cross->bucket(
                                                    cross_offset + i, plane)
                                              : 16));
                model.update(bit);
                if (bit) significant[i] = 1;
            }
            prev_sig = significant[i];
            prev_z = z[i];
            wm.advance(bw, static_cast<int>(i));
        }
    }
    return enc.finish();
}

std::vector<int64_t> decode_masked_bitplane(
    const std::vector<uint8_t>& data, size_t count, int max_plane,
    const std::vector<char>& mask, const CrossResiduals* cross = nullptr,
    size_t cross_offset = 0) {
    if (max_plane < 0 || max_plane > 62)
        throw std::runtime_error("flsound: invalid bitplane count");
    BinaryRangeDecoder dec(data.data(), data.size());
    BitplaneModel model;
    model.enhanced = true;
    model.cross_enabled = cross != nullptr;
    std::vector<uint64_t> z(count, 0);
    std::vector<int> bw(count, 0);
    std::vector<uint8_t> significant(count, 0);
    WindowMax wm;
    for (int plane = max_plane; plane >= 0; --plane) {
        const int bucket = std::min(plane, 23);
        wm.reset(bw);
        int prev_sig = 0;
        int prev_bw = 0;
        for (size_t i = 0; i < count; ++i) {
            if (!mask[i]) {
                const int self_sig = significant[i];
                const int next_sig =
                    i + 1 < count ? significant[i + 1] : 0;
                AdaptiveProb& prob =
                    model.ctx[bucket][self_sig][prev_sig][next_sig];
                const int pmb =
                    std::min(7, std::max(0, prev_bw - plane - 1));
                AdaptiveProb& second = model.ctx2[bucket][pmb];
                const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
                const int bit = dec.decode_bit_unchecked(
                    static_cast<uint32_t>(model.probability(
                        bucket, self_sig, cidx, pmb, wm.bucket(plane), prob,
                        second,
                        cross ? cross->bucket(cross_offset + i, plane)
                              : 16)));
                model.update(bit);
                if (bit) {
                    z[i] |= 1ull << plane;
                    if (!significant[i]) bw[i] = plane + 1;
                    significant[i] = 1;
                }
            }
            prev_sig = significant[i];
            prev_bw = bw[i];
            wm.advance(bw, static_cast<int>(i));
        }
    }
    std::vector<int64_t> out(count, 0);
    for (size_t i = 0; i < count; ++i)
        if (!mask[i])
            out[i] = (z[i] % 2 == 0)
                         ? static_cast<int64_t>(z[i] / 2)
                         : -static_cast<int64_t>((z[i] + 1) / 2);
    return out;
}

size_t ue_bits(uint64_t value) {
    return static_cast<size_t>(2 * (std::bit_width(value + 1) - 1) + 1);
}

// Exact unsigned-Rice bits for gaps (k itself charged separately by
// the caller); returns the best k in [0, 24].
size_t unsigned_rice_bits(const std::vector<uint64_t>& values, int& k_out) {
    size_t best = SIZE_MAX;
    k_out = 0;
    for (int k = 0; k <= 24; ++k) {
        size_t bits = 0;
        for (uint64_t v : values)
            bits += static_cast<size_t>(v >> k) + 1 + static_cast<size_t>(k);
        if (bits < best) {
            best = bits;
            k_out = k;
        }
    }
    return best;
}

struct BundledTrial {
    BitWriter writer; // Complete method-3/mode-3 encoding.
    size_t bits = SIZE_MAX;
};

// Builds one mode-3 encoding of `transformed` (already C5-reduced
// when alpha is present) with optional C4 masking at `threshold`
// (< 0 = no C4). Returns empty bits when the bitplane trial abandons
// past byte_limit or the form is inapplicable. All syntax is in the
// writer, so writer.bit_count() is the exact charged size.
BundledTrial build_bundled_trial(const std::vector<int64_t>& transformed,
                                 bool has_c5, int alpha, int64_t threshold,
                                 bool use_cross,
                                 const CrossResiduals* cross,
                                 size_t cross_offset, size_t byte_limit) {
    BundledTrial trial;
    const bool has_c4 = threshold >= 0;
    std::vector<char> mask;
    std::vector<uint64_t> gaps;
    std::vector<int64_t> excess;
    if (has_c4) {
        mask.assign(transformed.size(), 0);
        int64_t last = -1;
        for (size_t i = 0; i < transformed.size(); ++i) {
            const int64_t r = transformed[i];
            const uint64_t mag =
                r >= 0 ? static_cast<uint64_t>(r)
                       : static_cast<uint64_t>(-(r + 1)) + 1;
            if (mag > static_cast<uint64_t>(threshold)) {
                mask[i] = 1;
                gaps.push_back(
                    static_cast<uint64_t>(static_cast<int64_t>(i) - last - 1));
                last = static_cast<int64_t>(i);
                excess.push_back(
                    (r < 0 ? -1 : 1) *
                    static_cast<int64_t>(mag - static_cast<uint64_t>(threshold)));
            }
        }
        if (excess.empty() || excess.size() > transformed.size() / 4)
            return trial;
    }
    // Excess values: exact Rice vs arithmetic trial (probe form).
    int excess_k = 0;
    size_t excess_rice_bits = SIZE_MAX;
    std::vector<uint8_t> excess_arith;
    size_t excess_arith_bits = SIZE_MAX;
    if (has_c4) {
        excess_rice_bits = 1 + 5 + best_rice_bits(excess, excess_k);
        if (excess.size() >= 64) {
            const size_t limit =
                excess_rice_bits > 18 ? (excess_rice_bits - 18) / 8 : 0;
            excess_arith = encode_residuals_arith(excess, limit);
            if (!excess_arith.empty())
                excess_arith_bits =
                    1 + ue_bits(excess_arith.size()) + excess_arith.size() * 8;
        }
    }
    const size_t excess_bits =
        has_c4 ? std::min(excess_rice_bits, excess_arith_bits) : 0;
    int gap_k = 0;
    const size_t gap_bits = has_c4 ? unsigned_rice_bits(gaps, gap_k) : 0;
    // Header bits before the bitplane payload length: method, max
    // plane, mode, three flags, alpha, threshold/count/gap-k, gaps,
    // excess encoding. The payload length ue is charged after.
    size_t header_bits = 2 + 6 + 2 + 3 + (has_c5 ? 8 : 0);
    if (has_c4)
        header_bits += ue_bits(static_cast<uint64_t>(threshold)) +
                       ue_bits(excess.size()) + 5 + gap_bits + excess_bits;
    if (header_bits >= byte_limit * 8) return trial;
    // Abandonment limit for the bitplane payload. The old
    // byte_limit - header_bits/8 - 4 underflowed (size_t) when the
    // header ended within the last 4 bytes below byte_limit*8,
    // silently disabling abandonment. Saturate instead of dropping
    // the -4: in the underflow window the limit VALUE differs from
    // the old wrapped value (SIZE_MAX vs SIZE_MAX-2..SIZE_MAX), but
    // abandonment behaviour is identical in every reachable state
    // (bytes_emitted() for a frame-bounded buffer cannot approach
    // SIZE_MAX-2, so abandonment stays disabled there, as before),
    // and outside the window the expression is unchanged; output
    // bytes are therefore provably unchanged. Dropping
    // the -4 would also be safe (identical-or-smaller via exact
    // admission) but is a codec search change, not pure hardening.
    const size_t payload_limit =
        byte_limit < header_bits / 8 + 4
            ? SIZE_MAX
            : byte_limit - header_bits / 8 - 4;
    int max_plane = 0;
    std::vector<uint8_t> payload;
    if (has_c4)
        payload = encode_masked_bitplane(
            transformed, mask, max_plane, payload_limit,
            use_cross ? cross : nullptr, cross_offset);
    else
        payload = encode_residuals_bitplane(
            transformed, max_plane, true, payload_limit,
            use_cross ? cross : nullptr, cross_offset);
    if (payload.empty()) return trial;
    BitWriter& w = trial.writer;
    w.write_bits(3, 2);
    w.write_bits(63, 6); // Bundled C4/C5 escape.
    w.write_bits(static_cast<uint64_t>(max_plane), 6);
    w.write_bit(has_c5 ? 1 : 0);
    w.write_bit(has_c4 ? 1 : 0);
    w.write_bit(use_cross ? 1 : 0);
    if (has_c5) w.write_bits(static_cast<uint64_t>(alpha + 128), 8);
    if (has_c4) {
        w.write_ue(static_cast<uint64_t>(threshold));
        w.write_ue(excess.size());
        w.write_bits(static_cast<uint64_t>(gap_k), 5);
        for (uint64_t gap : gaps) {
            uint64_t quotient = gap >> gap_k;
            while (quotient > 0) {
                const int chunk =
                    static_cast<int>(std::min<uint64_t>(quotient, 64));
                w.write_bits(0, chunk);
                quotient -= static_cast<uint64_t>(chunk);
            }
            w.write_bit(1);
            if (gap_k > 0)
                w.write_bits(gap & ((1ull << gap_k) - 1), gap_k);
        }
        if (excess_arith_bits < excess_rice_bits) {
            w.write_bit(1);
            w.write_ue(excess_arith.size());
            for (uint8_t byte : excess_arith) w.write_bits(byte, 8);
        } else {
            w.write_bit(0);
            w.write_bits(static_cast<uint64_t>(excess_k), 5);
            write_rice(w, excess.data(), excess.size(), excess_k);
        }
    }
    w.write_ue(payload.size());
    for (uint8_t byte : payload) w.write_bits(byte, 8);
    trial.bits = w.bit_count();
    return trial;
}

// Screens and exact-trials the bundled forms for one leaf's coded
// residuals; returns the smallest complete mode-3 encoding found
// (bits = SIZE_MAX when none beats incumbent_bits). Screening is
// Rice-domain (probe form); admission is by exact writer bits.
BundledTrial trial_bundled(const std::vector<int64_t>& residuals,
                           const CrossResiduals* cross, size_t cross_offset,
                           size_t incumbent_bits) {
    BundledTrial best;
    const size_t n = residuals.size();
    if (n < 1024) return best;
    auto consider = [&](BundledTrial&& trial) {
        if (trial.bits < incumbent_bits && trial.bits < best.bits)
            best = std::move(trial);
    };
    auto byte_limit_for = [&](size_t bound_bits) {
        return bound_bits / 8 + 1;
    };
    // Partner residuals for C5 (stream 0 same-sample coded values).
    std::vector<int64_t> partner;
    std::vector<char> partner_known;
    bool have_partner = false;
    if (cross) {
        partner.assign(n, 0);
        partner_known.assign(n, 0);
        size_t known = 0;
        for (size_t i = 0; i < n; ++i) {
            bool k = false;
            partner[i] =
                cross_residual_value(*cross, cross_offset + i, k);
            partner_known[i] = k ? 1 : 0;
            known += k ? 1 : 0;
        }
        have_partner = known >= n / 2;
    }
    auto regress = [&](int alpha) {
        std::vector<int64_t> out(n);
        for (size_t i = 0; i < n; ++i)
            out[i] = residuals[i] -
                     (partner_known[i]
                          ? c5_prediction(alpha, partner[i])
                          : 0);
        return out;
    };
    // Screening scores are mean-absolute approximations of Rice
    // bits (count * log2(1 + mean|r|)): the probe's exact Rice
    // screening ranked candidates the same way, and exact admission
    // below is by complete writer bits, so screening only needs to
    // rank and gate, at O(n) simple operations per candidate
    // instead of repeated Rice passes with allocations.
    auto approx_bits = [](double count, double mean_abs) {
        return count * std::log2(1.0 + mean_abs);
    };
    // C5 alpha candidates: least-squares centre, screened
    // neighbourhood (probe screened a full grid; the LS centre plus
    // +-16 in steps captures the same basin at bounded cost).
    std::vector<int> alpha_candidates;
    if (have_partner) {
        double num = 0, den = 0, base_abs = 0;
        for (size_t i = 0; i < n; ++i) {
            base_abs += std::fabs(static_cast<double>(residuals[i]));
            if (!partner_known[i]) continue;
            num += static_cast<double>(residuals[i]) *
                   static_cast<double>(partner[i]);
            den += static_cast<double>(partner[i]) *
                   static_cast<double>(partner[i]);
        }
        if (den > 0) {
            const double centre = 128.0 * num / den;
            const int a0 = static_cast<int>(std::max(
                -128.0, std::min(127.0, std::round(centre))));
            const double base_score =
                approx_bits(static_cast<double>(n), base_abs / n);
            std::vector<std::pair<double, int>> screened;
            for (int da : {-16, -8, -4, -2, 0, 2, 4, 8, 16}) {
                const int alpha = std::max(-128, std::min(127, a0 + da));
                if (alpha == 0) continue;
                bool dup = false;
                for (const auto& sc : screened)
                    if (sc.second == alpha) dup = true;
                if (dup) continue;
                double sum_abs = 0;
                for (size_t i = 0; i < n; ++i) {
                    const int64_t t =
                        residuals[i] -
                        (partner_known[i]
                             ? c5_prediction(alpha, partner[i])
                             : 0);
                    sum_abs += std::fabs(static_cast<double>(t));
                }
                screened.emplace_back(
                    approx_bits(static_cast<double>(n), sum_abs / n),
                    alpha);
            }
            std::sort(screened.begin(), screened.end());
            // Screen gate: approximate saving must clear 0.05%
            // before paying exact bitplane trials.
            for (size_t i = 0; i < screened.size() && i < 2; ++i)
                if (screened[i].first + base_score / 2000 < base_score)
                    alpha_candidates.push_back(screened[i].second);
        }
    }
    // C4 threshold screening on a residual vector: quantile +
    // power candidates, approximate score of masked remainder +
    // excess + gaps from sorted absolute values and prefix sums
    // (probe form, approximated as above).
    auto screen_thresholds = [&](const std::vector<int64_t>& r) {
        std::vector<int64_t> sorted(n);
        double base_abs = 0;
        for (size_t i = 0; i < n; ++i) {
            sorted[i] = r[i] >= 0 ? r[i] : -r[i];
            base_abs += static_cast<double>(sorted[i]);
        }
        std::sort(sorted.begin(), sorted.end());
        std::vector<double> prefix(n + 1, 0.0);
        for (size_t i = 0; i < n; ++i)
            prefix[i + 1] = prefix[i] + static_cast<double>(sorted[i]);
        std::vector<int64_t> cand;
        for (double q : {0.90, 0.95, 0.975, 0.99, 0.995}) {
            const size_t idx = std::min(
                n - 1, static_cast<size_t>(q * static_cast<double>(n)));
            cand.push_back(sorted[idx]);
        }
        for (int64_t t : {8, 32, 128, 512, 2048}) cand.push_back(t);
        std::sort(cand.begin(), cand.end());
        cand.erase(std::unique(cand.begin(), cand.end()), cand.end());
        const double base_score =
            approx_bits(static_cast<double>(n), base_abs / n);
        std::vector<std::pair<double, int64_t>> screened;
        for (int64_t t : cand) {
            // Outliers are sorted[keep..n), |r| > t.
            const size_t keep = static_cast<size_t>(
                std::upper_bound(sorted.begin(), sorted.end(), t) -
                sorted.begin());
            const size_t outliers = n - keep;
            if (outliers == 0 || outliers > n / 4) continue;
            const double rem_mean = prefix[keep] / static_cast<double>(n);
            const double excess_mean =
                ((prefix[n] - prefix[keep]) -
                 static_cast<double>(t) * static_cast<double>(outliers)) /
                static_cast<double>(outliers);
            const double gap_mean =
                static_cast<double>(n) / static_cast<double>(outliers);
            const double score =
                approx_bits(static_cast<double>(n), rem_mean) +
                approx_bits(static_cast<double>(outliers), excess_mean) +
                static_cast<double>(outliers) *
                    std::log2(1.0 + gap_mean);
            if (score + base_score / 2000 < base_score)
                screened.emplace_back(score, t);
        }
        std::sort(screened.begin(), screened.end());
        std::vector<int64_t> out;
        for (size_t i = 0; i < screened.size() && i < 2; ++i)
            out.push_back(screened[i].second);
        return out;
    };
    // Exact trials use the cross context when available (the probe's
    // min(enhanced, cross) was cross-dominated on stream 1; trialling
    // both doubled the bitplane cost for a rare win). The byte limit
    // tightens to the best bundled trial so far, so later trials
    // abandon as soon as they cannot improve it.
    size_t limit = byte_limit_for(incumbent_bits);
    auto consider_tightening = [&](BundledTrial&& trial) {
        consider(std::move(trial));
        if (best.bits != SIZE_MAX)
            limit = std::min(limit, byte_limit_for(best.bits));
    };
    const bool use_cross = cross != nullptr;
    // C5 alone (top alphas).
    for (int alpha : alpha_candidates) {
        const std::vector<int64_t> t = regress(alpha);
        consider_tightening(build_bundled_trial(
            t, true, alpha, -1, use_cross, cross, cross_offset, limit));
    }
    // C4 alone (top thresholds on the original residuals).
    for (int64_t t : screen_thresholds(residuals))
        consider_tightening(build_bundled_trial(
            residuals, false, 0, t, use_cross, cross, cross_offset,
            limit));
    // Bundled C4+C5: top alpha, thresholds screened on the
    // regression-reduced residuals (the interaction the prototype
    // left unmeasured; exact admission decides).
    if (!alpha_candidates.empty()) {
        const int alpha = alpha_candidates[0];
        const std::vector<int64_t> t = regress(alpha);
        for (int64_t thr : screen_thresholds(t))
            consider_tightening(build_bundled_trial(
                t, true, alpha, thr, use_cross, cross, cross_offset,
                limit));
    }
    return best;
}

// Writes residuals with whichever method is smallest: plain Rice,
// context-adaptive arithmetic, or partitioned Rice (local Rice parameter
// per partition, FLAC-style, for nonstationary residual scale). The
// arithmetic payload is length-prefixed and copied bit by bit: segments
// start at arbitrary bit offsets within a frame, so the payload must not
// rely on byte alignment.
// Returns the entropy method written (0 Rice, 1 arithmetic,
// 2 partitioned Rice, 3 bitplane); used by the residual dump.
// mode_out, when given, receives the method-3 mode (0 plain,
// 1 enhanced, 2 enhanced+cross, 3 probability bundle/mlp48,
// 4 bundled C4/C5 escape) or -1.
// try_bundled enables the C4/C5 exact trial (incumbent leaf only,
// effort >= 5; see trial_bundled).
void append_writer(BitWriter& dst, const BitWriter& src);
int write_residuals(BitWriter& w, const std::vector<int64_t>& residuals,
                    bool allow_arith, const CrossResiduals* cross = nullptr,
                    size_t cross_offset = 0,
                    const EntropyMeta& meta = EntropyMeta{},
                    int entropy_effort = 0, bool try_bundled = false,
                    int* mode_out = nullptr) {
    if (mode_out) *mode_out = -1;
    int k = 0;
    const size_t rice_bits = 2 + 5 + best_rice_bits(residuals, k);

    // Partitioned Rice candidate, chosen by exact estimate.
    int best_order = 0;
    size_t partitioned_bits = SIZE_MAX;
    std::vector<int> partition_ks;
    if (residuals.size() >= 256) {
        for (int order = 1; order <= 6; ++order) {
            const size_t partitions = size_t{1} << order;
            if (residuals.size() / partitions < 32) break;
            const size_t part_len = residuals.size() / partitions;
            size_t bits = 2 + 3 + partitions * 5;
            std::vector<int> ks;
            ks.reserve(partitions);
            for (size_t part = 0; part < partitions; ++part) {
                const size_t begin = part * part_len;
                const size_t end = part + 1 == partitions ? residuals.size()
                                                          : begin + part_len;
                int pk = 0;
                bits += best_rice_bits(residuals.data() + begin, end - begin, pk);
                ks.push_back(pk);
            }
            if (bits < partitioned_bits) {
                partitioned_bits = bits;
                best_order = order;
                partition_ks = std::move(ks);
            }
        }
    }

    // Exact-trial abandonment: a range-coded trial whose emitted
    // prefix already makes its charged size unable to win can stop
    // early; the selection below is unchanged (see the limits).
    // Largest payload byte count B with header_bits + 8*B < bound
    // (strict) or <= bound (non-strict); SIZE_MAX when unbounded.
    auto byte_limit = [](size_t header_bits, size_t bound, bool strict) {
        if (bound == SIZE_MAX) return SIZE_MAX;
        if (strict) {
            if (bound <= header_bits) return size_t{0};
            return (bound - header_bits - 1) / 8;
        }
        if (bound < header_bits) return size_t{0};
        return (bound - header_bits) / 8;
    };

    std::vector<uint8_t> arith_bytes;
    size_t arith_bits = SIZE_MAX;
    if (allow_arith && !residuals.empty()) {
        // 2 method bits + Exp-Golomb length (<= 17 bits here) + payload.
        // Arithmetic wins only below rice_bits and at most
        // partitioned_bits; abandon past that size.
        const size_t limit = std::min(byte_limit(19, rice_bits, true),
                                      byte_limit(19, partitioned_bits, false));
        arith_bytes = encode_residuals_arith(residuals, limit);
        if (!arith_bytes.empty())
            arith_bits = 19 + arith_bytes.size() * 8;
    }

    std::vector<uint8_t> bitplane_bytes;
    size_t bitplane_bits = SIZE_MAX;
    int bitplane_max = 0;
    int bitplane_mode = 1; // 0 plain, 1 enhanced, 2 enhanced+cross,
                           // 3 bundle/mlp union (submode below)
    int bitplane_submode = 0;
    if (allow_arith && residuals.size() >= 256) {
        // Trial every applicable mode exact per leaf (2 enhanced +
        // cross when stream-0 residuals are available, 1 enhanced,
        // 0 plain); keep the smallest complete payload. The u2 mode
        // is charged in bitplane_bits (27 total header bits), and
        // each trial abandons once it cannot beat the incumbent or
        // win against the other methods.
        const size_t win_limit =
            std::min({byte_limit(27, rice_bits, true),
                      byte_limit(27, arith_bits, true),
                      byte_limit(27, partitioned_bits, false)});
        const int modes[3] = {2, 1, 0};
        for (int mode : modes) {
            if (mode == 2 && !cross) continue;
            const size_t limit =
                bitplane_bytes.empty()
                    ? win_limit
                    : std::min(win_limit, bitplane_bytes.size() - 1);
            std::vector<uint8_t> trial = encode_residuals_bitplane(
                residuals, bitplane_max, mode >= 1, limit,
                mode == 2 ? cross : nullptr, cross_offset);
            if (!trial.empty() &&
                (bitplane_bytes.empty() ||
                 trial.size() < bitplane_bytes.size())) {
                bitplane_bytes = std::move(trial);
                bitplane_mode = mode;
            }
        }
        if (!bitplane_bytes.empty())
            bitplane_bits = 27 + bitplane_bytes.size() * 8;
        // Mode 3 union: bundle submode at effort >= 5, mlp48
        // submode at archival effort >= 8 (decode cost, see
        // docs/FORMAT.md). Exact complete-payload trials charged
        // 28 header bits; admitted only when strictly smaller
        // than every incumbent, so no leaf regresses.
        if (entropy_effort >= 5) {
            const size_t win28 =
                std::min({byte_limit(28, rice_bits, true),
                          byte_limit(28, arith_bits, true),
                          byte_limit(28, partitioned_bits, true),
                          byte_limit(28, bitplane_bits, true)});
            const int submodes[2] = {0, 1};
            for (int submode : submodes) {
                if (submode == 1 && entropy_effort < 8) continue;
                const size_t limit =
                    bitplane_mode == 3
                        ? std::min(win28, bitplane_bytes.size() - 1)
                        : win28;
                std::vector<uint8_t> trial = encode_residuals_mode3(
                    residuals, submode, cross, cross_offset, meta,
                    limit);
                if (!trial.empty() &&
                    28 + trial.size() * 8 < bitplane_bits) {
                    bitplane_bytes = std::move(trial);
                    bitplane_bits = 28 + bitplane_bytes.size() * 8;
                    bitplane_mode = 3;
                    bitplane_submode = submode;
                    uint64_t max_z = 0;
                    for (int64_t r : residuals) {
                        const uint64_t z =
                            r >= 0 ? static_cast<uint64_t>(r) * 2
                                   : static_cast<uint64_t>(-r) * 2 - 1;
                        max_z = std::max(max_z, z);
                    }
                    bitplane_max =
                        max_z == 0 ? 0 : std::bit_width(max_z) - 1;
                }
            }
        }
    }

    // Bundled C4/C5 exact admission: strictly smaller than the
    // actual complete encoding of every other method (the charged
    // arith/bitplane sizes above overstate their ue length fields,
    // so compare against actual header bits here).
    if (try_bundled && allow_arith) {
        size_t incumbent_bits = std::min(rice_bits, partitioned_bits);
        if (!arith_bytes.empty())
            incumbent_bits = std::min(
                incumbent_bits,
                2 + ue_bits(arith_bytes.size()) + arith_bytes.size() * 8);
        if (!bitplane_bytes.empty())
            incumbent_bits = std::min(
                incumbent_bits,
                2 + 6 + 2 + (bitplane_mode == 3 ? 1 : 0) +
                    ue_bits(bitplane_bytes.size()) +
                    bitplane_bytes.size() * 8);
        BundledTrial bundled =
            trial_bundled(residuals, cross, cross_offset, incumbent_bits);
        if (bundled.bits < incumbent_bits) {
            append_writer(w, bundled.writer);
            if (mode_out) *mode_out = 4;
            return 3;
        }
    }

    if (bitplane_bits < rice_bits && bitplane_bits < arith_bits &&
        bitplane_bits <= partitioned_bits) {
        w.write_bits(3, 2);
        w.write_bits(static_cast<uint64_t>(bitplane_max), 6);
        w.write_bits(static_cast<uint64_t>(bitplane_mode), 2);
        if (bitplane_mode == 3)
            w.write_bits(static_cast<uint64_t>(bitplane_submode), 1);
        w.write_ue(bitplane_bytes.size());
        for (uint8_t byte : bitplane_bytes) w.write_bits(byte, 8);
        if (mode_out) *mode_out = bitplane_mode;
        return 3;
    } else if (arith_bits < rice_bits && arith_bits <= partitioned_bits) {
        w.write_bits(1, 2);
        w.write_ue(arith_bytes.size());
        for (uint8_t byte : arith_bytes) w.write_bits(byte, 8);
        return 1;
    } else if (partitioned_bits < rice_bits) {
        w.write_bits(2, 2);
        w.write_bits(static_cast<uint64_t>(best_order), 3);
        const size_t partitions = size_t{1} << best_order;
        const size_t part_len = residuals.size() / partitions;
        for (size_t part = 0; part < partitions; ++part) {
            w.write_bits(static_cast<uint64_t>(partition_ks[part]), 5);
            const size_t begin = part * part_len;
            const size_t end = part + 1 == partitions ? residuals.size() : begin + part_len;
            write_rice(w, residuals.data() + begin, end - begin, partition_ks[part]);
        }
        return 2;
    } else {
        w.write_bits(0, 2);
        w.write_bits(static_cast<uint64_t>(k), 5);
        write_rice(w, residuals.data(), residuals.size(), k);
        return 0;
    }
}

std::vector<int64_t> read_residuals_inner(BitReader& r, size_t count,
                                          const CrossResiduals* cross = nullptr,
                                          size_t cross_offset = 0,
                                          const EntropyMeta& meta = EntropyMeta{}) {
    const int method = static_cast<int>(r.read_bits(2));
    if (method == 0) {
        const int k = static_cast<int>(r.read_bits(5));
        std::vector<int64_t> out;
        out.reserve(count);
        for (size_t i = 0; i < count; ++i) out.push_back(read_rice_one(r, k));
        return out;
    }
    if (method == 2) {
        const int order = static_cast<int>(r.read_bits(3));
        const size_t partitions = size_t{1} << order;
        if (count < partitions)
            throw std::runtime_error("flsound: partitioned Rice count too small");
        const size_t part_len = count / partitions;
        std::vector<int64_t> out;
        out.reserve(count);
        for (size_t part = 0; part < partitions; ++part) {
            const int k = static_cast<int>(r.read_bits(5));
            const size_t begin = part * part_len;
            const size_t end = part + 1 == partitions ? count : begin + part_len;
            for (size_t i = begin; i < end; ++i) out.push_back(read_rice_one(r, k));
        }
        return out;
    }
    if (method == 3) {
        int max_plane = static_cast<int>(r.read_bits(6));
        if (max_plane == 63) {
            // Bundled C4/C5 escape (docs/FORMAT.md
            // "Bundled C4/C5 escape"): actual max plane follows.
            max_plane = static_cast<int>(r.read_bits(6));
            if (max_plane > 62)
                throw std::runtime_error(
                    "flsound: bitplane max plane above 62");
            const bool has_c5 = r.read_bit() != 0;
            const bool has_c4 = r.read_bit() != 0;
            const bool use_cross = r.read_bit() != 0;
            if (!has_c5 && !has_c4)
                throw std::runtime_error(
                    "flsound: bundled mode without C4 or C5");
            if ((has_c5 || use_cross) && !cross)
                throw std::runtime_error(
                    "flsound: bundled mode without reference stream");
            int alpha = 0;
            if (has_c5)
                alpha = static_cast<int>(r.read_bits(8)) - 128;
            std::vector<char> mask(count, 0);
            std::vector<size_t> positions;
            int64_t threshold = 0;
            std::vector<int64_t> excess;
            if (has_c4) {
                const uint64_t thr = r.read_ue();
                if (thr > (1ull << 62))
                    throw std::runtime_error(
                        "flsound: outlier threshold too large");
                threshold = static_cast<int64_t>(thr);
                const uint64_t outlier_count = r.read_ue();
                if (outlier_count == 0 || outlier_count > count)
                    throw std::runtime_error(
                        "flsound: outlier count out of range");
                const int gap_k = static_cast<int>(r.read_bits(5));
                int64_t pos = -1;
                for (uint64_t i = 0; i < outlier_count; ++i) {
                    uint64_t quotient = 0;
                    while (r.read_bit() == 0) {
                        ++quotient;
                        if (quotient > count)
                            throw std::runtime_error(
                                "flsound: outlier gap too large");
                    }
                    const uint64_t gap =
                        (quotient << gap_k) |
                        (gap_k > 0 ? r.read_bits(gap_k) : 0);
                    pos += static_cast<int64_t>(gap) + 1;
                    if (pos < 0 ||
                        pos >= static_cast<int64_t>(count))
                        throw std::runtime_error(
                            "flsound: outlier position out of range");
                    mask[static_cast<size_t>(pos)] = 1;
                    positions.push_back(static_cast<size_t>(pos));
                }
                if (r.read_bit() != 0) {
                    const uint64_t len = r.read_ue();
                    if (len > (1u << 28) ||
                        len > r.bits_remaining() / 8)
                        throw std::runtime_error(
                            "flsound: outlier payload too large");
                    if (len == 0)
                        throw std::runtime_error(
                            "flsound: zero-length outlier payload");
                    excess = decode_residuals_arith(
                        r.read_payload(static_cast<size_t>(len)),
                        static_cast<size_t>(outlier_count));
                } else {
                    const int excess_k =
                        static_cast<int>(r.read_bits(5));
                    excess.reserve(
                        static_cast<size_t>(outlier_count));
                    for (uint64_t i = 0; i < outlier_count; ++i)
                        excess.push_back(read_rice_one(r, excess_k));
                }
                for (int64_t e : excess)
                    if (e == 0)
                        throw std::runtime_error(
                            "flsound: zero outlier excess");
            }
            const uint64_t len = r.read_ue();
            if (len > (1u << 28) || len > r.bits_remaining() / 8)
                throw std::runtime_error(
                    "flsound: bitplane payload too large");
            if ((len == 0) != (count == 0))
                throw std::runtime_error(
                    "flsound: bitplane payload length inconsistent "
                    "with residual count");
            std::vector<int64_t> out =
                has_c4 ? decode_masked_bitplane(
                             r.read_payload(static_cast<size_t>(len)),
                             count, max_plane, mask,
                             use_cross ? cross : nullptr, cross_offset)
                       : decode_residuals_bitplane(
                             r.read_payload(static_cast<size_t>(len)),
                             count, max_plane, true,
                             use_cross ? cross : nullptr, cross_offset);
            for (size_t i = 0; i < positions.size(); ++i) {
                const uint64_t excess_mag =
                    excess[i] >= 0
                        ? static_cast<uint64_t>(excess[i])
                        : static_cast<uint64_t>(-(excess[i] + 1)) + 1;
                if (excess_mag >
                    (1ull << 62) - static_cast<uint64_t>(threshold))
                    throw std::runtime_error(
                        "flsound: residual magnitude too large");
                const int64_t mag = threshold +
                                    static_cast<int64_t>(excess_mag);
                out[positions[i]] = excess[i] < 0 ? -mag : mag;
            }
            if (has_c5) {
                for (size_t i = 0; i < count; ++i) {
                    bool known = false;
                    const int64_t partner = cross_residual_value(
                        *cross, cross_offset + i, known);
                    if (!known) continue;
                    const int64_t pred = c5_prediction(alpha, partner);
                    if ((pred > 0 && out[i] > (int64_t{1} << 62) - pred) ||
                        (pred < 0 && out[i] < -(int64_t{1} << 62) - pred))
                        throw std::runtime_error(
                            "flsound: residual magnitude too large");
                    out[i] += pred;
                }
            }
            return out;
        }
        if (max_plane > 62)
            throw std::runtime_error(
                "flsound: bitplane max plane above 62");
        const int mode = static_cast<int>(r.read_bits(2));
        if (mode == 2 && !cross)
            throw std::runtime_error(
                "flsound: cross mode without reference stream");
        const int submode =
            mode == 3 ? static_cast<int>(r.read_bits(1)) : 0;
        const uint64_t len = r.read_ue();
        // Validate against bits actually present before allocating:
        // reserving the declared length first let a crafted frame
        // force a 256 MiB allocation from a tiny payload (found by
        // the CRC-valid fuzz campaign).
        if (len > (1u << 28) || len > r.bits_remaining() / 8)
            throw std::runtime_error("flsound: bitplane payload too large");
        if ((len == 0) != (count == 0))
            throw std::runtime_error(
                "flsound: bitplane payload length inconsistent with "
                "residual count");
        std::vector<uint8_t> payload =
            r.read_payload(static_cast<size_t>(len));
        if (mode == 3) {
            if (!mode3_geometry_valid(count, cross_offset, cross != nullptr))
                throw std::runtime_error("flsound: invalid mode3 leaf geometry");
            std::vector<uint64_t> z(count, 0);
            if (submode == 0)
                mode3_bitplane_loop<false, 0>(z, max_plane, cross,
                                              cross_offset, meta,
                                              &payload, SIZE_MAX);
            else
                mode3_bitplane_loop<false, 1>(z, max_plane, cross,
                                              cross_offset, meta,
                                              &payload, SIZE_MAX);
            std::vector<int64_t> out(count);
            for (size_t i = 0; i < count; ++i)
                out[i] = (z[i] % 2 == 0)
                             ? static_cast<int64_t>(z[i] / 2)
                             : -static_cast<int64_t>((z[i] + 1) / 2);
            return out;
        }
        return decode_residuals_bitplane(payload, count, max_plane,
                                         mode >= 1,
                                         mode == 2 ? cross : nullptr,
                                         cross_offset);
    }
    if (method != 1) throw std::runtime_error("flsound: invalid residual method");
    const uint64_t len = r.read_ue();
    if (len > (1u << 28) || len > r.bits_remaining() / 8)
        throw std::runtime_error("flsound: arithmetic payload too large");
    // Leniency pinned (docs/FORMAT.md): a zero-length arithmetic
    // payload for a non-empty residual count (or a payload for an
    // empty count) is refused; the encoder never writes either.
    if ((len == 0) != (count == 0))
        throw std::runtime_error(
            "flsound: arithmetic payload length inconsistent with "
            "residual count");
    return decode_residuals_arith(r.read_payload(static_cast<size_t>(len)), count);
}

// Decoder limit (docs/FORMAT.md): coded residual magnitude is capped
// at 2^62. Legitimate residuals are bounded by stream width (<= 34
// bits) plus predictor gain, far below this; the cap keeps residual +
// prediction arithmetic inside int64 for crafted files.
std::vector<int64_t> read_residuals(BitReader& r, size_t count,
                                    const CrossResiduals* cross = nullptr,
                                    size_t cross_offset = 0,
                                    const EntropyMeta& meta = EntropyMeta{}) {
    std::vector<int64_t> out =
        read_residuals_inner(r, count, cross, cross_offset, meta);
    for (int64_t v : out)
        if (v > (1ll << 62) || v < -(1ll << 62))
            throw std::runtime_error("flsound: residual magnitude too large");
    return out;
}

// ---------------------------------------------------------------------------
// Predictors. A "stream" is one decorrelated channel within one frame.
// Segments may use samples before the segment (same frame) as history, so
// warm-up samples are stored only at the very start of a frame.
// ---------------------------------------------------------------------------

struct SynthPartial;
struct SynthBlock;
struct PredictorSpec {
    int kind = 1; // 0 constant, 1 verbatim, 2 fixed, 3 LPC, 4 pitch+LPC,
                  // 5 cross-channel FIR + LPC (second stereo stream only),
                  // 6 MDL synth program + LPC/cascade on model residual,
                  // 7 bar template (long lag + gain) + LPC on correction.
                  // Kind 7 reuses pitch_lag/pitch_gain_q10 for its lag/gain.
    int synth_block = 0; // Kind 6: sub-block size (1024/2048/4096).
    std::shared_ptr<const std::vector<SynthBlock>> synth_blocks;
    std::vector<int32_t> cross_coeffs; // Kind 5: 8 taps on reference stream.
    int order = 0;
    int shift = 0;
    std::vector<int32_t> coeffs; // Quantized LPC coefficients, Q(shift).
    int pitch_lag = 0;
    int32_t pitch_gain_q10 = 0;
    // Section history (kind 7 only): when section_history is set the
    // leaf's warm-up rule is absolute (segment_abs is the segment's
    // first sample position in the file) and its template may reach
    // into decoded PCM before the frame. template_values/x_prefix
    // are encoder-only materializations of the template samples and
    // of the stream-coordinate values just before the segment, both
    // aligned to segment positions [offset-32, offset+len) and
    // [offset-32, offset) respectively (32 = max LPC order, so any
    // order's e-history is covered); they are never serialized --
    // the decoder recomputes the same values from PCM history.
    // uses_section_history records that the leaf actually references
    // positions before its frame (encoder header-flag accounting).
    bool section_history = false;
    uint64_t segment_abs = 0;
    bool uses_section_history = false;
    std::shared_ptr<const std::vector<int64_t>> template_values;
    std::shared_ptr<const std::vector<int64_t>> x_prefix;
    // Encoder-only provenance of the base coefficients (0 unknown,
    // 1 OLS/joint-OLS, 2 autocorrelation, 3 GPU autocorrelation).
    // Effort-9 DDS uses it as a searchable dimension; never serialized.
    int lpc_source = 0;
    // Coefficient inheritance (wave-6 C12): kind 3 with order field
    // 0 + form 0 in the stream; order/shift/coeffs are the previous
    // LPC-bearing leaf's in the same stream and frame. The spec
    // carries the inherited values so prediction is unchanged.
    bool inherit_coeffs = false;
    bool use_nlms = false;
    int nlms_order = 0;
    int nlms_mu_q14 = 0;
    bool use_nlms2 = false; // Second cascaded stage (Monkey's/WavPack-style).
    int nlms2_order = 0;
    int nlms2_mu_q14 = 0;
    bool use_signsign = false; // Third stage: sign-sign adaptive filter.
    int signsig_order = 0;
    int signsig_step = 0; // Q14 weight step (combiner: base step s).
    // Archival long sign-sign (orders 512/1024, effort 9 exact trials
    // only): mode 0 = one dense filter, mode 1 = sign-sign combiner
    // over sub-filters of orders {order/16, order/4, order}. Encoded
    // in the previously refused sign-sign order codes 6/7, so every
    // pre-existing bitstream decodes identically and older decoders
    // refuse long-stage leaves instead of misdecoding them.
    int signsig_mode = 0;
    int64_t constant_value = 0;
    // Encoder-side residual cache: estimation, NLMS variants and exact
    // encoding of the same spec share one residual computation. Copies
    // of the spec share the cache; the key guards against reuse for a
    // different segment. Never serialized.
    mutable std::shared_ptr<const std::vector<int64_t>> cached_residuals;
    mutable size_t cached_offset = SIZE_MAX;
    mutable size_t cached_len = 0;
};

// ---- Kind 6: MDL synth program + LPC/cascade on the model residual ----
// (B2 lane, docs/EXTREME.md.) The segment is partitioned into sub-blocks
// of synth_block samples; each sub-block either carries no program
// (model = 0) or a program of <= 16 sinusoidal partials with quadratic
// polynomial amplitude envelopes. The coded sequence is e = x - model,
// optionally LPC-predicted (order/shift/coeffs as kind 3; order 0 = e
// feeds the NLMS cascade directly). Synthesis is integer-only: a Q30
// oscillator recurrence whose rotation coefficients come from integer
// CORDIC on the transmitted frequency code, so encoder and decoder
// produce the identical model on every platform. Frequencies sit on a
// sr/(B*128) grid: freq_code/(B*128) cycles/sample, charged in
// log2(B*64) bits. Coefficients are signed 12-bit integers scaled by
// 2^coef_shift (coef_shift in [-6, 24], charged in 5 bits).
struct SynthPartial {
    uint32_t freq_code = 0;
    int32_t coef[6] = {}; // a0,a1,a2 (cos env), b0,b1,b2 (sin env)
};
struct SynthBlock {
    bool admitted = false;
    int coef_shift = 0;
    std::vector<SynthPartial> partials;
};

int synth_freq_bits(int block) {
    return block == 1024 ? 16 : block == 2048 ? 17 : 18;
}
int synth_block_code(int block) { return block == 1024 ? 0 : block == 2048 ? 1 : 2; }

size_t synth_param_bits(int block, const std::vector<SynthBlock>& blocks) {
    size_t bits = 2; // Sub-block size code.
    const int fb = synth_freq_bits(block);
    for (const SynthBlock& b : blocks) {
        bits += 1; // Admission flag, charged whether set or not.
        if (b.admitted)
            bits += 4 + 5 + b.partials.size() * static_cast<size_t>(fb + 72);
    }
    return bits;
}

// Integer CORDIC: cos/sin of theta = 2*pi*inc/2^32 for inc in
// [0, 2^31) (theta in [0, pi)), returned in Q30. Deterministic integer
// arithmetic only; the atan table is atan(2^-i) in turns, Q32.
void synth_cordic(uint32_t inc, int64_t& cos_q30, int64_t& sin_q30) {
    static constexpr int64_t kAtan[31] = {
        536870912, 316933406, 167458907, 85004756, 42667331, 21354465,
        10679838, 5340245, 2670163, 1335087, 667544, 333772, 166886,
        83443, 41722, 20861, 10430, 5215, 2608, 1304, 652, 326, 163, 81,
        41, 20, 10, 5, 3, 1, 1};
    int64_t z = static_cast<int64_t>(inc);
    bool flip = false;
    if (inc > (1u << 30)) { // theta > pi/2: use pi - theta, negate cos.
        z = (1ll << 31) - z;
        flip = true;
    }
    int64_t x = 652032874; // 1/K in Q30, K = prod sqrt(1 + 2^-2i).
    int64_t y = 0;
    for (int i = 0; i < 31; ++i) {
        const int64_t x_next = z >= 0 ? x - (y >> i) : x + (y >> i);
        const int64_t y_next = z >= 0 ? y + (x >> i) : y - (x >> i);
        z += z >= 0 ? -kAtan[i] : kAtan[i];
        x = x_next;
        y = y_next;
    }
    cos_q30 = flip ? -x : x;
    sin_q30 = y;
}

// Model samples for one sub-block of length len_b (<= block). Writes
// zeros for a non-admitted block. u = (2i - (len_b-1)) / (len_b-1) in
// Q15 (floor division); envelope a0 + a1*u + a2*u^2 in coefficient
// units; oscillator phase starts at 0 at the sub-block start.
void synth_model_block(const SynthBlock& blk, int block, size_t len_b,
                       int64_t* out) {
    for (size_t i = 0; i < len_b; ++i) out[i] = 0;
    if (!blk.admitted || len_b == 0) return;
    const int log2_block = block == 1024 ? 10 : block == 2048 ? 11 : 12;
    std::vector<int64_t> acc(len_b, 0);
    std::vector<int64_t> u_q15(len_b, 0), u2_q15(len_b, 0);
    if (len_b > 1) {
        const int64_t denom = static_cast<int64_t>(len_b) - 1;
        for (size_t i = 0; i < len_b; ++i) {
            const int64_t num =
                (2 * static_cast<int64_t>(i) - denom) << 15;
            int64_t u = num / denom;
            if (num % denom != 0 && num < 0) --u;
            u_q15[i] = u;
            u2_q15[i] = (u * u) >> 15;
        }
    }
    for (const SynthPartial& p : blk.partials) {
        const uint32_t inc = p.freq_code << (25 - log2_block);
        int64_t cos_t = 0, sin_t = 0;
        synth_cordic(inc, cos_t, sin_t);
        int64_t c = 1ll << 30, s = 0;
        for (size_t i = 0; i < len_b; ++i) {
            const int64_t env_a = p.coef[0] + ((p.coef[1] * u_q15[i]) >> 15) +
                                  ((p.coef[2] * u2_q15[i]) >> 15);
            const int64_t env_b = p.coef[3] + ((p.coef[4] * u_q15[i]) >> 15) +
                                  ((p.coef[5] * u2_q15[i]) >> 15);
            acc[i] += (env_a * c + env_b * s + (1ll << 29)) >> 30;
            const int64_t c_next = (c * cos_t - s * sin_t + (1ll << 29)) >> 30;
            const int64_t s_next = (s * cos_t + c * sin_t + (1ll << 29)) >> 30;
            c = c_next;
            s = s_next;
        }
    }
    const int shift = blk.coef_shift;
    for (size_t i = 0; i < len_b; ++i) {
        if (shift >= 0)
            out[i] = acc[i] << shift;
        else
            out[i] = (acc[i] + (1ll << (-shift - 1))) >> (-shift);
    }
}

// Model over a whole segment of length len.
std::vector<int64_t> synth_model_segment(int block,
                                         const std::vector<SynthBlock>& blocks,
                                         size_t len) {
    std::vector<int64_t> model(len, 0);
    const size_t b = static_cast<size_t>(block);
    for (size_t start = 0, idx = 0; start < len; start += b, ++idx) {
        if (idx >= blocks.size()) break;
        synth_model_block(blocks[idx], block, std::min(b, len - start),
                          model.data() + start);
    }
    return model;
}

// ---------------------------------------------------------------------------
// Residual dump (AI round 0, docs/NEURAL.md). Encoder-side only: records
// describe the leaves of the winning decorrelation mode / segment tree,
// never losing portfolio trials, and never change the encoded bytes.
// Residuals are in the wasted-bit-shifted stream domain (the exact values
// the entropy coder sees). Format: JSONL, one header line then one leaf
// record per line; see docs/NEURAL.md for the schema.
// ---------------------------------------------------------------------------
struct ResidualDumpContext {
    uint64_t frame_index = 0;
    uint64_t frame_offset = 0; // Samples per channel before this frame.
    // Added to the encoder's gate depth to recover the actual segment
    // tree depth (root = 0) for dump records; see segment_gate_depth.
    int depth_offset = 0;
    int stream = 0;
    int decorrelation_mode = 0;
    int32_t generalized_k = 0;
    int stream_bits = 0; // Before wasted-bit shift.
    int wasted_bits = 0;
};

struct ResidualDumpRecord {
    ResidualDumpContext context;
    size_t segment_offset = 0; // Within the frame.
    size_t segment_len = 0;
    int depth = 0;
    PredictorSpec spec; // Cache pointers in the copy are ignored.
    int entropy_method = -1;
    int entropy_mode = -1; // Method-3 mode; -1 otherwise.
    size_t warmup = 0;
    std::vector<int64_t> warmup_values;
    std::vector<int64_t> primary_residuals;
    std::vector<int64_t> coded_residuals;
};

void append_json_ints(std::string& out, const std::vector<int64_t>& values) {
    out.push_back('[');
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) out.push_back(',');
        out += std::to_string(values[i]);
    }
    out.push_back(']');
}
void append_json_ints32(std::string& out, const std::vector<int32_t>& values) {
    out.push_back('[');
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) out.push_back(',');
        out += std::to_string(values[i]);
    }
    out.push_back(']');
}

std::string residual_dump_header(uint32_t sample_rate, uint8_t channels,
                                 uint8_t bits_per_sample, int effort,
                                 uint32_t frame_samples, uint64_t total_samples,
                                 bool total_known) {
    std::string out = "{\"type\":\"header\",\"format\":\"flitzsound-residual-dump\","
                      "\"version\":1";
    out += ",\"sample_rate\":" + std::to_string(sample_rate);
    out += ",\"channels\":" + std::to_string(channels);
    out += ",\"bits_per_sample\":" + std::to_string(bits_per_sample);
    out += ",\"effort\":" + std::to_string(effort);
    out += ",\"frame_samples\":" + std::to_string(frame_samples);
    out += ",\"total_samples\":";
    out += total_known ? std::to_string(total_samples) : "null";
    out += "}\n";
    return out;
}

std::string residual_dump_line(const ResidualDumpRecord& r) {
    const PredictorSpec& spec = r.spec;
    std::string out = "{\"type\":\"leaf\"";
    out += ",\"frame\":" + std::to_string(r.context.frame_index);
    out += ",\"frame_offset\":" + std::to_string(r.context.frame_offset);
    out += ",\"stream\":" + std::to_string(r.context.stream);
    out += ",\"decorrelation_mode\":" +
           std::to_string(r.context.decorrelation_mode);
    out += ",\"generalized_k\":" + std::to_string(r.context.generalized_k);
    out += ",\"stream_bits\":" + std::to_string(r.context.stream_bits);
    out += ",\"wasted_bits\":" + std::to_string(r.context.wasted_bits);
    out += ",\"segment_offset\":" + std::to_string(r.segment_offset);
    out += ",\"segment_len\":" + std::to_string(r.segment_len);
    out += ",\"depth\":" + std::to_string(r.depth);
    out += ",\"predictor_kind\":" + std::to_string(spec.kind);
    out += ",\"order\":" + std::to_string(spec.order);
    out += ",\"shift\":" + std::to_string(spec.shift);
    out += ",\"coeffs\":";
    append_json_ints32(out, spec.coeffs);
    out += ",\"cross_coeffs\":";
    append_json_ints32(out, spec.cross_coeffs);
    out += ",\"pitch_lag\":" + std::to_string(spec.pitch_lag);
    out += ",\"pitch_gain_q10\":" + std::to_string(spec.pitch_gain_q10);
    out += ",\"constant_value\":" + std::to_string(spec.constant_value);
    out += ",\"nlms\":{\"enabled\":";
    out += spec.use_nlms ? "true" : "false";
    out += ",\"order\":" + std::to_string(spec.nlms_order);
    out += ",\"mu_q14\":" + std::to_string(spec.nlms_mu_q14);
    out += ",\"stage2_enabled\":";
    out += spec.use_nlms2 ? "true" : "false";
    out += ",\"stage2_order\":" + std::to_string(spec.nlms2_order);
    out += ",\"stage2_mu_q14\":" + std::to_string(spec.nlms2_mu_q14);
    out += ",\"signsign_enabled\":";
    out += spec.use_signsign ? "true" : "false";
    out += ",\"signsign_order\":" + std::to_string(spec.signsig_order);
    out += ",\"signsign_step\":" + std::to_string(spec.signsig_step);
    out += ",\"signsign_mode\":" + std::to_string(spec.signsig_mode);
    out += "}";
    out += ",\"entropy_method\":" + std::to_string(r.entropy_method);
    out += ",\"entropy_mode\":" + std::to_string(r.entropy_mode);
    out += ",\"warmup\":" + std::to_string(r.warmup);
    out += ",\"warmup_values\":";
    append_json_ints(out, r.warmup_values);
    out += ",\"primary_residuals\":";
    append_json_ints(out, r.primary_residuals);
    out += ",\"coded_residuals\":";
    append_json_ints(out, r.coded_residuals);
    out += "}\n";
    return out;
}

void write_residual_dump(const std::string& path, const std::string& header,
                         const std::vector<ResidualDumpRecord>& records,
                         bool append) {
    std::ofstream out(path, std::ios::binary |
                                (append ? std::ios::app : std::ios::trunc));
    if (!out) throw std::runtime_error("cannot write residual dump " + path);
    out << header;
    for (const ResidualDumpRecord& record : records)
        out << residual_dump_line(record);
    out.flush();
    if (!out) throw std::runtime_error("residual dump write failed for " + path);
}

// Number of leading segment samples stored verbatim because the predictor
// history reaches before the start of the frame.
size_t warmup_count(const PredictorSpec& spec, size_t segment_offset, size_t segment_len) {
    size_t need = 0;
    if (spec.kind == 2 || spec.kind == 3 || spec.kind == 5 || spec.kind == 6)
        need = static_cast<size_t>(spec.order);
    if (spec.kind == 4 || spec.kind == 7)
        need = static_cast<size_t>(spec.pitch_lag + spec.order);
    // Section-history kind 7: history reaches to absolute position 0,
    // so the warm-up rule is measured from the segment's absolute
    // position, not its frame offset. Every other kind (and kind 7
    // without the header flag) keeps the frame-relative rule.
    const uint64_t base = (spec.kind == 7 && spec.section_history)
                              ? spec.segment_abs
                              : static_cast<uint64_t>(segment_offset);
    if (base >= need) return 0;
    return std::min(segment_len, need - static_cast<size_t>(base));
}

// Encoder-side accessors for kind-4/7 template arithmetic at
// frame-relative position n (n may be negative for e-history before
// a segment at the frame start, which only section leaves have).
// With materialized section values the template/x samples come from
// the spec; otherwise they are decoded-history stream values.
int64_t template_at(const PredictorSpec& spec,
                    const std::vector<int64_t>& stream, size_t offset,
                    int64_t n) {
    if (spec.template_values)
        return (*spec.template_values)[static_cast<size_t>(
            n - (static_cast<int64_t>(offset) - 32))];
    return stream[static_cast<size_t>(n - spec.pitch_lag)];
}
int64_t stream_x_at(const PredictorSpec& spec,
                    const std::vector<int64_t>& stream, size_t offset,
                    int64_t n) {
    if (spec.x_prefix && n < static_cast<int64_t>(offset))
        return (*spec.x_prefix)[static_cast<size_t>(
            n - (static_cast<int64_t>(offset) - 32))];
    return stream[static_cast<size_t>(n)];
}

int64_t fixed_predict(const std::vector<int64_t>& x, size_t n, int order) {
    switch (order) {
        case 1: return x[n - 1];
        case 2: return 2 * x[n - 1] - x[n - 2];
        case 3: return 3 * x[n - 1] - 3 * x[n - 2] + x[n - 3];
        case 4: return 4 * x[n - 1] - 6 * x[n - 2] + 4 * x[n - 3] - x[n - 4];
        default: return 0;
    }
}

// Coefficient constraints (enforced by quantize_coefficients and by the
// decoder's spec validation) bound |acc| below 2^55, so int64 accumulation
// is exact on every platform including MSVC, which has no __int128.
int64_t lpc_predict(const std::vector<int64_t>& x, size_t n, const PredictorSpec& spec) {
    // Four accumulators break the multiply-add dependency chain;
    // integer addition reordering is exact under the bound above.
    int64_t acc = 0, acc1 = 0, acc2 = 0, acc3 = 0;
    const int32_t* coeffs = spec.coeffs.data();
    const int64_t* hist = n > 0 ? &x[n - 1] : x.data();
    int i = 0;
    for (; i + 4 <= spec.order; i += 4) {
        acc += static_cast<int64_t>(coeffs[i]) * hist[-i];
        acc1 += static_cast<int64_t>(coeffs[i + 1]) * hist[-i - 1];
        acc2 += static_cast<int64_t>(coeffs[i + 2]) * hist[-i - 2];
        acc3 += static_cast<int64_t>(coeffs[i + 3]) * hist[-i - 3];
    }
    for (; i < spec.order; ++i)
        acc += static_cast<int64_t>(coeffs[i]) * hist[-i];
    acc += acc1 + acc2 + acc3;
    if (spec.shift > 0) acc += 1ll << (spec.shift - 1);
    return acc >> spec.shift; // Arithmetic shift (C++20) = floor_div_pow2.
}

// Kind 5 prediction: own LPC history plus 8 cross taps on the reference
// (first) stream at lags 0..7. Reference samples before the frame start
// are zero on both sides. Same coefficient bounds as LPC.
int64_t cross_predict(const std::vector<int64_t>& x, const std::vector<int64_t>& ref,
                      size_t n, const PredictorSpec& spec) {
    int64_t acc = 0;
    for (int i = 0; i < spec.order; ++i)
        acc += static_cast<int64_t>(spec.coeffs[static_cast<size_t>(i)]) *
               x[n - 1 - static_cast<size_t>(i)];
    for (size_t i = 0; i < spec.cross_coeffs.size(); ++i) {
        const int64_t r = n >= i ? ref[n - i] : 0;
        acc += static_cast<int64_t>(spec.cross_coeffs[i]) * r;
    }
    if (spec.shift > 0) acc += 1ll << (spec.shift - 1);
    return floor_div_pow2(acc, spec.shift);
}

// Cascade prediction accumulation bounds. Coded residuals are capped at
// 2^62 and cascade history feeds back through the prediction, so a
// crafted CRC-valid frame can pump history magnitudes far beyond any
// legitimate residual (bounded by stream width plus predictor gain,
// < 2^41) and overflow a plain int64 dot product — confirmed by the
// CRC-valid fuzz campaign (tests/fuzz_decode.cpp) as a signed-overflow
// in the sign-sign stage. The prediction therefore clamps each past
// value to +-2^44 and saturates the accumulator at +-2^62. Encoder and
// decoder apply the identical clamp, so adaptation stays in lockstep
// and legitimate files (history never near 2^44) decode bit-exactly as
// before; only crafted files see the clamp, and they then fail the
// stream-width check or the PCM SHA-256. Bounds: |weight| <= 2^17, so
// |term| <= 2^61 and acc + term <= 2^62 + 2^61 < 2^63 before clamping;
// |prediction| <= 2^48, so residual = error + prediction stays inside
// int64 for |error| <= 2^62. The Q14 shift rounds to nearest (ties
// toward positive infinity, as in lpc_predict): floor rounding left a
// -0.5 LSB prediction bias that is large against small coded
// residuals; round-to-nearest measured -0.239% on the offline cascade
// replication (docs/CODEC.md) and is confirmed by exact-codec sizes
// recorded there. acc is clamped to +-2^62, so acc + 2^13 cannot
// overflow.
constexpr int64_t kCascadePastClamp = 1ll << 44;
constexpr int64_t kCascadeAccClamp = 1ll << 62;

// Past residuals are accessed as a descending span: base[-i] is the
// residual i steps ago (the duplicated ring buffer guarantees this
// span, zero-filled before the segment start). max_mag is the
// largest |base[-i]| over the span.
//
// Fast path: every cascade stage clamps each weight so that
// sum |weights| <= 2^22 (per-tap clamp 2^17 at order <= 32, scaled
// down above that). With max_mag <= 2^40 the plain dot product is
// therefore bounded by 2^62 and neither clamp can bind, so it is
// bit-identical to the clamped form without per-tap clamp branches.
// Legitimate history (< 2^41, usually < 2^25) always takes it; only
// crafted CRC-valid frames reach the clamped loop.
uint64_t cascade_max_mag(const int64_t* base, int order) {
    uint64_t max_mag = 1;
    for (int i = 0; i < order; ++i) {
        const int64_t v = base[-i];
        const uint64_t mag = v >= 0 ? static_cast<uint64_t>(v)
                                    : static_cast<uint64_t>(-(v + 1)) + 1;
        max_mag = std::max(max_mag, mag);
    }
    return max_mag;
}

// The cascade stages store weights reversed (weights_rev[j] is tap
// order-1-j) so the dot product and the adaptation both walk the
// history span and the weights in ascending, contiguous order.
// Integer addition is exact under the bounds above, so the reversed
// sum is bit-identical to the tap-order sum; the clamped slow path
// below preserves the per-tap clamp order (newest tap first, j
// descending). C++20 right shift of negative values is arithmetic,
// i.e. exactly floor_div_pow2(acc + 2^13, 14).
int64_t cascade_prediction_rev(const int32_t* weights_rev,
                               const int64_t* base, int order,
                               uint64_t max_mag) {
    if (max_mag <= (1ull << 40)) {
        const int64_t* past = base - (order - 1); // oldest first
        int64_t acc = 0, acc1 = 0, acc2 = 0, acc3 = 0;
        int j = 0;
        for (; j + 4 <= order; j += 4) {
            acc += static_cast<int64_t>(weights_rev[j]) * past[j];
            acc1 += static_cast<int64_t>(weights_rev[j + 1]) * past[j + 1];
            acc2 += static_cast<int64_t>(weights_rev[j + 2]) * past[j + 2];
            acc3 += static_cast<int64_t>(weights_rev[j + 3]) * past[j + 3];
        }
        for (; j < order; ++j)
            acc += static_cast<int64_t>(weights_rev[j]) * past[j];
        return ((acc + acc1 + acc2 + acc3) + (1ll << 13)) >> 14;
    }
    int64_t acc = 0;
    for (int j = order - 1; j >= 0; --j) {
        const int64_t clamped = clamp_i64(base[j - (order - 1)],
                                          -kCascadePastClamp,
                                          kCascadePastClamp);
        acc = clamp_i64(acc + static_cast<int64_t>(weights_rev[j]) * clamped,
                        -kCascadeAccClamp, kCascadeAccClamp);
    }
    return (acc + (1ll << 13)) >> 14;
}

// ---------------------------------------------------------------------------
// SIMD cascade kernels: AVX2 (x86-64 GCC/Clang) and NEON (AArch64
// GCC/Clang), runtime-dispatched; scalar fallback everywhere else,
// including MSVC and 32-bit ARM. Every kernel is exact integer
// arithmetic identical to the scalar form: dot-product reassociation
// is exact under the cascade bounds, adaptation reproduces the
// truncating division and clamp per tap. Orders are powers of two
// >= 8, so no scalar tails are needed.
// ---------------------------------------------------------------------------
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && \
    !defined(_MSC_VER)
#define FLITZSOUND_HAVE_AVX2_KERNELS 1
#include <immintrin.h>

bool cpu_has_avx2() {
    static const bool has = __builtin_cpu_supports("avx2");
    return has;
}

// Sum of weights[j] * past[j] (pre-shift accumulator).
__attribute__((target("avx2"))) int64_t cascade_dot32_avx2(
    const int32_t* weights_rev, const int32_t* past, int order) {
    __m256i acc = _mm256_setzero_si256();
    for (int j = 0; j < order; j += 8) {
        const __m256i w = _mm256_loadu_si256(
            reinterpret_cast<const __m256i*>(weights_rev + j));
        const __m256i p = _mm256_loadu_si256(
            reinterpret_cast<const __m256i*>(past + j));
        // pmuldq multiplies the low 32 bits of each 64-bit lane;
        // shuffle the odd elements down for the second half.
        acc = _mm256_add_epi64(acc, _mm256_mul_epi32(w, p));
        acc = _mm256_add_epi64(
            acc, _mm256_mul_epi32(_mm256_shuffle_epi32(w, 0xB1),
                                  _mm256_shuffle_epi32(p, 0xB1)));
    }
    const __m128i lo = _mm256_castsi256_si128(acc);
    const __m128i hi = _mm256_extracti128_si256(acc, 1);
    __m128i sum = _mm_add_epi64(lo, hi);
    sum = _mm_add_epi64(sum, _mm_shuffle_epi32(sum, 0x4E));
    return _mm_cvtsi128_si64(sum);
}

// NLMS prepare: prediction accumulator, xs[j] = past[j] >> x_shift
// (arithmetic), energy = 4096 + sum xs[j]^2. |xs| <= 4096 by the
// x_shift derivation, so pmaddwd on packed 16-bit xs is exact.
__attribute__((target("avx2"))) int64_t nlms_prepare_avx2(
    const int32_t* weights_rev, const int32_t* past, int order,
    int x_shift, int32_t* xs, int64_t& energy) {
    __m256i acc = _mm256_setzero_si256();
    __m256i energy_acc = _mm256_setzero_si256();
    const __m256i shift = _mm256_set1_epi32(x_shift);
    for (int j = 0; j < order; j += 8) {
        const __m256i w = _mm256_loadu_si256(
            reinterpret_cast<const __m256i*>(weights_rev + j));
        const __m256i p = _mm256_loadu_si256(
            reinterpret_cast<const __m256i*>(past + j));
        acc = _mm256_add_epi64(acc, _mm256_mul_epi32(w, p));
        acc = _mm256_add_epi64(
            acc, _mm256_mul_epi32(_mm256_shuffle_epi32(w, 0xB1),
                                  _mm256_shuffle_epi32(p, 0xB1)));
        const __m256i x = _mm256_srav_epi32(p, shift);
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(xs + j), x);
        // Pack xs to 16-bit (saturating pack is exact: |xs| <= 4096)
        // and pmaddwd xs*xs pairwise into 32-bit lanes, then widen.
        const __m256i packed = _mm256_packs_epi32(x, x);
        const __m256i squares = _mm256_madd_epi16(packed, packed);
        energy_acc = _mm256_add_epi64(
            energy_acc,
            _mm256_cvtepi32_epi64(_mm256_castsi256_si128(squares)));
        energy_acc = _mm256_add_epi64(
            energy_acc, _mm256_cvtepi32_epi64(
                            _mm256_extracti128_si256(squares, 1)));
    }
    const __m128i lo = _mm256_castsi256_si128(acc);
    const __m128i hi = _mm256_extracti128_si256(acc, 1);
    __m128i sum = _mm_add_epi64(lo, hi);
    sum = _mm_add_epi64(sum, _mm_shuffle_epi32(sum, 0x4E));
    const __m128i elo = _mm256_castsi256_si128(energy_acc);
    const __m128i ehi = _mm256_extracti128_si256(energy_acc, 1);
    __m128i esum = _mm_add_epi64(elo, ehi);
    esum = _mm_add_epi64(esum, _mm_shuffle_epi32(esum, 0x4E));
    // pmaddwd counted each xs twice (packed x with itself); the
    // duplicated half is exact, so halving restores the sum.
    energy = 4096 + _mm_cvtsi128_si64(esum) / 2;
    return _mm_cvtsi128_si64(sum);
}

// NLMS adaptation: weights[j] = clamp(weights[j] +
// trunc(factor_q12 * xs[j] / 4096), +-weight_clamp).
// |factor_q12| <= 2^30 and |xs| <= 4096, so products fit int64 and
// pmuldq (signed 32x32) is exact.
__attribute__((target("avx2"))) void nlms_adapt_avx2(
    int32_t* weights_rev, const int32_t* xs, int order,
    int64_t factor_q12, int64_t weight_clamp) {
    const __m256i factor = _mm256_set1_epi64x(factor_q12);
    const __m256i clamp_hi = _mm256_set1_epi64x(weight_clamp);
    const __m256i clamp_lo = _mm256_set1_epi64x(-weight_clamp);
    const __m256i zero = _mm256_setzero_si256();
    const __m256i bias_mask = _mm256_set1_epi64x(4095);
    const __m256i sign_fill =
        _mm256_set1_epi64x(static_cast<int64_t>(0xFFFFFFFF80000000ull));
    for (int j = 0; j < order; j += 4) {
        const __m128i x128 = _mm_loadu_si128(
            reinterpret_cast<const __m128i*>(xs + j));
        const __m256i x = _mm256_cvtepi32_epi64(x128);
        const __m256i v = _mm256_mul_epi32(factor, x);
        // delta = trunc(v / 4096): bias negatives, arithmetic shift
        // emulated with logical shift + sign fill (AVX2 has no
        // 64-bit arithmetic shift).
        const __m256i negative = _mm256_cmpgt_epi64(zero, v);
        const __m256i t =
            _mm256_add_epi64(v, _mm256_and_si256(negative, bias_mask));
        const __m256i delta = _mm256_or_si256(
            _mm256_srli_epi64(t, 12),
            _mm256_and_si256(_mm256_cmpgt_epi64(zero, t), sign_fill));
        const __m128i w128 = _mm_loadu_si128(
            reinterpret_cast<const __m128i*>(weights_rev + j));
        __m256i w = _mm256_add_epi64(_mm256_cvtepi32_epi64(w128), delta);
        // clamp via compare+blend (no 64-bit min/max in AVX2)
        w = _mm256_blendv_epi8(w, clamp_hi, _mm256_cmpgt_epi64(w, clamp_hi));
        w = _mm256_blendv_epi8(w, clamp_lo, _mm256_cmpgt_epi64(clamp_lo, w));
        // Pack low dwords of the four 64-bit lanes.
        const __m256i shuffled = _mm256_shuffle_epi32(w, 0x08);
        const __m128i packed = _mm256_castsi256_si128(
            _mm256_permutevar8x32_epi32(
                shuffled, _mm256_setr_epi32(0, 1, 4, 5, 0, 0, 0, 0)));
        _mm_storeu_si128(reinterpret_cast<__m128i*>(weights_rev + j), packed);
    }
}

// Sign-sign adaptation: weights[j] = clamp(weights[j] +
// signed_step * sign(past[j]), +-clamp).
__attribute__((target("avx2"))) void signsig_adapt_avx2(
    int32_t* weights_rev, const int32_t* past, int order,
    int64_t signed_step, int64_t clamp) {
    const __m256i step = _mm256_set1_epi32(static_cast<int32_t>(signed_step));
    const __m256i clamp_hi = _mm256_set1_epi32(static_cast<int32_t>(clamp));
    const __m256i clamp_lo = _mm256_set1_epi32(static_cast<int32_t>(-clamp));
    const __m256i zero = _mm256_setzero_si256();
    for (int j = 0; j < order; j += 8) {
        const __m256i p = _mm256_loadu_si256(
            reinterpret_cast<const __m256i*>(past + j));
        // cmpgt yields -1/0 lanes; subtract in this order for
        // sign(p) in {-1, 0, 1}.
        const __m256i sign = _mm256_sub_epi32(_mm256_cmpgt_epi32(zero, p),
                                              _mm256_cmpgt_epi32(p, zero));
        const __m256i w = _mm256_loadu_si256(
            reinterpret_cast<const __m256i*>(weights_rev + j));
        __m256i updated =
            _mm256_add_epi32(w, _mm256_mullo_epi32(step, sign));
        updated = _mm256_min_epi32(_mm256_max_epi32(updated, clamp_lo),
                                   clamp_hi);
        _mm256_storeu_si256(reinterpret_cast<__m256i*>(weights_rev + j),
                            updated);
    }
}
#endif // AVX2 kernels

// NEON mirror of the AVX2 kernels above. AdvSIMD is mandatory in
// ARMv8-A, so the compile-time __ARM_NEON guard is the real gate
// (arm64-v8a Android, Linux AArch64); the Linux/Android HWCAP check
// is a runtime belt-and-braces dispatch, and any target compiled
// without NEON (32-bit ARM, MSVC) keeps the scalar path. Same exact
// integer semantics: 32x32->64 widening multiplies, arithmetic
// shifts, per-tap truncating division and clamp.
#if defined(__aarch64__) && defined(__ARM_NEON) && \
    (defined(__GNUC__) || defined(__clang__)) && !defined(_MSC_VER)
#define FLITZSOUND_HAVE_NEON_KERNELS 1
#include <arm_neon.h>
#if defined(__linux__)
#include <asm/hwcap.h>
#include <sys/auxv.h>
#endif

bool cpu_has_neon() {
#if defined(__linux__) && defined(HWCAP_ASIMD)
    static const bool has =
        (getauxval(AT_HWCAP) & static_cast<unsigned long>(HWCAP_ASIMD)) != 0;
    return has;
#else
    return true; // AdvSIMD is mandatory in ARMv8-A; __ARM_NEON gated above
#endif
}

namespace {
// Horizontal sum of two int64 lanes (exact; reassociation is safe
// under the cascade bounds, as in the AVX2 form).
int64_t hsum_s64(int64x2_t a, int64x2_t b) {
    const int64x2_t sum = vaddq_s64(a, b);
    return vgetq_lane_s64(sum, 0) + vgetq_lane_s64(sum, 1);
}
} // namespace

// Sum of weights[j] * past[j] (pre-shift accumulator).
int64_t cascade_dot32_neon(const int32_t* weights_rev, const int32_t* past,
                           int order) {
    int64x2_t acc0 = vdupq_n_s64(0);
    int64x2_t acc1 = vdupq_n_s64(0);
    for (int j = 0; j < order; j += 8) {
        const int32x4_t w0 = vld1q_s32(weights_rev + j);
        const int32x4_t p0 = vld1q_s32(past + j);
        const int32x4_t w1 = vld1q_s32(weights_rev + j + 4);
        const int32x4_t p1 = vld1q_s32(past + j + 4);
        acc0 = vmlal_s32(acc0, vget_low_s32(w0), vget_low_s32(p0));
        acc0 = vmlal_s32(acc0, vget_high_s32(w0), vget_high_s32(p0));
        acc1 = vmlal_s32(acc1, vget_low_s32(w1), vget_low_s32(p1));
        acc1 = vmlal_s32(acc1, vget_high_s32(w1), vget_high_s32(p1));
    }
    return hsum_s64(acc0, acc1);
}

// NLMS prepare: prediction accumulator, xs[j] = past[j] >> x_shift
// (arithmetic), energy = 4096 + sum xs[j]^2. |xs| <= 4096 by the
// x_shift derivation, so the widening squares are exact.
int64_t nlms_prepare_neon(const int32_t* weights_rev, const int32_t* past,
                          int order, int x_shift, int32_t* xs,
                          int64_t& energy) {
    int64x2_t acc0 = vdupq_n_s64(0);
    int64x2_t acc1 = vdupq_n_s64(0);
    int64x2_t energy0 = vdupq_n_s64(0);
    int64x2_t energy1 = vdupq_n_s64(0);
    // Signed shift count: negative means arithmetic right shift.
    const int32x4_t shift = vdupq_n_s32(-x_shift);
    for (int j = 0; j < order; j += 8) {
        const int32x4_t w0 = vld1q_s32(weights_rev + j);
        const int32x4_t p0 = vld1q_s32(past + j);
        const int32x4_t w1 = vld1q_s32(weights_rev + j + 4);
        const int32x4_t p1 = vld1q_s32(past + j + 4);
        acc0 = vmlal_s32(acc0, vget_low_s32(w0), vget_low_s32(p0));
        acc0 = vmlal_s32(acc0, vget_high_s32(w0), vget_high_s32(p0));
        acc1 = vmlal_s32(acc1, vget_low_s32(w1), vget_low_s32(p1));
        acc1 = vmlal_s32(acc1, vget_high_s32(w1), vget_high_s32(p1));
        const int32x4_t x0 = vshlq_s32(p0, shift);
        const int32x4_t x1 = vshlq_s32(p1, shift);
        vst1q_s32(xs + j, x0);
        vst1q_s32(xs + j + 4, x1);
        energy0 = vmlal_s32(energy0, vget_low_s32(x0), vget_low_s32(x0));
        energy0 = vmlal_s32(energy0, vget_high_s32(x0), vget_high_s32(x0));
        energy1 = vmlal_s32(energy1, vget_low_s32(x1), vget_low_s32(x1));
        energy1 = vmlal_s32(energy1, vget_high_s32(x1), vget_high_s32(x1));
    }
    energy = 4096 + hsum_s64(energy0, energy1);
    return hsum_s64(acc0, acc1);
}

// NLMS adaptation: weights[j] = clamp(weights[j] +
// trunc(factor_q12 * xs[j] / 4096), +-weight_clamp).
// |factor_q12| <= 2^30 and |xs| <= 4096, so the factor fits int32
// and the widening 32x32 multiply is exact. NEON has no 64-bit
// min/max, so the clamp is compare+blend, as in the AVX2 form.
void nlms_adapt_neon(int32_t* weights_rev, const int32_t* xs, int order,
                     int64_t factor_q12, int64_t weight_clamp) {
    const int32x2_t factor = vdup_n_s32(static_cast<int32_t>(factor_q12));
    const int64x2_t clamp_hi = vdupq_n_s64(weight_clamp);
    const int64x2_t clamp_lo = vdupq_n_s64(-weight_clamp);
    const auto adapt_pair = [&](int64x2_t w, int32x2_t x) {
        const int64x2_t v = vmull_s32(factor, x);
        // delta = trunc(v / 4096): bias negatives, arithmetic shift.
        const int64x2_t bias =
            vandq_s64(vshrq_n_s64(v, 63), vdupq_n_s64(4095));
        const int64x2_t delta = vshrq_n_s64(vaddq_s64(v, bias), 12);
        w = vaddq_s64(w, delta);
        w = vbslq_s64(vcgtq_s64(w, clamp_hi), clamp_hi, w);
        w = vbslq_s64(vcgtq_s64(clamp_lo, w), clamp_lo, w);
        return w;
    };
    for (int j = 0; j < order; j += 4) {
        const int32x4_t x = vld1q_s32(xs + j);
        const int32x4_t w = vld1q_s32(weights_rev + j);
        const int64x2_t w_lo =
            adapt_pair(vmovl_s32(vget_low_s32(w)), vget_low_s32(x));
        const int64x2_t w_hi =
            adapt_pair(vmovl_s32(vget_high_s32(w)), vget_high_s32(x));
        // Clamped to +-2^17, so narrowing back to int32 is exact.
        vst1q_s32(weights_rev + j,
                  vcombine_s32(vmovn_s64(w_lo), vmovn_s64(w_hi)));
    }
}

// Sign-sign adaptation: weights[j] = clamp(weights[j] +
// signed_step * sign(past[j]), +-clamp).
void signsig_adapt_neon(int32_t* weights_rev, const int32_t* past, int order,
                        int64_t signed_step, int64_t clamp) {
    const int32x4_t step = vdupq_n_s32(static_cast<int32_t>(signed_step));
    const int32x4_t clamp_hi = vdupq_n_s32(static_cast<int32_t>(clamp));
    const int32x4_t clamp_lo = vdupq_n_s32(static_cast<int32_t>(-clamp));
    const int32x4_t zero = vdupq_n_s32(0);
    const auto adapt4 = [&](int j) {
        const int32x4_t p = vld1q_s32(past + j);
        // Compare yields -1/0 lanes; subtract in this order for
        // sign(p) in {-1, 0, 1}.
        const int32x4_t sign = vsubq_s32(
            vreinterpretq_s32_u32(vcgtq_s32(zero, p)),
            vreinterpretq_s32_u32(vcgtq_s32(p, zero)));
        const int32x4_t w = vld1q_s32(weights_rev + j);
        int32x4_t updated = vmlaq_s32(w, step, sign);
        updated = vminq_s32(vmaxq_s32(updated, clamp_lo), clamp_hi);
        vst1q_s32(weights_rev + j, updated);
    };
    for (int j = 0; j < order; j += 8) {
        adapt4(j);
        adapt4(j + 4);
    }
}
#endif // NEON kernels

// Unified SIMD dispatch for the four call sites below.
#if defined(FLITZSOUND_HAVE_AVX2_KERNELS)
#define FLITZSOUND_HAVE_SIMD_KERNELS 1
bool cpu_has_simd_kernels() { return cpu_has_avx2(); }
int64_t cascade_dot32_simd(const int32_t* w, const int32_t* p, int order) {
    return cascade_dot32_avx2(w, p, order);
}
int64_t nlms_prepare_simd(const int32_t* w, const int32_t* p, int order,
                          int x_shift, int32_t* xs, int64_t& energy) {
    return nlms_prepare_avx2(w, p, order, x_shift, xs, energy);
}
void nlms_adapt_simd(int32_t* w, const int32_t* xs, int order,
                     int64_t factor_q12, int64_t weight_clamp) {
    nlms_adapt_avx2(w, xs, order, factor_q12, weight_clamp);
}
void signsig_adapt_simd(int32_t* w, const int32_t* p, int order,
                        int64_t signed_step, int64_t clamp) {
    // 8-wide kernels, no tail: scalar form for any other order
    // (see cascade_prediction32).
    if (order < 8 || order % 8 != 0) {
        for (int j = 0; j < order; ++j) {
            const int sign_past = (p[j] > 0) - (p[j] < 0);
            w[j] = static_cast<int32_t>(clamp_i64(
                static_cast<int64_t>(w[j]) + signed_step * sign_past,
                -clamp, clamp));
        }
        return;
    }
    signsig_adapt_avx2(w, p, order, signed_step, clamp);
}
#elif defined(FLITZSOUND_HAVE_NEON_KERNELS)
#define FLITZSOUND_HAVE_SIMD_KERNELS 1
bool cpu_has_simd_kernels() { return cpu_has_neon(); }
int64_t cascade_dot32_simd(const int32_t* w, const int32_t* p, int order) {
    return cascade_dot32_neon(w, p, order);
}
int64_t nlms_prepare_simd(const int32_t* w, const int32_t* p, int order,
                          int x_shift, int32_t* xs, int64_t& energy) {
    return nlms_prepare_neon(w, p, order, x_shift, xs, energy);
}
void nlms_adapt_simd(int32_t* w, const int32_t* xs, int order,
                     int64_t factor_q12, int64_t weight_clamp) {
    nlms_adapt_neon(w, xs, order, factor_q12, weight_clamp);
}
void signsig_adapt_simd(int32_t* w, const int32_t* p, int order,
                        int64_t signed_step, int64_t clamp) {
    // 8-wide kernels, no tail: scalar form for any other order
    // (see cascade_prediction32).
    if (order < 8 || order % 8 != 0) {
        for (int j = 0; j < order; ++j) {
            const int sign_past = (p[j] > 0) - (p[j] < 0);
            w[j] = static_cast<int32_t>(clamp_i64(
                static_cast<int64_t>(w[j]) + signed_step * sign_past,
                -clamp, clamp));
        }
        return;
    }
    signsig_adapt_neon(w, p, order, signed_step, clamp);
}
#endif // SIMD dispatch

// Fast path when the whole window fits int32 (all legitimate
// material: residuals are bounded by stream width plus predictor
// gain): int32 history span, oldest first, weights reversed.
int64_t cascade_prediction32(const int32_t* weights_rev,
                             const int32_t* past, int order) {
#ifdef FLITZSOUND_HAVE_SIMD_KERNELS
    // The SIMD kernels walk 8-wide blocks with no scalar tail, so
    // they require order >= 8 and a multiple of 8. Every format-legal
    // cascade order satisfies this; the guard keeps any internal
    // spec bug from becoming an out-of-bounds vector load (the
    // effort-9 DDS combiner crash, 2026-12-18).
    if (cpu_has_simd_kernels() && order >= 8 && order % 8 == 0)
        return (cascade_dot32_simd(weights_rev, past, order) +
                (1ll << 13)) >>
               14;
#endif
    int64_t acc = 0, acc1 = 0, acc2 = 0, acc3 = 0;
    int j = 0;
    for (; j + 4 <= order; j += 4) {
        acc += static_cast<int64_t>(weights_rev[j]) * past[j];
        acc1 += static_cast<int64_t>(weights_rev[j + 1]) * past[j + 1];
        acc2 += static_cast<int64_t>(weights_rev[j + 2]) * past[j + 2];
        acc3 += static_cast<int64_t>(weights_rev[j + 3]) * past[j + 3];
    }
    for (; j < order; ++j)
        acc += static_cast<int64_t>(weights_rev[j]) * past[j];
    return ((acc + acc1 + acc2 + acc3) + (1ll << 13)) >> 14;
}

// Backward-adaptive NLMS cascade over primary residuals. Integer-only and
// exactly mirrored by the decoder; weights are clamped and prediction
// accumulation is bounded as described above.
struct NlmsCascade {
    int order = 0;
    int mu_q14 = 0;
    int32_t weights[256] = {}; // Q14, reversed: weights[j] = tap order-1-j
    // Duplicated ring buffer of past primary residuals (order <= 256):
    // each residual is written at slots k and k+256, so the last
    // `order` residuals are always the descending span base[-i].
    // Before the segment start the span reads the zero-initialized
    // slots (count < 256: base[-i] for i >= count indexes unwritten
    // slots in [count, 255]; count == 0 uses &history[255]).
    // history32 mirrors it truncated to int32; it is read only when
    // the window maximum fits int32, in which case every value in
    // the window was stored exactly.
    int64_t history[512] = {};
    int32_t history32[512] = {};
    uint64_t count = 0;
    // Monotonic deque of (index, |residual|) over the current
    // window, front = exact window maximum. Maintaining it in
    // push_history replaces a full max scan per sample; x_shift
    // derivation from the maximum is unchanged.
    uint64_t deque_index[256] = {};
    uint64_t deque_mag[256] = {};
    int deque_head = 0; // Circular position of the front entry.
    int deque_size = 0;

    NlmsCascade() = default;
    NlmsCascade(int order_, int mu_q14_) : order(order_), mu_q14(mu_q14_) {}

    const int64_t* past_base() const {
        return count == 0 ? &history[255]
                          : &history[256 + ((count - 1) & 255)];
    }
    uint64_t window_max_mag() const {
        return deque_size == 0 ? 1 : std::max<uint64_t>(1, deque_mag[deque_head]);
    }
    void push_history(int64_t residual) {
        history[count & 255] = residual;
        history[256 + (count & 255)] = residual;
        const int32_t truncated =
            static_cast<int32_t>(static_cast<uint32_t>(residual));
        history32[count & 255] = truncated;
        history32[256 + (count & 255)] = truncated;
        if (order > 0) {
            const uint64_t mag = residual >= 0
                                     ? static_cast<uint64_t>(residual)
                                     : static_cast<uint64_t>(-(residual + 1)) + 1;
            // Expire entries that fall out of the next window
            // (indices <= count - order), then keep magnitudes
            // strictly decreasing from front to back.
            while (deque_size > 0 &&
                   deque_index[deque_head] + static_cast<uint64_t>(order) <= count) {
                deque_head = (deque_head + 1) & 255;
                --deque_size;
            }
            while (deque_size > 0) {
                const int back = (deque_head + deque_size - 1) & 255;
                if (deque_mag[back] > mag) break;
                --deque_size;
            }
            const int slot = (deque_head + deque_size) & 255;
            deque_index[slot] = count;
            deque_mag[slot] = mag;
            ++deque_size;
        }
        ++count;
    }

    int64_t predict() const {
        return cascade_prediction_rev(weights, past_base(), order,
                                      window_max_mag());
    }

    // Fused predict+adapt: one scan for max magnitude, one fused
    // prediction/xs/energy pass, one weight-update pass.
    // Encode: returns coded error. Decode: returns residual.
    int64_t step_encode(int64_t residual) {
        int64_t prediction = 0;
        int32_t xs[256];
        int64_t energy = 0;
        int x_shift = 0;
        prepare(prediction, xs, energy, x_shift);
        const int64_t error = residual - prediction;
        adapt(xs, energy, x_shift, error);
        push_history(residual);
        return error;
    }
    int64_t step_decode(int64_t error) {
        int64_t prediction = 0;
        int32_t xs[256];
        int64_t energy = 0;
        int x_shift = 0;
        prepare(prediction, xs, energy, x_shift);
        const int64_t residual = error + prediction;
        adapt(xs, energy, x_shift, error);
        push_history(residual);
        return residual;
    }

  private:
    // Computes the prediction and the scaled past residuals xs
    // (int32 always: x_shift caps at 40, so |xs| <= 2^23 even for
    // crafted history, and energy stays below 2^54) plus their
    // energy. Arithmetic right shift is floor division by 2^x_shift
    // (C++20), identical to floor_div_pow2.
    void prepare(int64_t& prediction, int32_t* xs, int64_t& energy,
                 int& x_shift) const {
        const uint64_t max_mag = window_max_mag();
        // Smallest shift with (max_mag >> shift) <= 4096, capped.
        x_shift = max_mag <= 4096
                      ? 0
                      : std::min(40, std::bit_width(max_mag - 1) - 12);
        energy = 4096;
        if (max_mag <= 0x7FFFFFFFull) {
            // int32 window, oldest first; xs in reversed-tap order
            // to match the reversed weights in adapt().
            const int32_t* base32 = count == 0
                                        ? &history32[255]
                                        : &history32[256 + ((count - 1) & 255)];
            const int32_t* past = base32 - (order - 1);
#ifdef FLITZSOUND_HAVE_SIMD_KERNELS
            if (cpu_has_simd_kernels()) {
                const int64_t acc = nlms_prepare_simd(
                    weights, past, order, x_shift, xs, energy);
                prediction = (acc + (1ll << 13)) >> 14;
                return;
            }
#endif
            int64_t acc = 0, acc1 = 0, acc2 = 0, acc3 = 0;
            int j = 0;
            for (; j + 4 <= order; j += 4) {
                acc += static_cast<int64_t>(weights[j]) * past[j];
                acc1 += static_cast<int64_t>(weights[j + 1]) * past[j + 1];
                acc2 += static_cast<int64_t>(weights[j + 2]) * past[j + 2];
                acc3 += static_cast<int64_t>(weights[j + 3]) * past[j + 3];
                for (int t = 0; t < 4; ++t) {
                    xs[j + t] = past[j + t] >> x_shift;
                    energy += static_cast<int64_t>(xs[j + t]) * xs[j + t];
                }
            }
            for (; j < order; ++j) {
                acc += static_cast<int64_t>(weights[j]) * past[j];
                xs[j] = past[j] >> x_shift;
                energy += static_cast<int64_t>(xs[j]) * xs[j];
            }
            prediction = ((acc + acc1 + acc2 + acc3) + (1ll << 13)) >> 14;
            return;
        }
        const int64_t* base = past_base();
        prediction = cascade_prediction_rev(weights, base, order, max_mag);
        const int64_t* past = base - (order - 1);
        for (int j = 0; j < order; ++j) {
            xs[j] = static_cast<int32_t>(past[j] >> x_shift);
            energy += static_cast<int64_t>(xs[j]) * xs[j];
        }
    }

    void adapt(const int32_t* xs, int64_t energy, int x_shift, int64_t error) {
        const int64_t e_scaled = clamp_i64(error >> x_shift, -65536, 65536);
        const int64_t weight_clamp = order > 32 ? (1 << 17) * 32 / order : (1 << 17);
        // One division per sample instead of per tap: factor in Q12.
        const int64_t factor_q12 =
            (static_cast<int64_t>(mu_q14) * e_scaled * 4096) / energy;
#ifdef FLITZSOUND_HAVE_SIMD_KERNELS
        if (cpu_has_simd_kernels()) {
            nlms_adapt_simd(weights, xs, order, factor_q12, weight_clamp);
            return;
        }
#endif
        for (int i = 0; i < order; ++i) {
            // (factor_q12 * xs[i]) / 4096 truncating toward zero,
            // branchlessly: bias negative values before the shift.
            const int64_t v = factor_q12 * xs[i];
            const int64_t delta = (v + ((v >> 63) & 4095)) >> 12;
            const int64_t w = static_cast<int64_t>(weights[i]) + delta;
            weights[i] =
                static_cast<int32_t>(clamp_i64(w, -weight_clamp, weight_clamp));
        }
    }
};

// Computes primary residuals for a segment. `stream` is the whole frame
// stream (encoder side, original values); the segment is
// [offset, offset+len). Warm-up samples produce no residual.
const std::vector<int64_t>& compute_residuals(const std::vector<int64_t>& stream, size_t offset, size_t len,
                                       const PredictorSpec& spec,
                                       const std::vector<int64_t>* reference = nullptr) {
    if (spec.cached_residuals && spec.cached_offset == offset && spec.cached_len == len)
        return *spec.cached_residuals;
    const size_t warm = warmup_count(spec, offset, len);
    std::vector<int64_t> residuals;
    residuals.reserve(len - warm);
    if ((spec.kind == 4 || spec.kind == 7) && warm < len) {
        // Pitch/template residual e[n] = x[n] - gain*x[n-lag], then LPC on e.
        // e history before the segment is recomputed from stream history,
        // exactly as the decoder recomputes it from decoded history.
        const size_t begin = offset + warm;
        // e over [begin-order, offset+len), indexed from e_begin
        // (signed: a section leaf at the frame start seeds its
        // e-history from PCM history before the frame). Values are
        // identical to the whole-frame form; only the buffer shrank.
        const int64_t e_begin =
            static_cast<int64_t>(begin) - spec.order;
        std::vector<int64_t> e(
            static_cast<size_t>(static_cast<int64_t>(offset + len) -
                                e_begin),
            0);
        for (int64_t n = e_begin;
             n < static_cast<int64_t>(offset + len); ++n) {
            const int64_t pitch_pred = floor_div_pow2(
                static_cast<int64_t>(spec.pitch_gain_q10) *
                        template_at(spec, stream, offset, n) +
                    512,
                10);
            e[static_cast<size_t>(n - e_begin)] =
                stream_x_at(spec, stream, offset, n) - pitch_pred;
        }
        for (size_t n = begin; n < offset + len; ++n) {
            int64_t acc = 0;
            const size_t idx = static_cast<size_t>(
                static_cast<int64_t>(n) - e_begin);
            for (int i = 0; i < spec.order; ++i)
                acc += static_cast<int64_t>(
                           spec.coeffs[static_cast<size_t>(i)]) *
                       e[idx - 1 - static_cast<size_t>(i)];
            if (spec.shift > 0) acc += 1ll << (spec.shift - 1);
            residuals.push_back(e[idx] - floor_div_pow2(acc, spec.shift));
        }
        spec.cached_residuals =
            std::make_shared<const std::vector<int64_t>>(std::move(residuals));
        spec.cached_offset = offset;
        spec.cached_len = len;
        return *spec.cached_residuals;
    }
    if (spec.kind == 6) {
        const std::vector<int64_t> model =
            synth_model_segment(spec.synth_block, *spec.synth_blocks, len);
        const size_t begin = offset + warm;
        const size_t base =
            begin > static_cast<size_t>(spec.order)
                ? begin - static_cast<size_t>(spec.order)
                : 0;
        std::vector<int64_t> e(offset + len - base, 0);
        for (size_t n = base; n < offset + len; ++n)
            e[n - base] = stream[n] - (n >= offset ? model[n - offset] : 0);
        for (size_t n = begin; n < offset + len; ++n) {
            const int64_t pred =
                spec.order > 0 ? lpc_predict(e, n - base, spec) : 0;
            residuals.push_back(e[n - base] - pred);
        }
        spec.cached_residuals =
            std::make_shared<const std::vector<int64_t>>(std::move(residuals));
        spec.cached_offset = offset;
        spec.cached_len = len;
        return *spec.cached_residuals;
    }
    for (size_t n = offset + warm; n < offset + len; ++n) {
        int64_t pred = 0;
        if (spec.kind == 2) pred = fixed_predict(stream, n, spec.order);
        if (spec.kind == 3) pred = lpc_predict(stream, n, spec);
        if (spec.kind == 5 && reference) pred = cross_predict(stream, *reference, n, spec);
        residuals.push_back(stream[n] - pred);
    }
    spec.cached_residuals =
        std::make_shared<const std::vector<int64_t>>(std::move(residuals));
    spec.cached_offset = offset;
    spec.cached_len = len;
    return *spec.cached_residuals;
}

// Applies the optional NLMS cascade: coded = residual - nlms_prediction.
std::vector<int64_t> nlms_stage_encode(const std::vector<int64_t>& residuals,
                                       int order, int mu) {
    NlmsCascade cascade(order, mu);
    std::vector<int64_t> coded;
    coded.reserve(residuals.size());
    for (int64_t r : residuals) coded.push_back(cascade.step_encode(r));
    return coded;
}

// Sign-sign adaptive stage: w += step * sign(error) * sign(past).
// Integer-only, decoder-identical. Screening (docs/CODEC.md) showed a
// third sign-sign stage beating a third NLMS stage on proxy residuals.
std::vector<int64_t> signsig_stage(const std::vector<int64_t>& in, int order,
                                   int step, bool encode) {
    // Weights reversed (weights[j] = tap order-1-j) and an int32
    // history mirror, as in NlmsCascade: prediction and adaptation
    // walk ascending contiguous spans, bit-identical results.
    // Ring capacity is the smallest power of two >= order (256 for
    // the classic orders, 1024 for the archival 512/1024 orders);
    // the duplicated span invariant is the same either way.
    const int ring = order > 256 ? 1024 : 256;
    const int ring_mask = ring - 1;
    int32_t weights[1024] = {};
    int64_t history[2048] = {}; // duplicated ring, as in NlmsCascade
    int32_t history32[2048] = {};
    uint64_t count = 0;
    const int64_t clamp = order > 32 ? (1 << 17) * 32 / order : (1 << 17);
    std::vector<int64_t> out;
    out.reserve(in.size());
    // Upper bound on the window maximum: if every residual so far is
    // within the fast-path bound, the window is too, and the exact
    // scan is skipped. Only crafted history ever crosses it, after
    // which the exact scan runs (identical results either way).
    uint64_t max_seen = 1;
    for (int64_t v : in) {
        const int64_t* base =
            count == 0
                ? &history[ring - 1]
                : &history[ring + ((count - 1) & ring_mask)];
        const uint64_t max_mag = max_seen <= (1ull << 40)
                                     ? max_seen
                                     : cascade_max_mag(base, order);
        const bool fast32 = max_mag <= 0x7FFFFFFFull;
        const int32_t* past32 = nullptr;
        int64_t prediction;
        if (fast32) {
            const int32_t* base32 =
                count == 0 ? &history32[ring - 1]
                           : &history32[ring + ((count - 1) & ring_mask)];
            past32 = base32 - (order - 1); // oldest first
            prediction = cascade_prediction32(weights, past32, order);
        } else {
            prediction = cascade_prediction_rev(weights, base, order, max_mag);
        }
        const int64_t residual = encode ? v : v + prediction;
        const int64_t error = encode ? v - prediction : v;
        const int sign_err = (error > 0) - (error < 0);
        if (sign_err != 0) {
            const int64_t signed_step = static_cast<int64_t>(step) * sign_err;
            if (fast32) {
#ifdef FLITZSOUND_HAVE_SIMD_KERNELS
                if (cpu_has_simd_kernels()) {
                    signsig_adapt_simd(weights, past32, order, signed_step,
                                       clamp);
                } else
#endif
                for (int j = 0; j < order; ++j) {
                    const int32_t past = past32[j];
                    const int sign_past = (past > 0) - (past < 0);
                    const int64_t w = static_cast<int64_t>(weights[j]) +
                                      signed_step * sign_past;
                    weights[j] =
                        static_cast<int32_t>(clamp_i64(w, -clamp, clamp));
                }
            } else {
                const int64_t* past = base - (order - 1);
                for (int j = 0; j < order; ++j) {
                    const int64_t sign_past = (past[j] > 0) - (past[j] < 0);
                    const int64_t w = static_cast<int64_t>(weights[j]) +
                                      signed_step * sign_past;
                    weights[j] =
                        static_cast<int32_t>(clamp_i64(w, -clamp, clamp));
                }
            }
        }
        history[count & ring_mask] = residual;
        history[ring + (count & ring_mask)] = residual;
        const int32_t truncated =
            static_cast<int32_t>(static_cast<uint32_t>(residual));
        history32[count & ring_mask] = truncated;
        history32[ring + (count & ring_mask)] = truncated;
        ++count;
        const uint64_t mag = residual >= 0
                                 ? static_cast<uint64_t>(residual)
                                 : static_cast<uint64_t>(-(residual + 1)) + 1;
        max_seen = std::max(max_seen, mag);
        out.push_back(encode ? error : residual);
    }
    return out;
}

// Sign-sign combiner stage (archival lane): three sign-sign
// sub-filters of orders {order/16, order/4, order} (order 512 or
// 1024) over the same stage input, combined by sign-sign-trained
// Q14 weights cw[k] (init 16384/3, step 16*base_step, clamped to
// +-16384). Sub-filter steps are {4,2,1}*base_step, adapted on the
// sign of the combined error (the form that screened best in the
// gap-3 probe, docs/CODEC.md). Each sub-prediction uses the shared
// cascade predict() (round-to-nearest, past/accumulator clamps);
// the combination clamps each sub-prediction to +-2^44 and
// saturates its accumulator at +-2^62 before the same Q14
// round-to-nearest shift, so |prediction| <= 2^48 and crafted
// history cannot overflow int64. Integer-only, decoder-identical.
std::vector<int64_t> combiner_stage(const std::vector<int64_t>& in,
                                    int order, int base_step,
                                    bool encode) {
    const int orders[3] = {order / 16, order / 4, order};
    const int steps[3] = {4 * base_step, 2 * base_step, base_step};
    int32_t weights[3][1024] = {}; // reversed per sub-filter
    int64_t cw[3] = {16384 / 3, 16384 / 3, 16384 / 3};
    int64_t history[2048] = {}; // duplicated 1024 ring
    int32_t history32[2048] = {};
    uint64_t count = 0;
    uint64_t max_seen = 1;
    std::vector<int64_t> out;
    out.reserve(in.size());
    for (int64_t v : in) {
        const int64_t* base = count == 0
                                  ? &history[1023]
                                  : &history[1024 + ((count - 1) & 1023)];
        const uint64_t max_mag = max_seen <= (1ull << 40)
                                     ? max_seen
                                     : cascade_max_mag(base, order);
        const bool fast32 = max_mag <= 0x7FFFFFFFull;
        const int32_t* base32 = count == 0
                                    ? &history32[1023]
                                    : &history32[1024 + ((count - 1) & 1023)];
        int64_t preds[3];
        for (int k = 0; k < 3; ++k) {
            preds[k] = fast32
                           ? cascade_prediction32(
                                 weights[k], base32 - (orders[k] - 1),
                                 orders[k])
                           : cascade_prediction_rev(weights[k], base,
                                                    orders[k], max_mag);
        }
        int64_t acc = 0;
        for (int k = 0; k < 3; ++k)
            acc = clamp_i64(acc + cw[k] * clamp_i64(preds[k],
                                                    -kCascadePastClamp,
                                                    kCascadePastClamp),
                            -kCascadeAccClamp, kCascadeAccClamp);
        const int64_t prediction = (acc + (1ll << 13)) >> 14;
        const int64_t residual = encode ? v : v + prediction;
        const int64_t error = encode ? v - prediction : v;
        const int sign_err = (error > 0) - (error < 0);
        if (sign_err != 0) {
            for (int k = 0; k < 3; ++k) {
                const int sign_pred = (preds[k] > 0) - (preds[k] < 0);
                cw[k] = clamp_i64(cw[k] + 16ll * base_step * sign_err *
                                              sign_pred,
                                  -16384, 16384);
            }
            for (int k = 0; k < 3; ++k) {
                const int64_t signed_step =
                    static_cast<int64_t>(steps[k]) * sign_err;
                const int64_t clamp =
                    (1 << 17) * 32 / orders[k]; // orders[k] >= 32
                if (fast32) {
                    const int32_t* past32 = base32 - (orders[k] - 1);
#ifdef FLITZSOUND_HAVE_SIMD_KERNELS
                    if (cpu_has_simd_kernels()) {
                        signsig_adapt_simd(weights[k], past32, orders[k],
                                           signed_step, clamp);
                    } else
#endif
                    for (int j = 0; j < orders[k]; ++j) {
                        const int sign_past =
                            (past32[j] > 0) - (past32[j] < 0);
                        weights[k][j] = static_cast<int32_t>(clamp_i64(
                            static_cast<int64_t>(weights[k][j]) +
                                signed_step * sign_past,
                            -clamp, clamp));
                    }
                } else {
                    const int64_t* past = base - (orders[k] - 1);
                    for (int j = 0; j < orders[k]; ++j) {
                        const int64_t sign_past =
                            (past[j] > 0) - (past[j] < 0);
                        weights[k][j] = static_cast<int32_t>(clamp_i64(
                            static_cast<int64_t>(weights[k][j]) +
                                signed_step * sign_past,
                            -clamp, clamp));
                    }
                }
            }
        }
        history[count & 1023] = residual;
        history[1024 + (count & 1023)] = residual;
        const int32_t truncated =
            static_cast<int32_t>(static_cast<uint32_t>(residual));
        history32[count & 1023] = truncated;
        history32[1024 + (count & 1023)] = truncated;
        ++count;
        const uint64_t mag = residual >= 0
                                 ? static_cast<uint64_t>(residual)
                                 : static_cast<uint64_t>(-(residual + 1)) + 1;
        max_seen = std::max(max_seen, mag);
        out.push_back(encode ? error : residual);
    }
    return out;
}

// Third-stage dispatch: dense sign-sign or the archival combiner.
std::vector<int64_t> signsig_apply(const std::vector<int64_t>& in,
                                   const PredictorSpec& spec, bool encode) {
    // Format invariant (validated again at header write/read): the
    // combiner exists only at orders 512/1024, whose sub-orders
    // {32,128,512}/{64,256,1024} the ring buffers are sized for. A
    // smaller combiner order would underflow the history span, so
    // refuse it here instead of trusting every spec producer.
    if (spec.signsig_mode == 1 && spec.signsig_order != 512 &&
        spec.signsig_order != 1024)
        throw std::runtime_error("flsound: invalid sign-sign combiner order");
    if (spec.signsig_mode == 1)
        return combiner_stage(in, spec.signsig_order, spec.signsig_step,
                              encode);
    return signsig_stage(in, spec.signsig_order, spec.signsig_step,
                         encode);
}

std::vector<int64_t> apply_nlms_encode(const std::vector<int64_t>& residuals, const PredictorSpec& spec) {
    if (!spec.use_nlms) return residuals;
    std::vector<int64_t> coded =
        nlms_stage_encode(residuals, spec.nlms_order, spec.nlms_mu_q14);
    if (spec.use_nlms2)
        coded = nlms_stage_encode(coded, spec.nlms2_order, spec.nlms2_mu_q14);
    if (spec.use_signsign) coded = signsig_apply(coded, spec, true);
    return coded;
}

std::vector<int64_t> nlms_stage_decode(const std::vector<int64_t>& coded, int order,
                                       int mu) {
    NlmsCascade cascade(order, mu);
    std::vector<int64_t> residuals;
    residuals.reserve(coded.size());
    for (int64_t error : coded) residuals.push_back(cascade.step_decode(error));
    return residuals;
}

std::vector<int64_t> apply_nlms_decode(const std::vector<int64_t>& coded, const PredictorSpec& spec) {
    if (!spec.use_nlms) return coded;
    std::vector<int64_t> residuals = coded;
    if (spec.use_signsign) residuals = signsig_apply(residuals, spec, false);
    if (spec.use_nlms2)
        residuals = nlms_stage_decode(residuals, spec.nlms2_order, spec.nlms2_mu_q14);
    return nlms_stage_decode(residuals, spec.nlms_order, spec.nlms_mu_q14);
}

// ---------------------------------------------------------------------------
// LPC analysis (encoder only; floating point allowed here).
// ---------------------------------------------------------------------------

// Solves A x = b by Gaussian elimination with partial pivoting.
bool solve_linear(std::vector<std::vector<double>> a, std::vector<double> b, std::vector<double>& x) {
    const size_t n = b.size();
    for (size_t col = 0; col < n; ++col) {
        size_t pivot = col;
        for (size_t row = col + 1; row < n; ++row)
            if (std::fabs(a[row][col]) > std::fabs(a[pivot][col])) pivot = row;
        if (std::fabs(a[pivot][col]) < 1e-18) return false;
        std::swap(a[pivot], a[col]);
        std::swap(b[pivot], b[col]);
        for (size_t row = col + 1; row < n; ++row) {
            const double factor = a[row][col] / a[col][col];
            for (size_t k = col; k < n; ++k) a[row][k] -= factor * a[col][k];
            b[row] -= factor * b[col];
        }
    }
    x.assign(n, 0.0);
    for (size_t i = n; i-- > 0;) {
        double sum = b[i];
        for (size_t k = i + 1; k < n; ++k) sum -= a[i][k] * x[k];
        x[i] = sum / a[i][i];
    }
    return true;
}

// Ordinary least squares (covariance method): minimizes the actual residual
// energy over this segment, unlike autocorrelation LPC which optimizes a
// stationary approximation. This is one of the main gains over FLAC.
bool ols_coefficients(const std::vector<int64_t>& stream, size_t offset, size_t len, int order,
                      std::vector<double>& coeffs) {
    if (len <= static_cast<size_t>(order) + 8) return false;
    const size_t begin = std::max(offset, static_cast<size_t>(order));
    if (begin >= offset + len) return false;
    // Gram matrix entries are lag-correlation sums over shifted ranges:
    // R[i][j] = sum_n x[n-1-i] * x[n-1-j]. Prefix sums of x[m]*x[m+d] for
    // each lag d give every entry in O(1) after O(n*order) preprocessing,
    // instead of the naive O(n*order^2) outer-product accumulation. This
    // is also the GPU-shaped formulation (independent lag lanes).
    const size_t lo = begin - static_cast<size_t>(order); // First index used.
    const size_t hi = offset + len;                       // One past last used.
    const size_t span = hi - lo;
    // Flat prefix storage: one allocation instead of `order` vectors;
    // summation order (and therefore the coefficients) is unchanged.
    std::vector<double> prefix(static_cast<size_t>(order) * (span + 1), 0.0);
    for (int d = 0; d < order; ++d) {
        double* pref = prefix.data() + static_cast<size_t>(d) * (span + 1);
        for (size_t m = 0; m < span; ++m) {
            const size_t idx = lo + m;
            const double term = (idx + static_cast<size_t>(d) < hi)
                                    ? static_cast<double>(stream[idx]) *
                                          static_cast<double>(stream[idx + static_cast<size_t>(d)])
                                    : 0.0;
            pref[m + 1] = pref[m] + term;
        }
    }
    auto lag_sum = [&](int d, size_t m_begin, size_t m_end) {
        // Sum of x[m]*x[m+d] for m in [m_begin, m_end), absolute indices.
        const double* pref = prefix.data() + static_cast<size_t>(d) * (span + 1);
        return pref[m_end - lo] - pref[m_begin - lo];
    };
    std::vector<std::vector<double>> matrix(static_cast<size_t>(order),
                                            std::vector<double>(static_cast<size_t>(order), 0.0));
    std::vector<double> rhs(static_cast<size_t>(order), 0.0);
    // rhs[i] = sum_n x[n] * x[n-1-i] needs lag i+1 up to `order`;
    // compute directly in O(n*order).
    for (int i = 0; i < order; ++i) {
        double sum = 0;
        for (size_t n = begin; n < offset + len; ++n)
            sum += static_cast<double>(stream[n]) *
                   static_cast<double>(stream[n - 1 - static_cast<size_t>(i)]);
        rhs[static_cast<size_t>(i)] = sum;
        for (int j = 0; j < order; ++j) {
            const int d = i >= j ? i - j : j - i;
            const int later = std::max(i, j);
            // m = n-1-later ranges over [begin-1-later, offset+len-1-later)
            const size_t m_begin = begin - 1 - static_cast<size_t>(later);
            const size_t m_end = offset + len - 1 - static_cast<size_t>(later);
            matrix[static_cast<size_t>(i)][static_cast<size_t>(j)] = lag_sum(d, m_begin, m_end);
        }
    }
    double trace = 0;
    for (int i = 0; i < order; ++i)
        trace += matrix[static_cast<size_t>(i)][static_cast<size_t>(i)];
    const double lambda = trace / static_cast<double>(order) * 1e-7 + 1.0;
    for (int i = 0; i < order; ++i) matrix[static_cast<size_t>(i)][static_cast<size_t>(i)] += lambda;
    return solve_linear(matrix, rhs, coeffs);
}

bool levinson_from_autocorr(std::vector<double> r, int order,
                            std::vector<double>& coeffs);

// Autocorrelation LPC via Levinson-Durbin (FLAC's method), kept as a
// portfolio candidate because it sometimes generalizes better on short
// segments than OLS.
bool autocorr_coefficients(const std::vector<int64_t>& stream, size_t offset, size_t len, int order,
                           std::vector<double>& coeffs) {
    if (len <= static_cast<size_t>(order) + 8) return false;
    std::vector<double> r(static_cast<size_t>(order) + 1, 0.0);
    for (int lag = 0; lag <= order; ++lag) {
        double sum = 0;
        for (size_t n = offset + static_cast<size_t>(lag); n < offset + len; ++n)
            sum += static_cast<double>(stream[n]) *
                   static_cast<double>(stream[n - static_cast<size_t>(lag)]);
        r[static_cast<size_t>(lag)] = sum;
    }
    return levinson_from_autocorr(r, order, coeffs);
}

// Levinson-Durbin recursion from autocorrelation sums r[0..order].
// Shared by the CPU autocorrelation candidate and the GPU-accelerated
// one (accelerator-supplied r); both feed the same exact-size
// selection, so float differences in r can only add a candidate.
bool levinson_from_autocorr(std::vector<double> r, int order,
                            std::vector<double>& coeffs) {
    if (order < 1 || r.size() <= static_cast<size_t>(order) || r[0] <= 0)
        return false;
    r[0] *= 1.0001; // White-noise regularization.
    coeffs.assign(static_cast<size_t>(order), 0.0);
    std::vector<double> prev(static_cast<size_t>(order), 0.0);
    double error = r[0];
    for (int i = 0; i < order; ++i) {
        double acc = r[static_cast<size_t>(i) + 1];
        for (int j = 0; j < i; ++j)
            acc -= prev[static_cast<size_t>(j)] * r[static_cast<size_t>(i - j)];
        const double k = acc / error;
        coeffs[static_cast<size_t>(i)] = k;
        for (int j = 0; j < i; ++j)
            coeffs[static_cast<size_t>(j)] =
                prev[static_cast<size_t>(j)] - k * prev[static_cast<size_t>(i - 1 - j)];
        prev = coeffs;
        error *= (1.0 - k * k);
        if (error <= 0) return false;
    }
    return true;
}

// Quantizes floating coefficients to Q(shift) integers with a magnitude cap
// that keeps decoder accumulation inside int64 for any legal input.
bool quantize_coefficients(const std::vector<double>& coeffs, int shift,
                           std::vector<int32_t>& quantized) {
    quantized.clear();
    int64_t sum_abs = 0;
    for (double c : coeffs) {
        const double scaled = c * static_cast<double>(1 << shift);
        if (!std::isfinite(scaled) || std::fabs(scaled) > (1 << 20)) return false;
        const int32_t q = static_cast<int32_t>(std::llround(scaled));
        quantized.push_back(q);
        sum_abs += q >= 0 ? q : -static_cast<int64_t>(q);
    }
    // L1 norm of the dequantized coefficients must stay <= 64 (and the
    // quantized sum <= 2^22) so int64 prediction accumulation is exact
    // for any legal input, while still admitting the large cancelling
    // coefficients tonal material needs.
    return sum_abs <= (64ll << shift) && sum_abs <= (1 << 22);
}

// ---------------------------------------------------------------------------
// Segment encoding: a binary split tree whose leaves are predictor specs.
// The encoder trials a portfolio of candidates and keeps the smallest
// complete encoding, header bits included (the FlitzZip selection rule).
// ---------------------------------------------------------------------------

constexpr int kNlmsOrders[6] = {8, 16, 32, 64, 128, 256};
constexpr int kNlmsMus[8] = {512, 1024, 2048, 4096, 6144, 8192, 12288, 16384};
constexpr int kSignsigSteps[8] = {2, 4, 8, 16, 32, 64, 128, 256};
// Archival long sign-sign (sign-sign order codes 6/7 = orders
// 512/1024): the step code is reinterpreted -- codes 0-3 are dense
// steps {1,2,4,8} (long filters adapt at smaller steps than the
// classic table's minimum), codes 4-6 are combiner base steps
// {2,4,8}, code 7 is refused. Classic codes 0-5 keep the table
// above, so the extension costs no extra header bits.
constexpr int kLongSignsigDenseSteps[4] = {1, 2, 4, 8};
constexpr int kLongSignsigCombinerSteps[3] = {2, 4, 8};
// Fine NLMS mu grid (2026-12-17, docs/ADAPTATION.md): the classic
// 3-bit mu table's ratio-2 low-end steps leave an intermediate mu
// better than the searched grid optimum on most leaves (whole-leaf
// held-out -0.086% at train-selected mu x0.75). NLMS order code 6
// (previously refused) is an escape: a following u3 classic order
// code (0-5; 6-7 refused) and a u4 fine-mu code into this table,
// which interleaves the classic values with intermediates and adds
// 256 below the classic minimum. 16384 stays classic-only, so the
// union table below is the full encoder search space. The escape
// costs 4 extra header bits per stage; encoders emit it only for
// non-classic mus, admitted per leaf by exact coded size, and
// older decoders refuse escape leaves instead of misdecoding them.
constexpr int kNlmsFineMus[16] = {256,  384,  512,  768,  1024, 1536,
                                  2048, 3072, 4096, 5120, 6144, 7168,
                                  8192, 10240, 12288, 14336};
constexpr int kNlmsAllMus[17] = {256,  384,  512,  768,  1024, 1536,
                                 2048, 3072, 4096, 5120, 6144, 7168,
                                 8192, 10240, 12288, 14336, 16384};

bool nlms_mu_is_classic(int mu) {
    for (int classic : kNlmsMus)
        if (classic == mu) return true;
    return false;
}

// Header bits for one NLMS stage's order+mu fields.
int nlms_stage_header_bits(int mu) {
    return nlms_mu_is_classic(mu) ? 6 : 10;
}

void write_nlms_stage(BitWriter& w, int order, int mu) {
    int order_code = 0;
    while (order_code < 5 && kNlmsOrders[order_code] != order) ++order_code;
    if (nlms_mu_is_classic(mu)) {
        int mu_code = 0;
        while (mu_code < 7 && kNlmsMus[mu_code] != mu) ++mu_code;
        w.write_bits(static_cast<uint64_t>(order_code), 3);
        w.write_bits(static_cast<uint64_t>(mu_code), 3);
    } else {
        int mu_code = 0;
        while (mu_code < 15 && kNlmsFineMus[mu_code] != mu) ++mu_code;
        w.write_bits(6, 3); // Fine-mu escape.
        w.write_bits(static_cast<uint64_t>(order_code), 3);
        w.write_bits(static_cast<uint64_t>(mu_code), 4);
    }
}

void append_writer(BitWriter& dst, const BitWriter& src) {
    if (src.bit_count() == 0) return;
    BitWriter finished = src;
    const std::vector<uint8_t> bytes = finished.finish();
    BitReader reader(bytes.data(), bytes.size());
    size_t remaining = src.bit_count();
    while (remaining > 0) {
        const int chunk = static_cast<int>(std::min<size_t>(remaining, 64));
        dst.write_bits(reader.read_bits(chunk), chunk);
        remaining -= static_cast<size_t>(chunk);
    }
}

// Returns the entropy method, or -1 for constant/verbatim leaves.
int write_leaf(BitWriter& w, const std::vector<int64_t>& stream, size_t offset, size_t len,
                int stream_bits, const PredictorSpec& spec, bool allow_arith,
                const std::vector<int64_t>* reference = nullptr,
                const CrossResiduals* cross = nullptr,
                const EntropyMeta& meta_in = EntropyMeta{},
                int entropy_effort = 0, bool try_bundled = false,
                int* mode_out = nullptr) {
    if (mode_out) *mode_out = -1;
    w.write_bits(static_cast<uint64_t>(spec.kind), 3);
    if (spec.kind == 0) {
        w.write_signed(spec.constant_value, stream_bits);
        return -1;
    }
    if (spec.kind == 1) {
        for (size_t n = offset; n < offset + len; ++n) w.write_signed(stream[n], stream_bits);
        return -1;
    }
    if (spec.kind == 2) {
        w.write_bits(static_cast<uint64_t>(spec.order - 1), 2);
    } else if (spec.kind == 6) {
        w.write_bits(static_cast<uint64_t>(synth_block_code(spec.synth_block)), 2);
        const int fb = synth_freq_bits(spec.synth_block);
        for (const SynthBlock& blk : *spec.synth_blocks) {
            w.write_bit(blk.admitted ? 1 : 0);
            if (!blk.admitted) continue;
            w.write_bits(static_cast<uint64_t>(blk.partials.size() - 1), 4);
            w.write_bits(static_cast<uint64_t>(blk.coef_shift + 6), 5);
            for (const SynthPartial& part : blk.partials) {
                w.write_bits(part.freq_code, fb);
                for (int j = 0; j < 6; ++j)
                    w.write_bits(static_cast<uint64_t>(part.coef[j] + 2048), 12);
            }
        }
        w.write_bits(static_cast<uint64_t>(spec.order), 6);
        if (spec.order > 0) {
            w.write_bits(static_cast<uint64_t>(spec.shift), 5);
            for (int32_t q : spec.coeffs) w.write_se(q);
        }
    } else if (spec.inherit_coeffs) {
        // Kind 3 order-0 escape, form 0: inherit the previous
        // LPC-bearing leaf's order/shift/coefficients (same stream,
        // same frame; docs/FORMAT.md "Coefficient inheritance").
        w.write_bits(0, 6);
        w.write_bits(0, 2);
    } else {
        if (spec.kind == 4 || spec.kind == 7) {
            const int lag_base = spec.kind == 4 ? 16 : kMinTemplateLag;
            w.write_ue(static_cast<uint64_t>(spec.pitch_lag - lag_base));
            w.write_se(spec.pitch_gain_q10);
        }
        w.write_bits(static_cast<uint64_t>(spec.order), 6);
        w.write_bits(static_cast<uint64_t>(spec.shift), 5);
        for (int32_t q : spec.coeffs) w.write_se(q);
        if (spec.kind == 5)
            for (int32_t q : spec.cross_coeffs) w.write_se(q);
    }
    w.write_bit(spec.use_nlms ? 1 : 0);
    if (spec.use_nlms) {
        write_nlms_stage(w, spec.nlms_order, spec.nlms_mu_q14);
        w.write_bit(spec.use_nlms2 ? 1 : 0);
        if (spec.use_nlms2)
            write_nlms_stage(w, spec.nlms2_order, spec.nlms2_mu_q14);
        w.write_bit(spec.use_signsign ? 1 : 0);
        if (spec.use_signsign) {
            int order3_code = 0;
            int step_code = 0;
            if (spec.signsig_order <= 256) {
                while (order3_code < 5 &&
                       kNlmsOrders[order3_code] != spec.signsig_order)
                    ++order3_code;
                while (step_code < 7 &&
                       kSignsigSteps[step_code] != spec.signsig_step)
                    ++step_code;
            } else {
                order3_code = spec.signsig_order == 512 ? 6 : 7;
                if (spec.signsig_mode == 1) {
                    step_code = 4;
                    while (step_code < 6 &&
                           kLongSignsigCombinerSteps[step_code - 4] !=
                               spec.signsig_step)
                        ++step_code;
                } else {
                    while (step_code < 3 &&
                           kLongSignsigDenseSteps[step_code] !=
                               spec.signsig_step)
                        ++step_code;
                }
            }
            w.write_bits(static_cast<uint64_t>(order3_code), 3);
            w.write_bits(static_cast<uint64_t>(step_code), 3);
        }
    }
    const size_t warm = warmup_count(spec, offset, len);
    for (size_t i = 0; i < warm; ++i) w.write_signed(stream[offset + i], stream_bits);
    const std::vector<int64_t>& residuals =
        compute_residuals(stream, offset, len, spec, reference);
    EntropyMeta meta = meta_in;
    meta.pred_kind = spec.kind;
    meta.order = spec.order;
    meta.nlms = spec.use_nlms;
    meta.nlms_order = spec.use_nlms ? spec.nlms_order : 0;
    meta.stage2 = spec.use_nlms && spec.use_nlms2;
    meta.signsign = spec.use_nlms && spec.use_signsign;
    return write_residuals(w, apply_nlms_encode(residuals, spec), allow_arith,
                           cross, offset + warm, meta, entropy_effort,
                           try_bundled, mode_out);
}

// Section graph (B12, encoder only): candidate copy lags per
// 32768-sample target block, from spectral-fingerprint retrieval
// over the whole track plus shift-refined waveform correlation
// screening (build_section_graph below). A candidate lag is a COPY
// op in edit-script terms: consecutive leaves at the same lag are a
// contiguous copy run, a lag change is a jump (DELETE), and an
// ordinary leaf is an INSERT; exact admission per leaf against the
// full stack decides the script, so no op syntax is stored beyond
// the kind-7 lag/gain fields themselves. The graph is search state,
// never stored format state.
struct SectionCandidate {
    int lag = 0;
    double corr = 0.0; // Signed waveform correlation at the lag.
};
struct SectionGraph {
    static constexpr size_t kBlock = 32768;
    std::vector<std::vector<SectionCandidate>> by_block;
    bool empty() const { return by_block.empty(); }
};
// Per-stream section context for one frame encode: everything needed
// to materialize template samples in this stream's coordinates from
// the original PCM (the decoder recomputes them from decoded PCM
// history under the same mode/coefficient/wasted-bits rules).
struct SectionStreamContext {
    const SectionGraph* graph = nullptr;
    const AudioBuffer* audio = nullptr;
    uint64_t frame_abs = 0;
    int mode = 0;
    int32_t generalized_k = 0;
    int wasted = 0;
    int stream_index = 0;
};

struct EffortParams {
    std::vector<int> lpc_orders;
    std::vector<int> lpc_shifts;
    bool try_ols = true;
    bool try_autocorr = true;
    bool try_nlms = false;
    int nlms_max_order = 32;
    int nlms_bases = 1;
    bool try_pitch = false;
    bool try_synth = false; // Effort >= 8: kind 6 MDL synth lane (B2).
    int synth_block = 4096;
    double synth_margin = 0.015;
    uint32_t sample_rate = 44100;
    bool try_template = false; // Effort >= 8: kind 7 bar-template trials.
    // Section-template trials (B12): non-null only for whole-file
    // encodes at effort >= 8 where a section graph was built.
    const SectionStreamContext* section = nullptr;
    bool try_gain_trend = false; // Effort >= 6: B14 gain-trend refits.
    bool dds_search = false; // Effort >= 8: per-segment cascade DDS.
    // Effort 9 extreme DDS: steepest descent over cascade + base
    // predictor dimensions, several distinct starts, terminal
    // segments down to 8192 samples (see encode_segment).
    bool dds_extreme = false;
    // Joint deeper search (effort 9, additive exact trials only):
    // bit0 ungated split exploration, bit1 additive decorrelation
    // modes, bit2 second deeper joint DDS pass, bit3 segment
    // warm-start starts. See docs/CODEC.md "Effort 9 joint DDS".
    // Wave 3 (third, still additive, DDS pass and friends; the
    // baseline and joint passes are untouched, so the search stays
    // a strict superset): bit4 diagonal-CMA population phase +
    // extended neighbourhood in the wave-3 pass, bit5 entropy-aware
    // LPC coefficient coordinate descent, bit6 decorrelation
    // coordinate search (next pre-ranked modes + generalized-k
    // steps around the winner, warm-started), bit7 split
    // exploration ungated down to 8192-sample nodes + entropy-joint
    // (bitplane vs partitioned-Rice) scoring in the wave-3 pass.
    // See docs/CODEC.md "Effort 9 wave-3 joint search".
    int joint_flags = 0;
    int dds_rounds = 6;
    size_t dds_prefix = 16384;
    int dds_starts = 1;
    bool allow_arith = true;
    // Mode-3 entropy trial gating + leaf metadata (stream fields
    // set per stream in encode_frame_plain; depth/spec fields
    // filled in encode_segment/write_leaf).
    int entropy_effort = 0;
    EntropyMeta entropy_meta;
    bool try_c45 = false; // Effort >= 5: bundled C4/C5 exact trial.
    bool try_c8_dp = false; // Effort >= 8: DP segmentation frame trial.
    bool try_inherit = false; // Effort >= 5: coefficient inheritance trial.
    int exact_candidates = 3;
    size_t min_segment = 2048;
    // Added to gate depth to recover actual tree depth (root = 0).
    // Only the GPU dispatch and DDS gates use actual depth: they
    // bound expensive trials per frame, unlike the portfolio gates,
    // which are length-based via segment_gate_depth.
    int depth_offset = 0;
    // Optional GPU search accelerator; null = pure CPU (identical
    // output). Only widens the portfolio; see SearchAccelerator.
    const SearchAccelerator* accelerator = nullptr;
    // Section-history A/B measurement memo (measure_section_history,
    // effort 8 only): segment results from the without-section encode
    // of a frame, reused in the with-section encode at nodes whose
    // search is provably identical in both variants (see
    // SegmentMeasureCache). Null in every production encode.
    struct SegmentMeasureCache* measure_cache = nullptr;
    uint64_t measure_prefix = 0; // Mode/stream identity for cache keys.
};

EffortParams effort_params(int effort) {
    EffortParams p;
    p.entropy_effort = effort;
    if (effort <= 2) {
        p.lpc_orders = {8};
        p.lpc_shifts = {12};
        p.try_ols = false;
        p.exact_candidates = 2;
        p.min_segment = 4096;
    } else if (effort <= 5) {
        p.lpc_orders = {8, 16};
        p.lpc_shifts = {12, 14};
        p.try_nlms = effort >= 5;
        p.exact_candidates = 3;
        p.min_segment = 2048;
    } else if (effort <= 7) {
        // OLS dominates autocorrelation candidates at these efforts on
        // measured material; skipping autocorr saves ~15% encoder time
        // at identical output size. Effort 8-9 keeps both.
        p.try_autocorr = false;
        p.lpc_orders = {8, 12, 16, 24, 32};
        p.lpc_shifts = {12, 14};
        p.try_nlms = true;
        p.nlms_max_order = 256;
        p.nlms_bases = 2;
        p.try_pitch = true;
        p.exact_candidates = 3;
        p.min_segment = 2048;
    } else {
        p.lpc_orders = {8, 12, 16, 24, 32};
        p.lpc_shifts = {12, 14};
        p.try_nlms = true;
        p.nlms_max_order = 256;
        p.nlms_bases = 2;
        p.try_pitch = true;
        p.try_synth = true;
        p.try_template = true;
        p.dds_search = true;
        p.exact_candidates = 4;
        p.min_segment = 1024;
        if (effort >= 9) {
            // Extreme tier: the portfolio itself is effort 8's (so
            // exact trials cannot be crowded out by a wider ladder);
            // all extra search is additive DDS trials.
            p.dds_extreme = true;
            p.dds_rounds = 24;
            p.dds_prefix = 32768;
            p.dds_starts = 4;
            p.joint_flags = 255;
            // Effort 10 keeps the e9 search budget exactly: any
            // budget change (starts, rounds, prefix) feeds a
            // different incumbent into the incumbent-derived later
            // lanes (archival long sign-sign, fine-mu, coefficient
            // descent, split acceptance), so it is not a strict
            // superset and could enlarge a leaf. The e10 budget
            // scaling is the epoch partition trial in encode(),
            // whose e9-uniform candidate is then byte-identical to
            // effort 9 and bounds the result exactly
            // (docs/CODEC.md "Effort 10").
        }
    }
    p.try_gain_trend = effort >= 6;
    p.try_c45 = effort >= 5;
    p.try_c8_dp = effort >= 8;
    p.try_inherit = effort >= 5;
    return p;
}

// Rough coded-size estimate used to rank candidates before exact encoding.
size_t estimate_leaf_bits(const std::vector<int64_t>& stream, size_t offset, size_t len,
                          int stream_bits, const PredictorSpec& spec,
                          const std::vector<int64_t>* reference = nullptr) {
    if (spec.kind == 0) return 3 + static_cast<size_t>(stream_bits);
    if (spec.kind == 1) return 3 + len * static_cast<size_t>(stream_bits);
    size_t header = 3 + 1 + warmup_count(spec, offset, len) * static_cast<size_t>(stream_bits);
    if (spec.kind == 2) header += 2;
    if (spec.kind == 6) {
        header += synth_param_bits(spec.synth_block, *spec.synth_blocks) + 6;
        if (spec.order > 0) {
            header += 5;
            for (int32_t q : spec.coeffs) {
                const uint64_t mag = q >= 0 ? static_cast<uint64_t>(q)
                                            : static_cast<uint64_t>(-(q + 1)) + 1;
                const int mag_bits = std::bit_width(mag);
                header += 3 + 2 * static_cast<size_t>(mag_bits > 0 ? mag_bits - 1 : 0);
            }
        }
    }
    if (spec.kind == 3 || spec.kind == 4 || spec.kind == 5 ||
        spec.kind == 7) {
        header += 6 + 5;
        for (int32_t q : spec.coeffs) {
            const uint64_t mag = q >= 0 ? static_cast<uint64_t>(q)
                                        : static_cast<uint64_t>(-(q + 1)) + 1;
            const int mag_bits = std::bit_width(mag);
            header += 3 + 2 * static_cast<size_t>(mag_bits > 0 ? mag_bits - 1 : 0);
        }
    }
    if (spec.kind == 4 || spec.kind == 7) header += 24;
    if (spec.kind == 5) header += 8 * 12; // Cross coefficients, rough.
    if (spec.use_nlms)
        header += (spec.use_nlms2 ? 12 : 7) + (spec.use_signsign ? 6 : 0) +
                  static_cast<size_t>(nlms_stage_header_bits(spec.nlms_mu_q14) - 6) +
                  (spec.use_nlms2
                       ? static_cast<size_t>(
                             nlms_stage_header_bits(spec.nlms2_mu_q14) - 6)
                       : 0);
    const std::vector<int64_t>& primary =
        compute_residuals(stream, offset, len, spec, reference);
    if (primary.empty()) return header;
    if (spec.use_nlms && primary.size() > 2048) {
        // Rank NLMS variants on a prefix: full-segment NLMS per variant
        // dominates encoder time at large orders. Exact encoding of
        // the top candidates still decides by complete size.
        // Prefix budget inversely proportional to cascade order: large
        // orders dominate estimation time and rank reliably on less.
        const size_t signsig_cost =
            !spec.use_signsign
                ? 0
                : spec.signsig_mode == 1
                      ? static_cast<size_t>(spec.signsig_order) +
                            spec.signsig_order / 4 + spec.signsig_order / 16
                      : static_cast<size_t>(spec.signsig_order);
        const size_t total_order = static_cast<size_t>(spec.nlms_order) +
                                   (spec.use_nlms2 ? spec.nlms2_order : 0) +
                                   signsig_cost;
        size_t prefix_len = 2097152 / std::max<size_t>(total_order, 1);
        prefix_len = std::max<size_t>(4096, std::min<size_t>(8192, prefix_len));
        if (primary.size() <= prefix_len) {
            const std::vector<int64_t> residuals = apply_nlms_encode(primary, spec);
            int rice_k = 0;
            return header + 6 + best_rice_bits(residuals, rice_k);
        }
        const std::vector<int64_t> prefix(primary.begin(),
                                          primary.begin() + prefix_len);
        const std::vector<int64_t> coded = apply_nlms_encode(prefix, spec);
        int rice_k = 0;
        const size_t prefix_bits = best_rice_bits(coded, rice_k);
        return header + 6 + prefix_bits * primary.size() / prefix.size();
    }
    const std::vector<int64_t> residuals = apply_nlms_encode(primary, spec);
    int rice_k = 0;
    return header + 6 + best_rice_bits(residuals, rice_k);
}

// Pitch lag search by normalized autocorrelation. Coarse pass over a
// subsampled segment, then full-resolution refinement around the winner.
// Encoder-only; the chosen lag is stored in the bitstream.
bool find_pitch(const std::vector<int64_t>& stream, size_t offset, size_t len, int& lag_out,
                int32_t& gain_q10_out) {
    if (len < 512) return false;
    const int max_lag = static_cast<int>(std::min<size_t>(2048, len / 2));
    auto correlation = [&](int lag, size_t stride) {
        double num = 0, den_a = 0, den_b = 0;
        for (size_t n = offset + static_cast<size_t>(lag); n < offset + len; n += stride) {
            const double a = static_cast<double>(stream[n]);
            const double b = static_cast<double>(stream[n - static_cast<size_t>(lag)]);
            num += a * b;
            den_a += a * a;
            den_b += b * b;
        }
        if (den_a <= 0 || den_b <= 0) return -1.0;
        return num / std::sqrt(den_a * den_b);
    };
    int best_lag = 0;
    double best_corr = 0.5; // Require a genuinely periodic segment.
    for (int lag = 20; lag <= max_lag; ++lag) {
        const double c = correlation(lag, 4);
        if (c > best_corr) {
            best_corr = c;
            best_lag = lag;
        }
    }
    if (best_lag == 0) return false;
    for (int lag = std::max(20, best_lag - 4); lag <= std::min(max_lag, best_lag + 4); ++lag) {
        const double c = correlation(lag, 1);
        if (c > best_corr) {
            best_corr = c;
            best_lag = lag;
        }
    }
    double num = 0, den = 0;
    for (size_t n = offset + static_cast<size_t>(best_lag); n < offset + len; ++n) {
        num += static_cast<double>(stream[n]) *
               static_cast<double>(stream[n - static_cast<size_t>(best_lag)]);
        const double b = static_cast<double>(stream[n - static_cast<size_t>(best_lag)]);
        den += b * b;
    }
    if (den <= 0) return false;
    const double gain = std::max(-1.5, std::min(1.5, num / den));
    lag_out = best_lag;
    gain_q10_out = static_cast<int32_t>(std::llround(gain * 1024.0));
    return true;
}

// Joint OLS for kind 5: own history (order taps) + reference cross taps
// (8, lags 0..7). Normal equations built directly; only trialled at
// gate depth <= 1 (segment length >= 8192), so the O(n * p^2) cost
// is bounded per sample.
bool joint_ols_coefficients(const std::vector<int64_t>& stream,
                            const std::vector<int64_t>& reference, size_t offset,
                            size_t len, int order, std::vector<double>& coeffs) {
    const int cross = 8;
    const int p = order + cross;
    const size_t begin = std::max(offset, static_cast<size_t>(order));
    if (begin + 64 >= offset + len) return false;
    std::vector<std::vector<double>> gram(static_cast<size_t>(p),
                                          std::vector<double>(static_cast<size_t>(p), 0.0));
    std::vector<double> rhs(static_cast<size_t>(p), 0.0);
    std::vector<double> feat(static_cast<size_t>(p));
    for (size_t n = begin; n < offset + len; ++n) {
        for (int i = 0; i < order; ++i)
            feat[static_cast<size_t>(i)] =
                static_cast<double>(stream[n - 1 - static_cast<size_t>(i)]);
        for (int i = 0; i < cross; ++i)
            feat[static_cast<size_t>(order + i)] =
                n >= static_cast<size_t>(i)
                    ? static_cast<double>(reference[n - static_cast<size_t>(i)])
                    : 0.0;
        const double y = static_cast<double>(stream[n]);
        for (int i = 0; i < p; ++i) {
            rhs[static_cast<size_t>(i)] += feat[static_cast<size_t>(i)] * y;
            for (int j = i; j < p; ++j)
                gram[static_cast<size_t>(i)][static_cast<size_t>(j)] +=
                    feat[static_cast<size_t>(i)] * feat[static_cast<size_t>(j)];
        }
    }
    double trace = 0;
    for (int i = 0; i < p; ++i) {
        trace += gram[static_cast<size_t>(i)][static_cast<size_t>(i)];
        for (int j = i + 1; j < p; ++j)
            gram[static_cast<size_t>(j)][static_cast<size_t>(i)] =
                gram[static_cast<size_t>(i)][static_cast<size_t>(j)];
    }
    const double lambda = trace / p * 1e-7 + 1.0;
    for (int i = 0; i < p; ++i) gram[static_cast<size_t>(i)][static_cast<size_t>(i)] += lambda;
    return solve_linear(gram, rhs, coeffs);
}

// ---- Kind 6 encoder search (float; decoder never reproduces this) ----
// Greedy spectral-peak matching pursuit with quadratic-envelope partials,
// phase-slope frequency refinement, then exact integer-model screening:
// a sub-block program is admitted only when LPC-16 + optimal-Rice bits
// of the exact model residual plus every charged parameter bit beat the
// same screening of the raw block by a margin. The leaf itself is then
// admitted only by exact coded size against the whole portfolio, so
// screening errors can only cost encoder time, never bytes.

void synth_fft(std::vector<std::complex<double>>& a, bool inverse) {
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    const double pi = 3.14159265358979323846;
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = 2 * pi / static_cast<double>(len) *
                           (inverse ? 1.0 : -1.0);
        const std::complex<double> wlen(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) {
            std::complex<double> w(1.0, 0.0);
            for (size_t j = 0; j < len / 2; ++j) {
                const std::complex<double> u = a[i + j];
                const std::complex<double> v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
    if (inverse)
        for (auto& v : a) v /= static_cast<double>(n);
}

struct SynthFitResult {
    SynthBlock block;
    double base_bits = 0;
    double screen_bits = 0;
};

double synth_screen_bits(const std::vector<int64_t>& x) {
    const int order = 16;
    if (x.size() <= static_cast<size_t>(order) + 16) return 1e18;
    std::vector<double> coeffs;
    if (!ols_coefficients(x, 0, x.size(), order, coeffs)) return 1e18;
    std::vector<int64_t> resid;
    resid.reserve(x.size() - order);
    for (size_t n = order; n < x.size(); ++n) {
        double pred = 0;
        for (int i = 0; i < order; ++i)
            pred += coeffs[static_cast<size_t>(i)] *
                    static_cast<double>(x[n - 1 - static_cast<size_t>(i)]);
        resid.push_back(x[n] - static_cast<int64_t>(std::llround(pred)));
    }
    int k = 0;
    return static_cast<double>(best_rice_bits(resid, k));
}

SynthFitResult synth_fit_block(const int64_t* x_ptr, size_t len_b, int block,
                               uint32_t sample_rate, double margin) {
    SynthFitResult result;
    const size_t n = len_b;
    std::vector<int64_t> x(x_ptr, x_ptr + n);
    result.base_bits = synth_screen_bits(x);
    result.screen_bits = result.base_bits;
    double energy = 0;
    for (int64_t v : x) energy += static_cast<double>(v) * v;
    if (energy <= 0 || n != static_cast<size_t>(block)) return result;

    const double pi = 3.14159265358979323846;
    std::vector<double> u(n), u2(n);
    for (size_t i = 0; i < n; ++i) {
        u[i] = n > 1 ? (2.0 * static_cast<double>(i) -
                        static_cast<double>(n - 1)) /
                           static_cast<double>(n - 1)
                     : 0.0;
        u2[i] = u[i] * u[i];
    }
    std::vector<std::vector<double>> cols;
    std::vector<uint32_t> codes;
    auto add_partial = [&](uint32_t code) {
        const double omega = 2 * pi * static_cast<double>(code) /
                             (static_cast<double>(block) * 128.0);
        std::vector<double> base_c(n), base_s(n);
        for (size_t i = 0; i < n; ++i) {
            base_c[i] = std::cos(omega * static_cast<double>(i));
            base_s[i] = std::sin(omega * static_cast<double>(i));
        }
        for (int j = 0; j < 3; ++j) {
            std::vector<double> col_c(n), col_s(n);
            for (size_t i = 0; i < n; ++i) {
                const double env = j == 0 ? 1.0 : j == 1 ? u[i] : u2[i];
                col_c[i] = env * base_c[i];
                col_s[i] = env * base_s[i];
            }
            cols.push_back(std::move(col_c));
            cols.push_back(std::move(col_s));
        }
        const size_t base = cols.size() - 6;
        std::vector<std::vector<double>> six(6);
        six[0] = std::move(cols[base]);
        six[1] = std::move(cols[base + 2]);
        six[2] = std::move(cols[base + 4]);
        six[3] = std::move(cols[base + 1]);
        six[4] = std::move(cols[base + 3]);
        six[5] = std::move(cols[base + 5]);
        for (int j = 0; j < 6; ++j) cols[base + j] = std::move(six[j]);
        codes.push_back(code);
    };
    auto solve_ls = [&](const std::vector<std::vector<double>>& use_cols,
                        std::vector<double>& coef,
                        std::vector<double>& resid) {
        const size_t p = use_cols.size();
        std::vector<std::vector<double>> gram(p, std::vector<double>(p, 0.0));
        std::vector<double> rhs(p, 0.0);
        for (size_t a = 0; a < p; ++a) {
            double r = 0;
            for (size_t i = 0; i < n; ++i)
                r += use_cols[a][i] * static_cast<double>(x[i]);
            rhs[a] = r;
            for (size_t b = a; b < p; ++b) {
                double g = 0;
                for (size_t i = 0; i < n; ++i) g += use_cols[a][i] * use_cols[b][i];
                gram[a][b] = g;
                gram[b][a] = g;
            }
        }
        double trace = 0;
        for (size_t a = 0; a < p; ++a) trace += gram[a][a];
        for (size_t a = 0; a < p; ++a)
            gram[a][a] += trace / static_cast<double>(p) * 1e-9 + 1e-9;
        if (!solve_linear(gram, rhs, coef)) return false;
        resid.assign(n, 0.0);
        for (size_t i = 0; i < n; ++i) {
            double model = 0;
            for (size_t a = 0; a < p; ++a) model += coef[a] * use_cols[a][i];
            resid[i] = static_cast<double>(x[i]) - model;
        }
        return true;
    };
    auto evaluate = [&](const std::vector<uint32_t>& use_codes,
                        const std::vector<double>& coef, SynthBlock& out) {
        double max_abs = 0;
        for (double c : coef) max_abs = std::max(max_abs, std::fabs(c));
        int shift0 = 0;
        if (max_abs > 0)
            shift0 = static_cast<int>(std::ceil(std::log2(max_abs / 2047.0)));
        double best = 1e18;
        for (int shift : {shift0, shift0 - 1}) {
            if (shift < -6 || shift > 24) continue;
            SynthBlock blk;
            blk.admitted = true;
            blk.coef_shift = shift;
            const double scale = std::ldexp(1.0, -shift);
            for (size_t pi2 = 0; pi2 < use_codes.size(); ++pi2) {
                SynthPartial part;
                part.freq_code = use_codes[pi2];
                for (int j = 0; j < 6; ++j) {
                    const double q = std::round(
                        coef[pi2 * 6 + static_cast<size_t>(j)] * scale);
                    part.coef[j] = static_cast<int32_t>(
                        std::max(-2048.0, std::min(2047.0, q)));
                }
                blk.partials.push_back(part);
            }
            std::vector<int64_t> model(n, 0);
            synth_model_block(blk, block, n, model.data());
            std::vector<int64_t> e(n);
            for (size_t i = 0; i < n; ++i) e[i] = x[i] - model[i];
            const double bits = synth_screen_bits(e) +
                                static_cast<double>(synth_param_bits(
                                    block, std::vector<SynthBlock>{blk})) -
                                2.0;
            if (bits < best) {
                best = bits;
                out = blk;
            }
        }
        return best;
    };

    const double sr = sample_rate ? static_cast<double>(sample_rate) : 44100.0;
    const size_t bin_min = static_cast<size_t>(
        std::max(1.0, std::ceil(30.0 * static_cast<double>(n) / sr)));
    const size_t bin_max = static_cast<size_t>(std::min(
        static_cast<double>(n / 2 - 1),
        std::floor(std::min(18000.0, 0.45 * sr) * static_cast<double>(n) / sr)));
    if (bin_max <= bin_min) return result;

    std::vector<double> resid(n);
    for (size_t i = 0; i < n; ++i) resid[i] = static_cast<double>(x[i]);
    SynthBlock best_block;
    double best_bits = 1e18;
    std::vector<uint32_t> best_codes;
    const int k_max = 12;
    for (int k = 1; k <= k_max; ++k) {
        std::vector<std::complex<double>> spec(n);
        for (size_t i = 0; i < n; ++i) {
            const double hann =
                0.5 - 0.5 * std::cos(2 * pi * static_cast<double>(i) /
                                     static_cast<double>(n - 1));
            spec[i] = resid[i] * hann;
        }
        synth_fft(spec, false);
        size_t peak = bin_min;
        double peak_mag = -1;
        for (size_t b = bin_min; b <= bin_max; ++b) {
            bool excluded = false;
            for (uint32_t code : codes) {
                const long taken = std::lround(static_cast<double>(code) / 128.0);
                if (std::labs(static_cast<long>(b) - taken) <= 2) excluded = true;
            }
            if (excluded) continue;
            const double mag = std::abs(spec[b]);
            if (mag > peak_mag) {
                peak_mag = mag;
                peak = b;
            }
        }
        if (peak_mag <= 0) break;
        double delta = 0;
        if (peak > 0 && peak + 1 < n / 2) {
            const double a = std::log(std::abs(spec[peak - 1]) + 1e-12);
            const double b0 = std::log(std::abs(spec[peak]) + 1e-12);
            const double c = std::log(std::abs(spec[peak + 1]) + 1e-12);
            const double denom = a - 2 * b0 + c;
            if (denom != 0)
                delta = std::max(-0.5, std::min(0.5, 0.5 * (a - c) / denom));
        }
        const uint32_t code = static_cast<uint32_t>(std::max(
            1.0, std::min(static_cast<double>(block * 64 - 1),
                          std::round((static_cast<double>(peak) + delta) * 128.0))));
        bool duplicate = false;
        for (uint32_t existing : codes)
            if (existing == code) duplicate = true;
        if (duplicate) break;
        add_partial(code);
        std::vector<double> coef;
        if (!solve_ls(cols, coef, resid)) break;
        if (k == 4 || k == 6 || k == 8 || k == 10 || k == 12) {
            SynthBlock cand;
            const double bits = evaluate(codes, coef, cand);
            if (bits < best_bits) {
                best_bits = bits;
                best_block = cand;
                best_codes = codes;
            }
        }
    }
    if (best_codes.empty()) return result;

    // Phase-slope refinement (accepted only when screening improves).
    {
        cols.clear();
        codes.clear();
        for (uint32_t code : best_codes) add_partial(code);
        std::vector<std::vector<double>> use_cols = cols;
        std::vector<double> coef;
        std::vector<double> fit_resid;
        if (solve_ls(use_cols, coef, fit_resid)) {
            std::vector<uint32_t> refined = best_codes;
            for (size_t pi2 = 0; pi2 < best_codes.size(); ++pi2) {
                std::vector<std::complex<double>> spec(n);
                for (size_t i = 0; i < n; ++i) {
                    double contrib = 0;
                    for (int j = 0; j < 6; ++j)
                        contrib += coef[pi2 * 6 + static_cast<size_t>(j)] *
                                   use_cols[pi2 * 6 + static_cast<size_t>(j)][i];
                    spec[i] = fit_resid[i] + contrib;
                }
                synth_fft(spec, false);
                const double bin_f = static_cast<double>(best_codes[pi2]) / 128.0;
                for (size_t b = 0; b < n; ++b) {
                    const double dist = std::fabs(static_cast<double>(b) - bin_f);
                    const double mask =
                        dist < 4 ? 0.5 + 0.5 * std::cos(pi * dist / 4) : 0.0;
                    spec[b] *= 2 * mask;
                }
                synth_fft(spec, true);
                const double omega = 2 * pi * static_cast<double>(best_codes[pi2]) /
                                     (static_cast<double>(block) * 128.0);
                double sw = 0, st = 0, sp = 0, stt = 0, stp = 0;
                double prev_phase = 0, unwrapped = 0;
                const size_t lo = n / 10, hi = n - n / 10;
                for (size_t i = 0; i < n; ++i) {
                    const std::complex<double> z =
                        spec[i] * std::complex<double>(
                                      std::cos(-omega * static_cast<double>(i)),
                                      std::sin(-omega * static_cast<double>(i)));
                    const double phase = std::arg(z);
                    if (i == 0) {
                        unwrapped = phase;
                    } else {
                        double d = phase - prev_phase;
                        while (d > pi) d -= 2 * pi;
                        while (d < -pi) d += 2 * pi;
                        unwrapped += d;
                    }
                    prev_phase = phase;
                    if (i < lo || i >= hi) continue;
                    const double w = std::norm(spec[i]);
                    const double t = static_cast<double>(i);
                    sw += w;
                    st += w * t;
                    sp += w * unwrapped;
                    stt += w * t * t;
                    stp += w * t * unwrapped;
                }
                if (sw <= 0) continue;
                const double denom = sw * stt - st * st;
                if (denom <= 0) continue;
                const double slope = (sw * stp - st * sp) / denom;
                double d_bin = slope / (2 * pi) * static_cast<double>(n);
                d_bin = std::max(-0.8, std::min(0.8, d_bin));
                const long new_code = std::lround(
                    static_cast<double>(best_codes[pi2]) + d_bin * 128.0);
                if (new_code >= 1 && new_code < block * 64)
                    refined[pi2] = static_cast<uint32_t>(new_code);
            }
            bool distinct = true;
            for (size_t a = 0; a < refined.size(); ++a)
                for (size_t b = a + 1; b < refined.size(); ++b)
                    if (refined[a] == refined[b]) distinct = false;
            if (distinct && refined != best_codes) {
                cols.clear();
                codes.clear();
                for (uint32_t code : refined) add_partial(code);
                std::vector<double> coef2;
                std::vector<double> resid2;
                if (solve_ls(cols, coef2, resid2)) {
                    SynthBlock cand;
                    const double bits = evaluate(refined, coef2, cand);
                    if (bits < best_bits) {
                        best_bits = bits;
                        best_block = cand;
                        best_codes = refined;
                    }
                }
            }
        }
    }

    result.screen_bits = best_bits;
    if (best_bits < result.base_bits * (1.0 - margin))
        result.block = best_block;
    return result;
}

SynthFitResult synth_fit_cached(const int64_t* x, size_t len_b, int block,
                                uint32_t sample_rate, double margin) {
    uint64_t hash = 1469598103934665603ull;
    auto mix = [&](uint64_t v) {
        hash ^= v;
        hash *= 1099511628211ull;
    };
    mix(static_cast<uint64_t>(block));
    mix(sample_rate);
    mix(static_cast<uint64_t>(margin * 100000.0));
    for (size_t i = 0; i < len_b; ++i)
        mix(static_cast<uint64_t>(x[i]) + 0x9e3779b97f4a7c15ull);
    thread_local std::unordered_map<uint64_t, SynthFitResult> cache;
    const auto it = cache.find(hash);
    if (it != cache.end()) return it->second;
    SynthFitResult fit = synth_fit_block(x, len_b, block, sample_rate, margin);
    if (cache.size() > 16384) cache.clear();
    cache.emplace(hash, fit);
    return fit;
}

std::vector<PredictorSpec> candidate_specs(const std::vector<int64_t>& stream, size_t offset,
                                           size_t len, const EffortParams& params, int depth,
                                           const std::vector<int64_t>* reference = nullptr,
                                           int stream_bits = 16) {
    std::vector<PredictorSpec> specs;
    bool all_equal = true;
    for (size_t n = offset + 1; n < offset + len; ++n)
        if (stream[n] != stream[offset]) { all_equal = false; break; }
    if (all_equal && len > 0) {
        PredictorSpec s;
        s.kind = 0;
        s.constant_value = stream[offset];
        specs.push_back(s);
    }
    {
        PredictorSpec s;
        s.kind = 1;
        specs.push_back(s);
    }
    for (int order = 1; order <= 4; ++order) {
        PredictorSpec s;
        s.kind = 2;
        s.order = order;
        specs.push_back(s);
    }
    // GPU autocorrelation (optional accelerator): one dispatch per
    // shallow, large segment; Levinson on the GPU sums adds one extra
    // candidate per LPC order. Empty result (no device / failure)
    // leaves the CPU portfolio untouched.
    std::vector<double> gpu_autocorr;
    if (params.accelerator && depth + params.depth_offset <= 1 && len >= 4096)
        gpu_autocorr = params.accelerator->autocorrelation(
            stream.data() + offset, len, 32);
    for (int order : params.lpc_orders) {
        if (len <= static_cast<size_t>(order) + 16) continue;
        std::vector<std::pair<int, std::vector<double>>> coeff_sets;
        std::vector<double> coeffs;
        if (params.try_ols && ols_coefficients(stream, offset, len, order, coeffs))
            coeff_sets.emplace_back(1, coeffs);
        if (params.try_autocorr && autocorr_coefficients(stream, offset, len, order, coeffs))
            coeff_sets.emplace_back(2, coeffs);
        for (const auto& [source, set] : coeff_sets) {
            for (int shift : params.lpc_shifts) {
                PredictorSpec s;
                s.kind = 3;
                s.order = order;
                s.shift = shift;
                s.lpc_source = source;
                if (!quantize_coefficients(set, shift, s.coeffs)) continue;
                specs.push_back(s);
            }
        }
        // Accelerator-derived set, deduplicated against the CPU specs
        // above so an identical candidate cannot crowd exact trials.
        std::vector<double> gpu_coeffs;
        if (!gpu_autocorr.empty() &&
            levinson_from_autocorr(gpu_autocorr, order, gpu_coeffs)) {
            for (int shift : params.lpc_shifts) {
                PredictorSpec s;
                s.kind = 3;
                s.order = order;
                s.shift = shift;
                s.lpc_source = 3;
                if (!quantize_coefficients(gpu_coeffs, shift, s.coeffs)) continue;
                bool duplicate = false;
                for (const PredictorSpec& existing : specs)
                    if (existing.kind == 3 && existing.order == order &&
                        existing.shift == shift && existing.coeffs == s.coeffs)
                        duplicate = true;
                if (!duplicate) specs.push_back(s);
            }
        }
    }
    if (reference && params.try_pitch && depth <= 1) {
        // Cross-channel FIR candidates (effort >= 6 via try_pitch gate):
        // measured gain is on electronic/ambient material, small on
        // classical; exact-size selection decides per segment.
        for (int order : {12, 16}) {
            if (len <= static_cast<size_t>(order) + 64) continue;
            std::vector<double> coeffs;
            if (!joint_ols_coefficients(stream, *reference, offset, len, order, coeffs))
                continue;
            PredictorSpec s;
            s.kind = 5;
            s.order = order;
            s.shift = 14;
            s.lpc_source = 1;
            std::vector<double> own(coeffs.begin(), coeffs.begin() + order);
            std::vector<double> cross(coeffs.begin() + order, coeffs.end());
            if (!quantize_coefficients(own, s.shift, s.coeffs)) continue;
            if (!quantize_coefficients(cross, s.shift, s.cross_coeffs)) continue;
            // Decoder validates own+cross combined L1; each part passing
            // separately is not sufficient (Monplaisir live excerpt,
            // 2026-12-14: encode produced a file its own verifier
            // rejected).
            int64_t combined = 0;
            for (int32_t q : s.coeffs) combined += q >= 0 ? q : -static_cast<int64_t>(q);
            for (int32_t q : s.cross_coeffs)
                combined += q >= 0 ? q : -static_cast<int64_t>(q);
            if (combined > (64ll << s.shift) || combined > (1 << 22)) continue;
            specs.push_back(s);
        }
    }
    if (params.try_pitch && depth <= 1) {
        int lag = 0;
        int32_t gain = 0;
        if (find_pitch(stream, offset, len, lag, gain)) {
            // Build the pitch-residual stream only over the segment
            // plus the OLS history before it (16 taps), not the whole
            // frame: pitch candidates are now offered at every
            // segment of length >= 8192 inside a long frame, and a
            // whole-frame vector per node would dominate encode time.
            // Values and summation order are identical to building
            // the full-frame stream, so coefficients are unchanged.
            const size_t history = 16;
            const size_t base = offset > history ? offset - history : 0;
            std::vector<int64_t> e(offset + len - base, 0);
            for (size_t n = base; n < offset + len; ++n) {
                if (n < static_cast<size_t>(lag)) continue;
                e[n - base] =
                    stream[n] - floor_div_pow2(static_cast<int64_t>(gain) *
                                                       stream[n - static_cast<size_t>(lag)] +
                                                   512,
                                               10);
            }
            for (int order : {8, 16}) {
                std::vector<double> coeffs;
                if (!ols_coefficients(e, offset - base, len, order, coeffs)) continue;
                PredictorSpec s;
                s.kind = 4;
                s.order = order;
                s.shift = 13;
                s.lpc_source = 1;
                s.pitch_lag = lag;
                s.pitch_gain_q10 = gain;
                if (!quantize_coefficients(coeffs, s.shift, s.coeffs)) continue;
                specs.push_back(s);
            }
        }
    }
    if (params.try_synth && len >= 8192) {
        const int block = params.synth_block;
        const size_t b = static_cast<size_t>(block);
        auto blocks = std::make_shared<std::vector<SynthBlock>>();
        size_t admitted = 0;
        for (size_t start = 0; start < len; start += b) {
            const size_t len_b = std::min(b, len - start);
            SynthBlock blk;
            if (len_b == b) {
                SynthFitResult fit = synth_fit_cached(
                    stream.data() + offset + start, len_b, block,
                    params.sample_rate, params.synth_margin);
                blk = fit.block;
            }
            if (blk.admitted) ++admitted;
            blocks->push_back(std::move(blk));
        }
        if (admitted > 0) {
            const std::vector<int64_t> model =
                synth_model_segment(block, *blocks, len);
            std::vector<int64_t> e(len);
            const int64_t e_limit = 1ll << std::min(stream_bits + 1, 40);
            bool e_ok = true;
            for (size_t i = 0; i < len; ++i) {
                e[i] = stream[offset + i] - model[i];
                if (e[i] > e_limit || e[i] < -e_limit) e_ok = false;
            }
            if (e_ok) {
                auto make_spec = [&](int order) {
                    PredictorSpec s;
                    s.kind = 6;
                    s.synth_block = block;
                    s.synth_blocks = blocks;
                    s.order = order;
                    if (order > 0) {
                        s.shift = 14;
                        s.lpc_source = 1;
                        std::vector<double> coeffs;
                        if (!ols_coefficients(e, 0, len, order, coeffs) ||
                            !quantize_coefficients(coeffs, s.shift, s.coeffs))
                            return PredictorSpec{};
                    }
                    return s;
                };
                auto add_cascade = [](PredictorSpec s) {
                    s.use_nlms = true;
                    s.nlms_order = 128;
                    s.nlms_mu_q14 = 1024;
                    s.use_nlms2 = true;
                    s.nlms2_order = 32;
                    s.nlms2_mu_q14 = 2048;
                    s.use_signsign = true;
                    s.signsig_order = 256;
                    s.signsig_step = 8;
                    return s;
                };
                PredictorSpec plain = make_spec(16);
                if (plain.kind == 6) {
                    specs.push_back(plain);
                    specs.push_back(add_cascade(plain));
                }
                specs.push_back(add_cascade(make_spec(0)));
            }
        }
    }
    return specs;
}

struct SegmentResult {
    BitWriter writer;
    // Chosen leaves only; empty unless a residual dump was requested.
    std::vector<ResidualDumpRecord> records;
    // Winning leaf spec (largest leaf of a split), for warm-starting
    // the next segment's DDS. Encoder-only; never serialized.
    PredictorSpec winning_spec;
    bool has_winning_spec = false;
    size_t winning_len = 0;
    // Last LPC-bearing leaf spec in decode order (coefficient
    // inheritance state for the following segment).
    PredictorSpec last_lpc_spec;
    bool has_last_lpc = false;
    // A winning leaf references PCM history before its frame, so the
    // file header must carry the section-history flag.
    bool used_section_history = false;
};

// Memo for measure_section_history (effort 8 only, where segment
// warm-starts and the effort-9 joint/DDS-extreme paths are inactive,
// so a segment result depends only on stream, offset, length,
// reference stream, cross-residual buckets and the previous
// LPC-bearing leaf's coefficients, which the coefficient-
// inheritance trial reads; the cache key carries those coefficients
// and the key prefix carries the decode order, so swapped-order
// results (cross/reference taken from the other stream) never alias
// plain-order ones). The without-section
// encode of a frame populates it; the with-section encode reuses a
// node when its search cannot differ between variants: either the
// node is shorter than the 32768-sample section block (no section
// lag trial, which needs len >= 32768, and no candidate-forced split
// exploration, which needs len > 32768), or no gated section
// candidate lies in the node's range (no lag trial at the node or
// below it, no forced split). For the second stereo stream the
// cross-residual buckets over the node must also match the
// without-section encode, since stream 0's chosen residuals feed
// stream 1's entropy contexts. Reuse is therefore exact, not an
// approximation: the reused bytes are what the with-section search
// would have produced at that node.
struct SegmentMeasureCache {
    uint64_t frame_abs = 0;
    std::vector<char> gated_block; // By absolute 32768-sample block.
    bool reuse_phase = false;      // False: populate. True: reuse.
    // Key: (prefix, offset, len, prev order, prev shift, prev
    // coeffs); prev order -1 = no previous LPC-bearing leaf.
    std::map<std::tuple<uint64_t, size_t, size_t, int, int,
                        std::vector<int32_t>>,
             SegmentResult>
        entries;
    std::map<uint64_t, CrossResiduals> first_cross; // By prefix.

    bool eligible(size_t offset, size_t len,
                  const CrossResiduals* cross, uint64_t prefix) const {
        if (len >= SectionGraph::kBlock) {
            const size_t first = static_cast<size_t>(
                (frame_abs + offset) / SectionGraph::kBlock);
            const size_t last = static_cast<size_t>(
                (frame_abs + offset + len - 1) / SectionGraph::kBlock);
            for (size_t b = first; b <= last; ++b)
                if (b < gated_block.size() && gated_block[b])
                    return false;
        }
        if (reuse_phase && cross) {
            const auto it = first_cross.find(prefix);
            if (it == first_cross.end()) return false;
            const CrossResiduals& first = it->second;
            if (first.z.size() != cross->z.size()) return false;
            for (size_t i = offset; i < offset + len && i < cross->z.size();
                 ++i)
                if (first.known[i] != cross->known[i] ||
                    first.z[i] != cross->z[i])
                    return false;
        }
        return true;
    }
};

// Per-segment DDS meta-parameter search (gap 2, effort >= 8):
// coordinate descent over the cascade meta-parameters (NLMS order/mu,
// second-stage order/mu/on-off, sign-sign order/step/on-off) starting
// from the best portfolio variant. Each trial is scored by exact
// bitplane-coded size on a segment prefix, plus the leaf header bits;
// the winner then gets its own exact full-segment trial in
// encode_segment, so DDS can only add a candidate, never crowd one
// out. Encoder-only; the chosen parameters are ordinary format
// fields, decoding is unchanged.
//
// Effort 9 (dds_extreme) widens the same search: steepest descent,
// more rounds, a longer scoring prefix scaled to the full segment,
// paired cascade moves when single moves stall, and base-predictor
// dimensions -- LPC order/shift/coefficient source (OLS vs
// autocorrelation), fixed<->LPC and pitch/cross->LPC conversion,
// pitch lag/gain steps. Base coefficients for a moved dimension are
// refit on the full segment (cached per dimension tuple); primary
// residuals for the scoring prefix are cached per base, and
// evaluations are cached per complete spec, so repeated neighbours
// across rounds are free.
PredictorSpec dds_refine_cascade(const std::vector<int64_t>& stream, size_t offset,
                                 size_t len, const PredictorSpec& start,
                                 const std::vector<int64_t>* reference,
                                 const EffortParams& params, int stream_bits,
                                 const CrossResiduals* cross_residuals = nullptr,
                                 bool joint = false, bool wave3 = false) {
    const bool extreme = params.dds_extreme;
    // The wave-3 pass is a third pass after the baseline and joint
    // passes, starting from their incumbent; it inherits the joint
    // settings and adds its own neighbourhood/scoring/population
    // phase, so it can only add exact-trialled candidates.
    joint = joint || wave3;
    // Effort 8 scored the first dds_prefix residuals; adding the
    // start spec's warm-up keeps that prefix (and therefore effort
    // 8's choices) unchanged. Effort 9 scores a fixed sample window
    // so base moves with different warm-ups stay comparable. The
    // wave-3 pass scores up to 131072 samples: on long archival
    // leaves the 65536 prefix is half the leaf, and prefix-scaled
    // acceptance can reject moves that win on the full segment.
    const size_t prefix_samples = std::min(
        len, (wave3 ? std::max<size_t>(params.dds_prefix, 131072)
                    : joint ? std::max<size_t>(params.dds_prefix, 65536)
                            : params.dds_prefix) +
                 (extreme ? 0 : warmup_count(start, offset, len)));
    if (prefix_samples < 4096) return start;

    auto ue_bits = [](uint64_t value) {
        return static_cast<size_t>(2 * (std::bit_width(value + 1) - 1) + 1);
    };
    auto se_bits = [&](int64_t value) {
        const uint64_t mapped = value <= 0
                                    ? static_cast<uint64_t>(-value) * 2
                                    : static_cast<uint64_t>(value) * 2 - 1;
        return ue_bits(mapped);
    };
    auto header_bits = [&](const PredictorSpec& s) {
        size_t bits = 3; // Predictor kind.
        if (s.kind == 2) {
            bits += 2;
        } else if (s.kind >= 3) {
            if (s.kind == 4 || s.kind == 7) {
                const int lag_base = s.kind == 4 ? 16 : kMinTemplateLag;
                bits += ue_bits(
                    static_cast<uint64_t>(s.pitch_lag - lag_base));
                bits += se_bits(s.pitch_gain_q10);
            }
            if (s.inherit_coeffs) {
                bits += 6 + 2; // Order-0 escape + form.
            } else {
                bits += 6 + 5; // Order + shift.
                for (int32_t q : s.coeffs) bits += se_bits(q);
            }
            for (int32_t q : s.cross_coeffs) bits += se_bits(q);
        }
        bits += 1; // use_nlms.
        if (s.use_nlms) {
            bits += static_cast<size_t>(nlms_stage_header_bits(s.nlms_mu_q14));
            bits += s.use_nlms2
                        ? 1 + static_cast<size_t>(
                                  nlms_stage_header_bits(s.nlms2_mu_q14))
                        : 1;
            bits += s.use_signsign ? 1 + 3 + 3 : 1;
        }
        bits += warmup_count(s, offset, len) *
                static_cast<size_t>(stream_bits);
        return bits;
    };
    auto base_key = [](const PredictorSpec& s) {
        std::string key = std::to_string(s.kind) + "/" +
                          std::to_string(s.order) + "/" +
                          std::to_string(s.shift) + "/" +
                          std::to_string(s.pitch_lag) + "/" +
                          std::to_string(s.pitch_gain_q10) + ":";
        for (int32_t q : s.coeffs) key += std::to_string(q) + ",";
        key += ":";
        for (int32_t q : s.cross_coeffs) key += std::to_string(q) + ",";
        return key;
    };
    auto spec_key = [&](const PredictorSpec& s) {
        return base_key(s) + "|" + (s.use_nlms ? "1" : "0") + "/" +
               std::to_string(s.nlms_order) + "/" +
               std::to_string(s.nlms_mu_q14) + "/" +
               (s.use_nlms2 ? "1" : "0") + "/" +
               std::to_string(s.nlms2_order) + "/" +
               std::to_string(s.nlms2_mu_q14) + "/" +
               (s.use_signsign ? "1" : "0") + "/" +
               std::to_string(s.signsig_order) + "/" +
               std::to_string(s.signsig_step) + "/" +
               std::to_string(s.signsig_mode);
    };

    // Primary residuals over the scoring prefix, cached per base:
    // cascade-only neighbours share one computation.
    std::map<std::string, std::shared_ptr<const std::vector<int64_t>>>
        primary_cache;
    auto primary_prefix = [&](const PredictorSpec& s, size_t samples)
        -> const std::vector<int64_t>& {
        const std::string key =
            base_key(s) + "@" + std::to_string(samples);
        auto it = primary_cache.find(key);
        if (it != primary_cache.end()) return *it->second;
        const size_t warm = warmup_count(s, offset, samples);
        const size_t begin = offset + warm;
        std::vector<int64_t> residuals;
        residuals.reserve(samples - warm);
        // A warm-started pitch/template spec can carry a lag that
        // covers the whole scoring prefix (warm == samples): no
        // residuals, and the e-history loop below would read
        // before the frame. Score it on header bits alone; the
        // exact trial still prices it completely.
        if (warm >= samples) {
            auto stored = std::make_shared<const std::vector<int64_t>>(
                std::move(residuals));
            return *primary_cache.emplace(key, std::move(stored))
                        .first->second;
        }
        if (s.kind == 4 || s.kind == 7) {
            const int64_t e_begin = static_cast<int64_t>(begin) - s.order;
            std::vector<int64_t> e(static_cast<size_t>(static_cast<int64_t>(offset + samples) - e_begin), 0);
            for (int64_t n = e_begin; n < static_cast<int64_t>(offset + samples); ++n) {
                e[static_cast<size_t>(n - e_begin)] =
                    stream_x_at(s, stream, offset, n) -
                    floor_div_pow2(static_cast<int64_t>(s.pitch_gain_q10) *
                                           template_at(s, stream, offset, n) +
                                       512,
                                   10);
            }
            // lpc_predict indexes e by absolute position; shift the
            // segment-local buffer by padding is avoided by computing
            // the prediction inline with the same rounding.
            for (size_t n = begin; n < offset + samples; ++n) {
                int64_t acc = 0;
                for (int i = 0; i < s.order; ++i)
                    acc += static_cast<int64_t>(
                               s.coeffs[static_cast<size_t>(i)]) *
                           e[static_cast<size_t>(static_cast<int64_t>(n) - 1 - i - e_begin)];
                if (s.shift > 0) acc += 1ll << (s.shift - 1);
                residuals.push_back(e[static_cast<size_t>(static_cast<int64_t>(n) - e_begin)] - (acc >> s.shift));
            }
        } else {
            for (size_t n = begin; n < offset + samples; ++n) {
                int64_t pred = 0;
                if (s.kind == 2) pred = fixed_predict(stream, n, s.order);
                if (s.kind == 3) pred = lpc_predict(stream, n, s);
                if (s.kind == 5 && reference)
                    pred = cross_predict(stream, *reference, n, s);
                residuals.push_back(stream[n] - pred);
            }
        }
        auto stored =
            std::make_shared<const std::vector<int64_t>>(std::move(residuals));
        return *primary_cache.emplace(key, std::move(stored)).first->second;
    };

    // Exact partitioned-Rice payload bits (method + partition ks
    // charged), the cheapest of the non-bitplane entropy methods
    // the final exact trial may emit. Wave-3 entropy-joint scoring
    // prices a neighbour by the smaller of bitplane and this, so
    // nonstationary leaves where partitioned Rice wins are not
    // ranked by a method they will never use.
    auto partitioned_rice_bits = [](const std::vector<int64_t>& coded) {
        int k = 0;
        size_t best = 2 + 5 + best_rice_bits(coded, k);
        if (coded.size() >= 256) {
            for (int order = 1; order <= 6; ++order) {
                const size_t partitions = size_t{1} << order;
                if (coded.size() / partitions < 32) break;
                const size_t part_len = coded.size() / partitions;
                size_t bits = 2 + 3 + partitions * 5;
                for (size_t part = 0; part < partitions; ++part) {
                    const size_t begin = part * part_len;
                    const size_t end = part + 1 == partitions
                                           ? coded.size()
                                           : begin + part_len;
                    int pk = 0;
                    bits += best_rice_bits(coded.data() + begin,
                                           end - begin, pk);
                }
                best = std::min(best, bits);
            }
        }
        return best;
    };
    const bool entropy_joint = wave3 && (params.joint_flags & 128);

    std::map<std::string, size_t> eval_cache;
    // Exact bitplane-coded size on the prefix (the method that wins
    // nearly every NLMS leaf); trialling all four entropy methods per
    // DDS step measured ~3x slower for no ranking benefit. The
    // full-segment exact trial still uses all methods. Trials that
    // cannot beat limit_bits abandon inside the bitplane coder and
    // report a sentinel above the limit (never cached).
    auto evaluate = [&](const PredictorSpec& s, size_t limit_bits) {
        const std::string key = spec_key(s);
        auto it = eval_cache.find(key);
        if (it != eval_cache.end()) return it->second;
        const size_t header = header_bits(s);
        size_t byte_limit = SIZE_MAX;
        if (limit_bits != SIZE_MAX && limit_bits > header) {
            // Largest payload that could still score below the limit,
            // plus one byte of slack so a genuinely improving trial
            // always completes and is scored exactly.
            const size_t payload_bits = extreme
                ? (limit_bits - header) * prefix_samples / len
                : limit_bits - header;
            byte_limit = payload_bits / 8 + 1;
        } else if (limit_bits != SIZE_MAX) {
            return SIZE_MAX / 4;
        }
        int max_plane = 0;
        const std::vector<int64_t> coded =
            apply_nlms_encode(primary_prefix(s, prefix_samples), s);
        std::vector<uint8_t> bytes = encode_residuals_bitplane(
            coded, max_plane, true, byte_limit);
        // Joint entropy scoring: stream 1's final exact trial can
        // use the cross-conditioned bitplane mode, so the joint DDS
        // pass scores the smaller of the two modes it may actually
        // emit instead of ranking by the unconditioned mode alone.
        if (joint && cross_residuals) {
            const size_t cross_limit =
                bytes.empty() ? byte_limit
                              : std::min(byte_limit, bytes.size() - 1);
            int cross_max = 0;
            std::vector<uint8_t> cross_bytes = encode_residuals_bitplane(
                coded, cross_max, true, cross_limit, cross_residuals,
                offset + warmup_count(s, offset, prefix_samples));
            if (!cross_bytes.empty() &&
                (bytes.empty() || cross_bytes.size() < bytes.size()))
                bytes = std::move(cross_bytes);
        }
        if (entropy_joint) {
            // Payload bits including each method's own header
            // (bitplane 27, Rice forms charged inside
            // partitioned_rice_bits). When the bitplane trial
            // abandoned past the limit, the Rice score is an exact
            // upper bound on the true minimum: accepting on it is
            // safe, but it is not cached as an exact score.
            const size_t rice_payload = partitioned_rice_bits(coded);
            if (bytes.empty()) {
                const size_t score =
                    header + (rice_payload * len + prefix_samples / 2) /
                                 prefix_samples;
                return score < limit_bits ? score : SIZE_MAX / 4;
            }
            const size_t payload_bits =
                std::min(bytes.size() * 8 + 27, rice_payload);
            const size_t score =
                header + (payload_bits * len + prefix_samples / 2) /
                             prefix_samples;
            eval_cache.emplace(key, score);
            return score;
        }
        if (bytes.empty()) return SIZE_MAX / 4;
        const size_t payload_bits = bytes.size() * 8;
        const size_t score =
            extreme ? header + (payload_bits * len + prefix_samples / 2) /
                                   prefix_samples
                    : header + payload_bits;
        eval_cache.emplace(key, score);
        return score;
    };

    // Effort-9 neighbour screening: exact bitplane scoring of every
    // steepest-descent neighbour on a 32768 prefix is the dominant
    // cost, so neighbours are first ranked by exact Rice size on an
    // 8192-sample screen (same cascade, cheaper entropy proxy) and
    // only the best few get exact bitplane scores. Screening can
    // only miss a move, never corrupt a choice: acceptance is still
    // by exact score, and the winner gets a full-segment exact trial.
    std::map<std::string, size_t> screen_cache;
    const size_t screen_samples =
        std::min<size_t>(prefix_samples, joint ? 16384 : 8192);
    auto screen = [&](const PredictorSpec& s) {
        const std::string key = spec_key(s);
        auto it = screen_cache.find(key);
        if (it != screen_cache.end()) return it->second;
        const std::vector<int64_t> coded =
            apply_nlms_encode(primary_prefix(s, screen_samples), s);
        int rice_k = 0;
        size_t rice_bits = best_rice_bits(coded, rice_k);
        if (entropy_joint)
            rice_bits = std::min(rice_bits, partitioned_rice_bits(coded));
        const size_t score = header_bits(s) +
                             (rice_bits * len + screen_samples / 2) /
                                 screen_samples;
        screen_cache.emplace(key, score);
        return score;
    };

    // Refit base coefficients for a moved dimension, cached per
    // (kind, order, source, pitch lag/gain) tuple. Returns false when
    // the fit or quantization fails (neighbour simply not offered).
    std::map<std::tuple<int, int, int, int, int32_t>,
             std::optional<std::vector<double>>>
        coeff_cache;
    auto fit_coefficients = [&](int kind, int order, int source, int lag,
                                int32_t gain)
        -> const std::optional<std::vector<double>>& {
        const auto key = std::make_tuple(kind, order, source, lag, gain);
        auto it = coeff_cache.find(key);
        if (it != coeff_cache.end()) return it->second;
        std::vector<double> coeffs;
        bool ok = false;
        if (kind == 3) {
            ok = source == 1
                     ? ols_coefficients(stream, offset, len, order, coeffs)
                     : autocorr_coefficients(stream, offset, len, order,
                                             coeffs);
        } else if (kind == 5 && reference) {
            ok = joint_ols_coefficients(stream, *reference, offset, len,
                                        order, coeffs);
        } else if (kind == 4 || kind == 7) {
            const size_t history =
                static_cast<size_t>(std::max(16, order));
            const size_t base = offset > history ? offset - history : 0;
            std::vector<int64_t> e(offset + len - base, 0);
            for (size_t n = base; n < offset + len; ++n) {
                if (n < static_cast<size_t>(lag)) continue;
                e[n - base] =
                    stream[n] -
                    floor_div_pow2(static_cast<int64_t>(gain) *
                                           stream[n - static_cast<size_t>(
                                                          lag)] +
                                       512,
                                   10);
            }
            ok = ols_coefficients(e, offset - base, len, order, coeffs);
        }
        std::optional<std::vector<double>> stored;
        if (ok) stored = std::move(coeffs);
        return coeff_cache.emplace(key, std::move(stored)).first->second;
    };
    auto make_base = [&](const PredictorSpec& from, int kind, int order,
                         int shift, int source, int lag, int32_t gain,
                         PredictorSpec& out) {
        out = from;
        out.cached_residuals.reset();
        out.kind = kind;
        out.order = order;
        out.shift = shift;
        out.lpc_source = source;
        out.pitch_lag = (kind == 4 || kind == 7) ? lag : 0;
        out.pitch_gain_q10 = (kind == 4 || kind == 7) ? gain : 0;
        out.coeffs.clear();
        out.cross_coeffs.clear();
        if (kind == 2) {
            out.shift = 0;
            out.lpc_source = 0;
            return order >= 1 && order <= 4;
        }
        const auto& fitted = fit_coefficients(kind, order, source, lag, gain);
        if (!fitted) return false;
        if (kind == 5) {
            if (fitted->size() != static_cast<size_t>(order) + 8)
                return false;
            std::vector<double> own(fitted->begin(),
                                    fitted->begin() + order);
            std::vector<double> cross(fitted->begin() + order,
                                      fitted->end());
            if (!quantize_coefficients(own, shift, out.coeffs)) return false;
            if (!quantize_coefficients(cross, shift, out.cross_coeffs))
                return false;
            int64_t combined = 0;
            for (int32_t q : out.coeffs)
                combined += q >= 0 ? q : -static_cast<int64_t>(q);
            for (int32_t q : out.cross_coeffs)
                combined += q >= 0 ? q : -static_cast<int64_t>(q);
            return combined <= (64ll << shift) && combined <= (1 << 22);
        }
        return quantize_coefficients(*fitted, shift, out.coeffs);
    };

    auto index_of = [](const int* table, int count, int value) {
        for (int i = 0; i < count; ++i)
            if (table[i] == value) return i;
        return -1; // Not in table: no neighbour, never a silent remap.
    };
    PredictorSpec best = start;
    best.cached_residuals.reset();
    size_t best_bits = evaluate(best, SIZE_MAX);
    bool paired_phase = false;
    for (int round = 0; round < params.dds_rounds; ++round) {
        std::vector<PredictorSpec> neighbours;
        auto add_step = [&](auto mutate) {
            PredictorSpec s = best;
            s.cached_residuals.reset();
            if (mutate(s)) neighbours.push_back(std::move(s));
        };
        auto cascade_step = [&](PredictorSpec& s, int which, int d) {
            // which: 0 NLMS order, 1 NLMS mu, 2 stage-2 order,
            // 3 stage-2 mu, 4 sign-sign order, 5 sign-sign step.
            int* field = nullptr;
            const int* table = nullptr;
            int count = 0;
            switch (which) {
                case 0:
                    field = &s.nlms_order;
                    table = kNlmsOrders;
                    count = 6;
                    break;
                case 1:
                    field = &s.nlms_mu_q14;
                    table = joint ? kNlmsAllMus : kNlmsMus;
                    count = joint ? 17 : 8;
                    break;
                case 2:
                    if (!s.use_nlms2) return false;
                    field = &s.nlms2_order;
                    table = kNlmsOrders;
                    count = 6;
                    break;
                case 3:
                    if (!s.use_nlms2) return false;
                    field = &s.nlms2_mu_q14;
                    table = joint ? kNlmsAllMus : kNlmsMus;
                    count = joint ? 17 : 8;
                    break;
                case 4: {
                    if (!s.use_signsign) return false;
                    field = &s.signsig_order;
                    // Archival long orders step within {512, 1024}
                    // only. Stepping them through the classic table
                    // (index_of not-found) once produced combiner
                    // specs of order 16 -- sub-orders {1,4,16} --
                    // whose 8-wide SIMD prediction overran the
                    // history ring (core CI ASan crash, 2026-12-18).
                    static constexpr int kLongOrders[2] = {512, 1024};
                    if (s.signsig_order > 256) {
                        table = kLongOrders;
                        count = 2;
                    } else {
                        table = kNlmsOrders;
                        count = 6;
                    }
                    break;
                }
                default:
                    if (!s.use_signsign) return false;
                    field = &s.signsig_step;
                    if (s.signsig_order > 256 && s.signsig_mode == 1) {
                        table = kLongSignsigCombinerSteps;
                        count = 3;
                    } else if (s.signsig_order > 256) {
                        table = kLongSignsigDenseSteps;
                        count = 4;
                    } else {
                        table = kSignsigSteps;
                        count = 8;
                    }
                    break;
            }
            if (wave3 && which == 4) {
                // The wave-3 neighbourhood steps through the long
                // sign-sign lane (512/1024) and across the 256
                // boundary, mapping the step into the target
                // table (combiner mode only exists above 256).
                // The baseline/joint passes keep the upstream
                // within-lane stepping above.
                static constexpr int kSsOrders[] = {8, 16, 32, 64,
                                                    128, 256, 512, 1024};
                const int found = index_of(kSsOrders, 8, *field);
                if (found < 0) return false;
                const int i = found + d;
                if (i < 0 || i >= 8) return false;
                *field = kSsOrders[i];
                if (*field > 256) {
                    const int* steps = s.signsig_mode == 1
                                           ? kLongSignsigCombinerSteps
                                           : kLongSignsigDenseSteps;
                    const int nsteps = s.signsig_mode == 1 ? 3 : 4;
                    int chosen = steps[0];
                    for (int j = 0; j < nsteps; ++j)
                        if (steps[j] <= s.signsig_step) chosen = steps[j];
                    s.signsig_step = chosen;
                } else {
                    s.signsig_mode = 0;
                    if (s.signsig_step < 2) s.signsig_step = 2;
                }
                return true;
            }
            const int found = index_of(table, count, *field);
            if (found < 0) return false;
            const int i = found + d;
            if (i < 0 || i >= count) return false;
            *field = table[i];
            return true;
        };
        if (!paired_phase) {
            for (int which = 0; which < 6; ++which)
                for (int d : {-1, 1})
                    add_step([&](PredictorSpec& s) {
                        return cascade_step(s, which, d);
                    });
            add_step([](PredictorSpec& s) {
                s.use_nlms2 = !s.use_nlms2;
                if (s.use_nlms2 && s.nlms2_order == 0) {
                    s.nlms2_order = 32;
                    s.nlms2_mu_q14 = 2048;
                }
                return true;
            });
            add_step([](PredictorSpec& s) {
                s.use_signsign = !s.use_signsign;
                if (s.use_signsign && s.signsig_order == 0) {
                    s.signsig_order = 256;
                    s.signsig_step = 8;
                }
                return true;
            });
            if (wave3) {
                // Wider coordinate steps and long-lane entries:
                // +-2 grid steps cross shallow ridges the +-1
                // descent stalls on, and the dense/combiner long
                // stages enter as neighbours (not only as fixed
                // exact trials) so later rounds refine around them.
                for (int which = 0; which < 6; ++which)
                    for (int d : {-2, 2})
                        add_step([&](PredictorSpec& s) {
                            return cascade_step(s, which, d);
                        });
                add_step([](PredictorSpec& s) {
                    s.use_signsign = true;
                    s.signsig_order = 512;
                    s.signsig_mode = 0;
                    s.signsig_step = 1;
                    return true;
                });
                add_step([](PredictorSpec& s) {
                    s.use_signsign = true;
                    s.signsig_order = 1024;
                    s.signsig_mode = 1;
                    s.signsig_step = 4;
                    return true;
                });
                add_step([](PredictorSpec& s) {
                    if (!s.use_signsign || s.signsig_order <= 256)
                        return false;
                    s.signsig_mode = s.signsig_mode == 1 ? 0 : 1;
                    s.signsig_step = s.signsig_mode == 1 ? 4 : 1;
                    return true;
                });
            }
            if (extreme && !best.template_values) {
                // Base-predictor dimensions. (Section-template
                // leaves skip base moves: their template samples are
                // materialized for the searched lag.)
                auto add_base = [&](int kind, int order, int shift,
                                    int source, int lag, int32_t gain) {
                    PredictorSpec s;
                    if (make_base(best, kind, order, shift, source, lag,
                                  gain, s))
                        neighbours.push_back(std::move(s));
                };
                const int kind = best.kind;
                const int order = best.order;
                const int shift = best.shift;
                const int source = best.lpc_source == 2 ? 2 : 1;
                if (kind == 2) {
                    for (int d : {-1, 1})
                        add_base(2, order + d, 0, 0, 0, 0);
                    for (int src : {1, 2})
                        add_base(3, 16, 14, src, 0, 0);
                } else if (kind >= 3) {
                    static constexpr int kOrders[] = {4, 6, 8, 10, 12, 14,
                                                      16, 20, 24, 28, 32};
                    int oi = 0;
                    while (oi < 10 && kOrders[oi] < order) ++oi;
                    // Joint-OLS refits are O(len * order^2); on very
                    // long segments only the plain-LPC conversion
                    // below is offered for kind 5.
                    const bool refit_base = kind != 5 || len <= 65536;
                    for (int d : {-1, 1}) {
                        const int ni = oi + d;
                        if (ni < 0 || ni > 10 || !refit_base) continue;
                        add_base(kind, kOrders[ni], shift, source,
                                 best.pitch_lag, best.pitch_gain_q10);
                    }
                    for (int d : {-1, 1}) {
                        const int ns = shift + d;
                        if (ns < 10 || ns > 16 || !refit_base) continue;
                        add_base(kind, order, ns, source, best.pitch_lag,
                                 best.pitch_gain_q10);
                    }
                    if (joint && refit_base) {
                        for (int d : {-2, 2}) {
                            const int ni = oi + d;
                            if (ni >= 0 && ni <= 10)
                                add_base(kind, kOrders[ni], shift, source,
                                         best.pitch_lag,
                                         best.pitch_gain_q10);
                            const int ns = shift + d;
                            if (ns >= 10 && ns <= 16)
                                add_base(kind, order, ns, source,
                                         best.pitch_lag,
                                         best.pitch_gain_q10);
                        }
                    }
                    if (wave3 && refit_base) {
                        for (int d : {-3, 3}) {
                            const int ni = oi + d;
                            if (ni >= 0 && ni <= 10)
                                add_base(kind, kOrders[ni], shift, source,
                                         best.pitch_lag,
                                         best.pitch_gain_q10);
                            const int ns = shift + d;
                            if (ns >= 10 && ns <= 16)
                                add_base(kind, order, ns, source,
                                         best.pitch_lag,
                                         best.pitch_gain_q10);
                        }
                    }
                    if (kind == 3) {
                        add_base(3, order, shift, source == 1 ? 2 : 1, 0,
                                 0);
                        for (int fo : {2, 3, 4}) add_base(2, fo, 0, 0, 0, 0);
                        // Plain LPC -> cross-channel FIR at the same
                        // order (the reverse conversion already
                        // existed; stream 1's incumbent often sits
                        // on plain LPC because the portfolio only
                        // offers cross at orders 12/16).
                        if (wave3 && reference && len <= 65536)
                            add_base(5, order, shift, 1, 0, 0);
                    } else {
                        // Pitch/cross -> plain LPC at the same order.
                        add_base(3, order, shift, 1, 0, 0);
                        add_base(3, order, shift, 2, 0, 0);
                    }
                    if (kind == 4 || kind == 7) {
                        const int lag_lo =
                            kind == 4 ? 16 : kMinTemplateLag;
                        const int lag_hi =
                            kind == 4 ? kMaxPitchLag
                            : best.section_history ? kMaxSectionLag
                                                   : kMaxTemplateLag;
                        static constexpr int kLagStepsWave3[] = {
                            -32, -16, -12, -8, -6, -3, -2, -1,
                            1,   2,   3,   6,  8,  12, 16, 32};
                        static constexpr int kLagStepsJoint[] = {
                            -16, -8, -2, -1, 1, 2, 8, 16};
                        static constexpr int kLagSteps[] = {-1, 1, -4, 4};
                        for (int d : wave3 ? std::span<const int>(
                                                 kLagStepsWave3)
                                           : joint ? std::span<const int>(
                                                         kLagStepsJoint)
                                                   : std::span<const int>(
                                                         kLagSteps)) {
                            const int lag = best.pitch_lag + d;
                            if (lag < lag_lo || lag > lag_hi) continue;
                            add_base(kind, order, shift, source, lag,
                                     best.pitch_gain_q10);
                        }
                        static constexpr int kGainStepsWave3[] = {
                            -128, -64, -32, -8, -4, -2, -1,
                            1,    2,   4,   8,  32, 64, 128};
                        static constexpr int kGainStepsJoint[] = {
                            -64, -32, -8, 8, 32, 64};
                        static constexpr int kGainSteps[] = {-64, -16, 16,
                                                             64};
                        for (int d : wave3 ? std::span<const int>(
                                                 kGainStepsWave3)
                                           : joint ? std::span<const int>(
                                                         kGainStepsJoint)
                                                   : std::span<const int>(
                                                         kGainSteps)) {
                            const int32_t gain = static_cast<int32_t>(
                                best.pitch_gain_q10 + d);
                            if (gain < -2048 || gain > 2048) continue;
                            add_base(kind, order, shift, source,
                                     best.pitch_lag, gain);
                        }
                    }
                }
            }
        } else {
            // Paired cascade moves (order+rate per stage), tried only
            // when single moves stall: coordinate descent's local
            // minima are often diagonal in (order, mu/step) space.
            for (int stage = 0; stage < 3; ++stage)
                for (int d1 : {-1, 1})
                    for (int d2 : {-1, 1})
                        add_step([&](PredictorSpec& s) {
                            return cascade_step(s, stage * 2, d1) &&
                                   cascade_step(s, stage * 2 + 1, d2);
                        });
            if (joint && best.kind >= 3) {
                // Joint diagonal moves: base order/shift/source
                // stepped together with the first cascade stage's
                // rate, and order+shift together. Single-move
                // descent cannot cross these ridges (a larger LPC
                // order only pays once the cascade adapts slower,
                // and vice versa).
                static constexpr int kOrders[] = {4, 6, 8, 10, 12, 14,
                                                  16, 20, 24, 28, 32};
                int oi = 0;
                while (oi < 10 && kOrders[oi] < best.order) ++oi;
                const int source = best.lpc_source == 2 ? 2 : 1;
                const bool refit_base = best.kind != 5 || len <= 65536;
                auto add_paired_base = [&](int order, int shift, int src,
                                           int dmu) {
                    PredictorSpec s;
                    if (!make_base(best, best.kind, order, shift, src,
                                   best.pitch_lag, best.pitch_gain_q10, s))
                        return;
                    if (dmu != 0 && !cascade_step(s, 1, dmu)) return;
                    neighbours.push_back(std::move(s));
                };
                if (refit_base) {
                    for (int d : {-1, 1})
                        for (int dmu : {-1, 1}) {
                            const int ni = oi + d;
                            if (ni >= 0 && ni <= 10)
                                add_paired_base(kOrders[ni], best.shift,
                                                source, dmu);
                            const int ns = best.shift + d;
                            if (ns >= 10 && ns <= 16)
                                add_paired_base(best.order, ns, source,
                                                dmu);
                            if (ni >= 0 && ni <= 10 && ns >= 10 &&
                                ns <= 16)
                                add_paired_base(kOrders[ni], ns, source,
                                                0);
                        }
                    if (best.kind == 3)
                        for (int dmu : {-1, 1})
                            add_paired_base(best.order, best.shift,
                                            source == 1 ? 2 : 1, dmu);
                }
            }
        }
        bool improved = false;
        if (extreme) {
            // Steepest descent over the screen's best few neighbours:
            // exact-score them all and take the best, instead of the
            // first improvement found.
            std::vector<std::pair<size_t, size_t>> screened;
            screened.reserve(neighbours.size());
            for (size_t i = 0; i < neighbours.size(); ++i)
                screened.emplace_back(screen(neighbours[i]), i);
            std::sort(screened.begin(), screened.end());
            PredictorSpec winner;
            size_t winner_bits = best_bits;
            const size_t exact_trials = std::min<size_t>(
                screened.size(), wave3 ? 14 : joint ? 10 : 6);
            for (size_t t = 0; t < exact_trials; ++t) {
                const PredictorSpec& s = neighbours[screened[t].second];
                const size_t bits = evaluate(s, winner_bits);
                if (bits < winner_bits) {
                    winner_bits = bits;
                    winner = s;
                    improved = true;
                }
            }
            if (improved) {
                best = winner;
                best_bits = winner_bits;
            }
        } else {
            // First-improvement descent (effort 8): a full neighbour
            // sweep per step is the main DDS cost driver there.
            for (const PredictorSpec& s : neighbours) {
                const size_t bits = evaluate(s, best_bits);
                if (bits < best_bits) {
                    best_bits = bits;
                    best = s;
                    improved = true;
                    break;
                }
            }
        }
        if (improved) {
            paired_phase = false;
            continue;
        }
        if (extreme && !paired_phase) {
            paired_phase = true;
            continue;
        }
        break;
    }
    // Wave-3 population phase: diagonal (sep) CMA-ES over a
    // continuous embedding of the joint dimensions -- cascade
    // order/rate indices, sign-sign order/step (including the long
    // lane), base LPC order/shift, pitch gain -- warm-started at
    // the coordinate-descent optimum. Coordinate and paired moves
    // cannot cross ridges that need three or more dimensions to
    // move together; a population with per-dimension step-size
    // adaptation can. Samples are ranked by the same Rice screen,
    // the best few are exact-scored, and acceptance is by exact
    // prefix score only, so the phase can only add a candidate.
    // The RNG is seeded from the segment identity: encoding stays
    // deterministic and frame-parallel.
    if (wave3 && (params.joint_flags & 16) && best.use_nlms &&
        best.kind >= 2 && best.kind != 6 && !best.template_values) {
        static constexpr int kSsOrders[] = {8, 16, 32, 64,
                                            128, 256, 512, 1024};
        static constexpr int kBaseOrders[] = {4, 6, 8, 10, 12, 14,
                                              16, 20, 24, 28, 32};
        auto nearest_index = [](const int* table, int count, int value) {
            int best_i = 0;
            for (int i = 1; i < count; ++i)
                if (std::abs(table[i] - value) <
                    std::abs(table[best_i] - value))
                    best_i = i;
            return best_i;
        };
        const bool base_searchable =
            best.kind >= 3 && (best.kind != 5 || len <= 65536);
        const bool gain_searchable =
            (best.kind == 4 || best.kind == 7) && len <= 65536;
        // Dimensions: nlms order, mu, stage2 order, mu, sign-sign
        // order, step, base order, shift, pitch gain / 8.
        constexpr int kDims = 9;
        std::vector<double> mean(kDims), sigma(kDims);
        mean[0] = nearest_index(kNlmsOrders, 6, best.nlms_order);
        mean[1] = nearest_index(kNlmsAllMus, 17, best.nlms_mu_q14);
        mean[2] = nearest_index(kNlmsOrders, 6,
                                best.nlms2_order ? best.nlms2_order : 32);
        mean[3] = nearest_index(kNlmsAllMus, 17,
                                best.nlms2_mu_q14 ? best.nlms2_mu_q14
                                                   : 2048);
        mean[4] = nearest_index(kSsOrders, 8,
                                best.signsig_order ? best.signsig_order
                                                   : 256);
        mean[5] = best.signsig_order > 256
                      ? nearest_index(best.signsig_mode == 1
                                          ? kLongSignsigCombinerSteps
                                          : kLongSignsigDenseSteps,
                                      best.signsig_mode == 1 ? 3 : 4,
                                      best.signsig_step)
                      : nearest_index(kSignsigSteps, 8,
                                      best.signsig_step ? best.signsig_step
                                                        : 8);
        mean[6] = nearest_index(kBaseOrders, 11, best.order);
        mean[7] = best.shift;
        mean[8] = best.pitch_gain_q10 / 8.0;
        sigma = {0.6, 1.0, 0.6, 1.0, 0.6, 0.8, 0.6, 0.5, 1.5};
        if (!base_searchable) sigma[6] = sigma[7] = 0.0;
        if (!gain_searchable) sigma[8] = 0.0;
        uint64_t rng_state =
            0x9e3779b97f4a7c15ull ^ (offset + 1) * 0xbf58476d1ce4e5b9ull ^
            len * 0x94d049bb133111ebull ^
            static_cast<uint64_t>(stream[offset] + 0x100000001b3ll);
        auto next_u64 = [&]() {
            rng_state += 0x9e3779b97f4a7c15ull;
            uint64_t z = rng_state;
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
            return z ^ (z >> 31);
        };
        auto next_normal = [&]() {
            const double u1 =
                (static_cast<double>(next_u64() >> 11) + 0.5) /
                9007199254740992.0;
            const double u2 =
                static_cast<double>(next_u64() >> 11) /
                9007199254740992.0;
            return std::sqrt(-2.0 * std::log(u1)) *
                   std::cos(6.283185307179586 * u2);
        };
        auto clamp_round = [](double v, int lo, int hi) {
            return std::max(lo, std::min(hi, static_cast<int>(std::llround(v))));
        };
        constexpr int kPop = 16;
        constexpr int kParents = 8;
        for (int generation = 0; generation < 3; ++generation) {
            struct Sample {
                std::vector<double> x;
                PredictorSpec spec;
                size_t screen_bits = SIZE_MAX;
            };
            std::vector<Sample> samples;
            for (int i = 0; i < kPop; ++i) {
                Sample sample;
                sample.x.resize(kDims);
                for (int d = 0; d < kDims; ++d)
                    sample.x[static_cast<size_t>(d)] =
                        mean[static_cast<size_t>(d)] +
                        sigma[static_cast<size_t>(d)] * next_normal();
                PredictorSpec s = best;
                s.cached_residuals.reset();
                s.nlms_order = kNlmsOrders[clamp_round(sample.x[0], 0, 5)];
                s.nlms_mu_q14 = kNlmsAllMus[clamp_round(sample.x[1], 0, 16)];
                if (next_u64() % 10 == 0) s.use_nlms2 = !s.use_nlms2;
                s.nlms2_order = kNlmsOrders[clamp_round(sample.x[2], 0, 5)];
                s.nlms2_mu_q14 = kNlmsAllMus[clamp_round(sample.x[3], 0, 16)];
                if (next_u64() % 10 == 0) s.use_signsign = !s.use_signsign;
                s.signsig_order = kSsOrders[clamp_round(sample.x[4], 0, 7)];
                if (s.signsig_order > 256) {
                    if (best.signsig_order <= 256) s.signsig_mode = 0;
                    const int* steps = s.signsig_mode == 1
                                           ? kLongSignsigCombinerSteps
                                           : kLongSignsigDenseSteps;
                    const int nsteps = s.signsig_mode == 1 ? 3 : 4;
                    s.signsig_step =
                        steps[clamp_round(sample.x[5], 0, nsteps - 1)];
                } else {
                    s.signsig_mode = 0;
                    s.signsig_step =
                        kSignsigSteps[clamp_round(sample.x[5], 0, 7)];
                }
                const int base_order =
                    kBaseOrders[clamp_round(sample.x[6], 0, 10)];
                const int shift = clamp_round(sample.x[7], 10, 16);
                const int32_t gain = static_cast<int32_t>(clamp_round(
                    sample.x[8] * 8.0, -2048, 2048));
                if (base_searchable &&
                    (base_order != best.order || shift != best.shift ||
                     (gain_searchable && gain != best.pitch_gain_q10))) {
                    PredictorSpec rebased;
                    const int source = best.lpc_source == 2 ? 2 : 1;
                    if (!make_base(s, best.kind, base_order, shift, source,
                                   best.pitch_lag,
                                   gain_searchable ? gain
                                                   : best.pitch_gain_q10,
                                   rebased))
                        continue;
                    s = rebased;
                }
                sample.spec = s;
                sample.screen_bits = screen(s);
                samples.push_back(std::move(sample));
            }
            if (samples.empty()) break;
            std::sort(samples.begin(), samples.end(),
                      [](const Sample& a, const Sample& b) {
                          return a.screen_bits < b.screen_bits;
                      });
            bool improved = false;
            std::vector<double> elite_x;
            for (size_t i = 0; i < samples.size() && i < 4; ++i) {
                const size_t bits = evaluate(samples[i].spec, best_bits);
                if (bits < best_bits) {
                    best_bits = bits;
                    best = samples[i].spec;
                    elite_x = samples[i].x;
                    improved = true;
                }
            }
            // Weighted recombination + diagonal step-size adaptation
            // from the screened parents (sep-CMA update).
            const size_t parents =
                std::min<size_t>(samples.size(), kParents);
            std::vector<double> weights(parents);
            double weight_sum = 0;
            for (size_t i = 0; i < parents; ++i) {
                weights[i] = std::log(static_cast<double>(parents) + 0.5) -
                             std::log(static_cast<double>(i) + 1.0);
                weight_sum += weights[i];
            }
            std::vector<double> new_mean(kDims, 0.0);
            for (size_t i = 0; i < parents; ++i)
                for (int d = 0; d < kDims; ++d)
                    new_mean[static_cast<size_t>(d)] +=
                        weights[i] / weight_sum *
                        samples[i].x[static_cast<size_t>(d)];
            for (int d = 0; d < kDims; ++d) {
                if (sigma[static_cast<size_t>(d)] == 0.0) continue;
                double var = 0;
                for (size_t i = 0; i < parents; ++i) {
                    const double diff =
                        samples[i].x[static_cast<size_t>(d)] -
                        new_mean[static_cast<size_t>(d)];
                    var += weights[i] / weight_sum * diff * diff;
                }
                sigma[static_cast<size_t>(d)] = std::max(
                    0.12, std::min(2.0, std::sqrt(0.7 * sigma[static_cast<size_t>(d)] *
                                                      sigma[static_cast<size_t>(d)] +
                                                  0.3 * var + 0.01)));
            }
            mean = new_mean;
            if (improved && !elite_x.empty())
                for (int d = 0; d < kDims; ++d)
                    mean[static_cast<size_t>(d)] =
                        0.5 * mean[static_cast<size_t>(d)] +
                        0.5 * elite_x[static_cast<size_t>(d)];
        }
    }
    return best;
}

bool same_spec(const PredictorSpec& a, const PredictorSpec& b) {
    return a.kind == b.kind && a.order == b.order && a.shift == b.shift &&
           a.synth_block == b.synth_block &&
           a.synth_blocks == b.synth_blocks &&
           a.coeffs == b.coeffs && a.cross_coeffs == b.cross_coeffs &&
           a.pitch_lag == b.pitch_lag &&
           a.pitch_gain_q10 == b.pitch_gain_q10 &&
           a.use_nlms == b.use_nlms && a.nlms_order == b.nlms_order &&
           a.nlms_mu_q14 == b.nlms_mu_q14 && a.use_nlms2 == b.use_nlms2 &&
           a.nlms2_order == b.nlms2_order &&
           a.nlms2_mu_q14 == b.nlms2_mu_q14 &&
           a.use_signsign == b.use_signsign &&
           a.signsig_order == b.signsig_order &&
           a.signsig_step == b.signsig_step &&
           a.signsig_mode == b.signsig_mode &&
           a.inherit_coeffs == b.inherit_coeffs;
}

// Bar-template lag search (kind 7, encoder only). Repeated bars/beats
// in electronic/pop material recur at lags of roughly 0.1-4 s, far
// beyond the pitch lag cap; the probe in docs/BEAT_GRID.md measured
// -1.361% (shift+gain) against a weak LPC+Rice baseline on that
// slice, with warp adding only -0.035pp, so the in-codec mode is
// shift+gain: one integer lag (the shift absorbed into it) and one
// Q10 gain per segment leaf, LPC on the correction, optional cascade,
// admitted only by exact coded size against the full stack.
//
// Search: box-decimate the frame stream by 4 (anti-aliasing enough
// for a coarse peak; plain slicing aliases), cross-correlate the
// segment against its own history by FFT, normalize by template
// energy from prefix sums, then refine the coarse lag at full rate
// over +-12 samples with exact correlation and least-squares gain.
// Only lags <= segment offset are offered, so the template is fully
// decoded history and no warm-up samples are stored. Floating point
// is encoder-only; the chosen lag/gain are ordinary format fields.
void fft_inplace(std::vector<double>& re, std::vector<double>& im,
                 bool inverse) {
    const size_t n = re.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) {
            std::swap(re[i], re[j]);
            std::swap(im[i], im[j]);
        }
    }
    for (size_t span = 2; span <= n; span <<= 1) {
        const double angle =
            (inverse ? 2.0 : -2.0) * 3.14159265358979323846 /
            static_cast<double>(span);
        const double wr = std::cos(angle), wi = std::sin(angle);
        for (size_t base = 0; base < n; base += span) {
            double cwr = 1.0, cwi = 0.0;
            for (size_t k = 0; k < span / 2; ++k) {
                const size_t a = base + k, b = base + k + span / 2;
                const double tr = re[b] * cwr - im[b] * cwi;
                const double ti = re[b] * cwi + im[b] * cwr;
                re[b] = re[a] - tr;
                im[b] = im[a] - ti;
                re[a] += tr;
                im[a] += ti;
                const double next_wr = cwr * wr - cwi * wi;
                cwi = cwr * wi + cwi * wr;
                cwr = next_wr;
            }
        }
    }
    if (inverse)
        for (size_t i = 0; i < n; ++i) {
            re[i] /= static_cast<double>(n);
            im[i] /= static_cast<double>(n);
        }
}

bool find_template(const std::vector<int64_t>& stream, size_t offset,
                   size_t len, int& lag_out, int32_t& gain_q10_out) {
    constexpr size_t kDecim = 4;
    const size_t off_d = offset / kDecim;
    const size_t len_d = len / kDecim;
    if (len_d < 4096 || off_d <= kMinTemplateLag / kDecim) return false;
    const size_t hist_d = off_d + len_d;
    std::vector<double> xd(hist_d, 0.0);
    for (size_t i = 0; i < hist_d; ++i) {
        double sum = 0;
        for (size_t k = 0; k < kDecim; ++k)
            sum += static_cast<double>(stream[i * kDecim + k]);
        xd[i] = sum;
    }
    size_t fft_n = 1;
    while (fft_n < hist_d + len_d) fft_n <<= 1;
    std::vector<double> re(fft_n, 0.0), im(fft_n, 0.0);
    std::vector<double> re2(fft_n, 0.0), im2(fft_n, 0.0);
    for (size_t i = 0; i < hist_d; ++i) re[i] = xd[i];
    for (size_t i = 0; i < len_d; ++i) re2[i] = xd[off_d + len_d - 1 - i];
    fft_inplace(re, im, false);
    fft_inplace(re2, im2, false);
    for (size_t i = 0; i < fft_n; ++i) {
        const double tr = re[i] * re2[i] - im[i] * im2[i];
        im[i] = re[i] * im2[i] + im[i] * re2[i];
        re[i] = tr;
    }
    fft_inplace(re, im, true);
    std::vector<double> prefix(hist_d + 1, 0.0);
    for (size_t i = 0; i < hist_d; ++i)
        prefix[i + 1] = prefix[i] + xd[i] * xd[i];
    const double seg_energy = prefix[off_d + len_d] - prefix[off_d];
    if (seg_energy <= 0) return false;
    const size_t lag_d_lo = kMinTemplateLag / kDecim + 1;
    double best_corr = 0.25; // Below this an exact trial cannot pay.
    size_t best_lag_d = 0;
    for (size_t lag_d = lag_d_lo; lag_d <= off_d; ++lag_d) {
        const double tpl_energy =
            prefix[off_d + len_d - lag_d] - prefix[off_d - lag_d];
        if (tpl_energy <= 0) continue;
        const double num = re[off_d - lag_d + len_d - 1];
        const double corr =
            num / std::sqrt(seg_energy * tpl_energy);
        if (corr > best_corr) {
            best_corr = corr;
            best_lag_d = lag_d;
        }
    }
    if (best_lag_d == 0) return false;
    // Full-rate refinement around the coarse lag.
    const int coarse = static_cast<int>(best_lag_d * kDecim);
    const int lag_lo = std::max(kMinTemplateLag, coarse - 12);
    const int lag_hi =
        std::min<int>(static_cast<int>(offset), coarse + 12);
    double seg_energy_full = 0;
    for (size_t n = offset; n < offset + len; ++n) {
        const double v = static_cast<double>(stream[n]);
        seg_energy_full += v * v;
    }
    if (seg_energy_full <= 0) return false;
    double best_full_corr = 0.25;
    int best_lag = 0;
    double best_gain = 0;
    for (int lag = lag_lo; lag <= lag_hi; ++lag) {
        double num = 0, tpl_energy = 0;
        for (size_t n = offset; n < offset + len; ++n) {
            const double a = static_cast<double>(stream[n]);
            const double b =
                static_cast<double>(stream[n - static_cast<size_t>(lag)]);
            num += a * b;
            tpl_energy += b * b;
        }
        if (tpl_energy <= 0) continue;
        const double corr =
            num / std::sqrt(seg_energy_full * tpl_energy);
        if (corr > best_full_corr) {
            best_full_corr = corr;
            best_lag = lag;
            best_gain = num / tpl_energy;
        }
    }
    if (best_lag == 0) return false;
    const double gain = std::max(-2.0, std::min(2.0, best_gain));
    const int32_t gain_q10 =
        static_cast<int32_t>(std::llround(gain * 1024.0));
    if (gain_q10 < 128 && gain_q10 > -128) return false;
    lag_out = best_lag;
    gain_q10_out = gain_q10;
    return true;
}


// Stream-coordinate value at absolute position pos under a section
// context's decorrelation mode/coefficient, arithmetic-shifted by
// the current frame's wasted-bits count. This is the normative
// template-sample definition (docs/FORMAT.md "Section history"):
// for positions inside the current frame it equals the shifted
// stream value exactly (the wasted-bits count is the stream's
// common trailing-zero count), and for earlier positions the
// decoder recomputes it from decoded PCM history identically.
int64_t section_coord(const SectionStreamContext& ctx, uint64_t pos) {
    const AudioBuffer& audio = *ctx.audio;
    int64_t v = 0;
    if (audio.channels != 2 || ctx.mode == 0) {
        v = audio.planar[static_cast<size_t>(ctx.stream_index)]
                        [static_cast<size_t>(pos)];
    } else {
        const int64_t l = audio.planar[0][static_cast<size_t>(pos)];
        const int64_t r = audio.planar[1][static_cast<size_t>(pos)];
        const int64_t side =
            ctx.mode == 4
                ? l - floor_div_pow2(
                          static_cast<int64_t>(ctx.generalized_k) * r, 10)
                : l - r;
        if (ctx.stream_index == 1) {
            v = side;
        } else if (ctx.mode == 2) {
            v = l;
        } else if (ctx.mode == 3) {
            v = r;
        } else { // Modes 1 and 4: mid.
            v = r + floor_div_pow2(side, 1);
        }
    }
    return floor_div_pow2(v, ctx.wasted);
}

// Section-graph candidate generation (B12, encoder only, effort
// >= 8 whole-file encodes). Repeated sections recur tens of seconds
// apart, far beyond any in-frame FFT search, so candidates come
// from a fingerprint index over the whole track -- the mechanism
// the B12 probe (tools/section_graph_probe.py, docs/LIBRARY_MODEL.md
// prototype 5) measured at -3.99% against a weak baseline on
// structured material, with cross-track sources adding ~0:
//   * Each 8192-sample quarter gets a normalized log-band spectral
//     vector (10 bands); a source window is 4 consecutive quarters
//     (32768 samples) starting every quarter.
//   * Each 32768-sample target block retrieves its best cosine-
//     similarity source windows that end at or before the target
//     starts (causal, non-overlapping, lag within the format cap),
//     diversity-suppressed so one repeat cannot fill the list.
//   * Each retrieved candidate is screened by shift-refined
//     waveform correlation (box-decimated mono, FFT correlation
//     over +-4096 samples on the loudest half, full-rate refinement
//     over +-8 on the loudest quarter), yielding an exact integer
//     lag and a signed correlation.
//   * Diagonal propagation: the previous block's best lag is also
//     offered to the next block (COPY continuation in edit-script
//     terms), screened by exact-lag correlation, so a copy run
//     survives a block whose fingerprint retrieval missed.
// Floating point is encoder-only; the chosen lags are ordinary
// kind-7 fields and admission is by exact coded size per leaf.
SectionGraph build_section_graph(const AudioBuffer& audio) {
    SectionGraph graph;
    const size_t total = static_cast<size_t>(audio.frames());
    constexpr size_t kBlock = SectionGraph::kBlock;
    constexpr size_t kQuarter = kBlock / 4;
    if (total < 2 * kBlock || audio.channels == 0) return graph;
    const size_t nblocks = total / kBlock;
    const size_t nquarters = total / kQuarter;
    graph.by_block.assign(nblocks, {});

    // Mono mix, normalized to roughly [-1, 1].
    const double scale =
        1.0 / (static_cast<double>(audio.channels) *
               static_cast<double>(1ll << (audio.bits_per_sample - 1)));
    std::vector<float> mono(total, 0.0f);
    for (size_t c = 0; c < audio.channels; ++c)
        for (size_t i = 0; i < total; ++i)
            mono[i] += static_cast<float>(audio.planar[c][i] * scale);

    // Quarter fingerprints: Hann-windowed FFT, mean magnitude in 10
    // log-spaced bands, log-compressed, mean-removed, normalized.
    // Near-silent quarters get the zero vector (no fingerprint).
    constexpr int kBands = 10;
    std::vector<std::array<float, kBands>> qfeat(nquarters);
    std::vector<double> qrms(nquarters, 0.0);
    {
        const double sr = static_cast<double>(audio.sample_rate);
        const double hi_edge = std::min(14000.0, sr * 0.45);
        const double lo_edge = std::min(60.0, hi_edge / 4.0);
        int bins[kBands + 1];
        for (int i = 0; i <= kBands; ++i) {
            const double edge =
                lo_edge * std::pow(hi_edge / lo_edge,
                                   static_cast<double>(i) / kBands);
            bins[i] = static_cast<int>(std::clamp(
                edge * static_cast<double>(kQuarter) / sr, 1.0,
                static_cast<double>(kQuarter / 2)));
        }
        std::vector<double> re(kQuarter), im(kQuarter);
        for (size_t q = 0; q < nquarters; ++q) {
            double energy = 0;
            for (size_t i = 0; i < kQuarter; ++i) {
                const double v = mono[q * kQuarter + i];
                energy += v * v;
                const double hann =
                    0.5 - 0.5 * std::cos(2.0 * 3.14159265358979323846 *
                                         static_cast<double>(i) /
                                         static_cast<double>(kQuarter - 1));
                re[i] = v * hann;
                im[i] = 0.0;
            }
            qrms[q] = std::sqrt(energy / static_cast<double>(kQuarter));
            qfeat[q].fill(0.0f);
            if (qrms[q] < 0.0015) continue; // Near-silence.
            fft_inplace(re, im, false);
            double bands[kBands];
            double mean = 0;
            for (int b = 0; b < kBands; ++b) {
                const int lo = bins[b];
                const int hi = std::max(bins[b + 1], lo + 1);
                double sum = 0;
                for (int bin = lo; bin < hi && bin <= static_cast<int>(kQuarter / 2); ++bin)
                    sum += std::sqrt(re[static_cast<size_t>(bin)] *
                                         re[static_cast<size_t>(bin)] +
                                     im[static_cast<size_t>(bin)] *
                                         im[static_cast<size_t>(bin)]);
                bands[b] = std::log1p(sum / (hi - lo) * 40.0);
                mean += bands[b];
            }
            mean /= kBands;
            double norm = 0;
            for (int b = 0; b < kBands; ++b) {
                bands[b] -= mean;
                norm += bands[b] * bands[b];
            }
            norm = std::sqrt(norm);
            if (norm < 1e-9) continue;
            for (int b = 0; b < kBands; ++b)
                qfeat[q][static_cast<size_t>(b)] =
                    static_cast<float>(bands[b] / norm);
        }
    }
    // Source-window features: 4 quarters concatenated, normalized.
    const size_t nwindows = nquarters >= 4 ? nquarters - 3 : 0;
    std::vector<std::array<float, 4 * kBands>> winfeat(nwindows);
    for (size_t w = 0; w < nwindows; ++w) {
        double norm = 0;
        for (int i = 0; i < 4; ++i)
            for (int b = 0; b < kBands; ++b) {
                const float v =
                    qfeat[w + static_cast<size_t>(i)][static_cast<size_t>(b)];
                winfeat[w][static_cast<size_t>(i * kBands + b)] = v;
                norm += static_cast<double>(v) * v;
            }
        norm = std::sqrt(norm);
        if (norm > 1e-9)
            for (float& v : winfeat[w])
                v = static_cast<float>(v / norm);
    }

    // Box-decimated mono (x8) for shift screening.
    const size_t mono8_len = total / 8;
    std::vector<float> mono8(mono8_len, 0.0f);
    for (size_t i = 0; i < mono8_len; ++i) {
        double sum = 0;
        for (int k = 0; k < 8; ++k) sum += mono[i * 8 + k];
        mono8[i] = static_cast<float>(sum * 0.125);
    }
    auto corr_at_lag = [&](size_t target_start, size_t quarter_off,
                           int64_t lag) -> double {
        // Full-rate mono correlation over one quarter at an exact lag.
        const int64_t src =
            static_cast<int64_t>(target_start + quarter_off) - lag;
        if (src < 0 ||
            src + static_cast<int64_t>(kQuarter) >
                static_cast<int64_t>(total))
            return 0.0;
        double num = 0, ea = 0, eb = 0;
        for (size_t i = 0; i < kQuarter; ++i) {
            const double a = mono[target_start + quarter_off + i];
            const double b = mono[static_cast<size_t>(src) + i];
            num += a * b;
            ea += a * a;
            eb += b * b;
        }
        if (ea <= 0 || eb <= 0) return 0.0;
        return num / std::sqrt(ea * eb);
    };

    // Retrieval + screening per target block.
    std::vector<std::pair<double, size_t>> scored;
    scored.reserve(nwindows);
    for (size_t block = 1; block < nblocks; ++block) {
        const size_t tstart = block * kBlock;
        const auto& target = winfeat[block * 4];
        bool target_zero = true;
        for (float v : target)
            if (v != 0.0f) target_zero = false;
        if (target_zero) continue;
        scored.clear();
        for (size_t w = 0; w < nwindows; ++w) {
            const size_t sstart = w * kQuarter;
            if (sstart + kBlock > tstart) break;
            if (tstart - sstart > static_cast<size_t>(kMaxSectionLag))
                continue;
            double sim = 0;
            for (int i = 0; i < 4 * kBands; ++i)
                sim += static_cast<double>(target[static_cast<size_t>(i)]) *
                       winfeat[w][static_cast<size_t>(i)];
            if (sim >= 0.82) scored.emplace_back(sim, w);
        }
        if (scored.empty()) continue;
        std::sort(scored.begin(), scored.end(),
                  [](const auto& a, const auto& b) { return a.first > b.first; });
        // Diversity suppression: one repeat, one candidate.
        std::vector<size_t> kept_src;
        for (const auto& [sim, w] : scored) {
            (void)sim;
            const size_t sstart = w * kQuarter;
            bool near_kept = false;
            for (size_t kept : kept_src)
                if (sstart >= kept ? sstart - kept < kBlock
                                   : kept - sstart < kBlock)
                    near_kept = true;
            if (near_kept) continue;
            kept_src.push_back(sstart);
            if (kept_src.size() >= 6) break;
        }
        // Loudest half/quarter of the target block for screening.
        const size_t half_off =
            (qrms[block * 4] + qrms[block * 4 + 1] >=
             qrms[block * 4 + 2] + qrms[block * 4 + 3])
                ? 0
                : 2 * kQuarter;
        size_t loud_quarter = 0;
        for (size_t i = 1; i < 4; ++i)
            if (qrms[block * 4 + i] > qrms[block * 4 + loud_quarter])
                loud_quarter = i;
        std::vector<SectionCandidate> candidates;
        for (size_t sstart : kept_src) {
            // Coarse shift search: FFT correlation of the decimated
            // loudest target half against the decimated source span
            // widened by +-4096 samples.
            constexpr size_t kHalf = kBlock / 2;
            constexpr size_t kHalfD = kHalf / 8;         // 2048
            constexpr size_t kSpanD = (kHalf + 8192) / 8; // 3072
            constexpr size_t kFftN = 8192;
            std::vector<double> re(kFftN, 0.0), im(kFftN, 0.0);
            std::vector<double> re2(kFftN, 0.0), im2(kFftN, 0.0);
            const size_t tgt_d = (tstart + half_off) / 8;
            for (size_t i = 0; i < kHalfD; ++i)
                re2[i] = mono8[tgt_d + kHalfD - 1 - i];
            const int64_t src_base =
                static_cast<int64_t>(sstart + half_off) - 4096;
            for (size_t i = 0; i < kSpanD; ++i) {
                const int64_t pos = src_base + static_cast<int64_t>(i * 8);
                if (pos >= 0 && pos / 8 < static_cast<int64_t>(mono8_len))
                    re[i] = mono8[static_cast<size_t>(pos / 8)];
            }
            fft_inplace(re, im, false);
            fft_inplace(re2, im2, false);
            for (size_t i = 0; i < kFftN; ++i) {
                const double tr = re[i] * re2[i] - im[i] * im2[i];
                im[i] = re[i] * im2[i] + im[i] * re2[i];
                re[i] = tr;
            }
            fft_inplace(re, im, true);
            // re[kHalfD-1+o] = sum_i src[o+i]*tgt[i] for decimated
            // source offset o in [0, 1024] (shift (o-512)*8).
            std::vector<double> prefix(kSpanD + 1, 0.0);
            // Source energies from the decimated span directly.
            std::vector<double> span(kSpanD, 0.0);
            for (size_t i = 0; i < kSpanD; ++i) {
                const int64_t pos = src_base + static_cast<int64_t>(i * 8);
                if (pos >= 0 && pos / 8 < static_cast<int64_t>(mono8_len))
                    span[i] = mono8[static_cast<size_t>(pos / 8)];
                prefix[i + 1] = prefix[i] + span[i] * span[i];
            }
            double tgt_energy = 0;
            for (size_t i = 0; i < kHalfD; ++i) {
                const double v = mono8[tgt_d + i];
                tgt_energy += v * v;
            }
            if (tgt_energy <= 0) continue;
            double best_corr = 0.0;
            int best_shift = 0;
            for (int o = 0; o <= 1024; ++o) {
                const double src_energy =
                    prefix[static_cast<size_t>(o) + kHalfD] -
                    prefix[static_cast<size_t>(o)];
                if (src_energy <= 0) continue;
                const double corr =
                    re[kHalfD - 1 + static_cast<size_t>(o)] /
                    std::sqrt(tgt_energy * src_energy);
                if (std::fabs(corr) > std::fabs(best_corr)) {
                    best_corr = corr;
                    best_shift = (o - 512) * 8;
                }
            }
            if (std::fabs(best_corr) < 0.3) continue;
            // Full-rate refinement over +-8 around the coarse shift,
            // on the loudest quarter.
            const int64_t coarse_lag = static_cast<int64_t>(tstart) -
                                       static_cast<int64_t>(sstart) -
                                       best_shift;
            double refined_corr = 0.0;
            int64_t refined_lag = coarse_lag;
            for (int64_t d = -8; d <= 8; ++d) {
                const double corr = corr_at_lag(
                    tstart, loud_quarter * kQuarter, coarse_lag + d);
                if (std::fabs(corr) > std::fabs(refined_corr)) {
                    refined_corr = corr;
                    refined_lag = coarse_lag + d;
                }
            }
            if (std::fabs(refined_corr) < 0.5 ||
                refined_lag < kMinTemplateLag ||
                refined_lag > kMaxSectionLag)
                continue;
            candidates.push_back(
                {static_cast<int>(refined_lag), refined_corr});
        }
        std::sort(candidates.begin(), candidates.end(),
                  [](const SectionCandidate& a, const SectionCandidate& b) {
                      return std::fabs(a.corr) > std::fabs(b.corr);
                  });
        std::vector<SectionCandidate> kept;
        for (const SectionCandidate& cand : candidates) {
            bool near_kept = false;
            for (const SectionCandidate& other : kept)
                if (std::abs(cand.lag - other.lag) <= 4096)
                    near_kept = true;
            if (!near_kept) kept.push_back(cand);
            if (kept.size() >= 3) break;
        }
        graph.by_block[block] = std::move(kept);
    }
    // Diagonal propagation (COPY continuation): offer the previous
    // block's best lag to this block when retrieval missed it.
    for (size_t block = 2; block < nblocks; ++block) {
        const auto& prev = graph.by_block[block - 1];
        if (prev.empty() || std::fabs(prev.front().corr) < 0.75)
            continue;
        const int lag = prev.front().lag;
        const size_t tstart = block * kBlock;
        if (static_cast<int64_t>(tstart) - lag < 0) continue;
        bool present = false;
        for (const SectionCandidate& cand : graph.by_block[block])
            if (std::abs(cand.lag - lag) <= 4096) present = true;
        if (present) continue;
        size_t loud_quarter = 0;
        for (size_t i = 1; i < 4; ++i)
            if (qrms[block * 4 + i] > qrms[block * 4 + loud_quarter])
                loud_quarter = i;
        const double corr =
            corr_at_lag(tstart, loud_quarter * kQuarter, lag);
        if (std::fabs(corr) >= 0.5)
            graph.by_block[block].push_back({lag, corr});
    }
    return graph;
}

// ---------------------------------------------------------------------------
// Gain-trend lane (B14, docs/EXTREME.md). The screening probe's de-decay
// transform y[n] = x[n]*exp(+a*n/N) with LPC fit in the flattened domain
// and residuals mapped back is algebraically an exponentially
// time-weighted OLS fit of the ordinary LPC coefficients (weights
// exp(2*a*n/N) over the segment) plus a per-lag taper exp(-a*(i+1)/N):
// minimizing sum_n exp(2*a*n/N) (x[n] - sum_i c_i x[n-1-i])^2 is OLS on
// y with coefficients d_i = c_i*exp(a*(i+1)/N). The weighted fit prices
// relative prediction error across an amplitude trend instead of letting
// the loudest part of a long leaf dominate the unweighted fit, which is
// what the entropy coder (local-scale contexts) actually charges for.
// Because the result is just different quantized coefficients in the
// existing leaf header, the lane needs no format change, no charged
// parameter and no decode cost: variants of the incumbent leaf (same
// kind/order/shift/cascade, refit coefficients) are screened by
// partitioned-Rice size of the primary residuals and the best few are
// admitted only by complete exact coded size against the full stack, so
// the lane can never enlarge a file or crowd out a portfolio trial.
// A local-energy-weighted refit (the nonparametric form of the same
// relative-error objective) was trialled in the same pool and never
// screened into the exact trials; it is not shipped. Encoder-only
// floating point; the decoder sees ordinary coefficients.
// ---------------------------------------------------------------------------

// OLS on a double signal y indexed [base, hi), rows [begin, hi),
// features y[n-1-i]. Lag-prefix Gram construction, O(len*order), the
// double analogue of ols_coefficients.
bool ols_double(const std::vector<double>& y, size_t base, size_t begin,
                size_t hi, int order, std::vector<double>& coeffs) {
    if (order < 1 || begin < base + static_cast<size_t>(order) ||
        hi <= begin + 8)
        return false;
    const size_t lo = begin - static_cast<size_t>(order);
    const size_t span = hi - lo;
    // prefix[d][m] = sum_{t<m} y[lo+t] * y[lo+t+d], d = 0..order.
    std::vector<double> prefix(static_cast<size_t>(order + 1) * (span + 1),
                               0.0);
    for (int d = 0; d <= order; ++d) {
        double* pref = prefix.data() + static_cast<size_t>(d) * (span + 1);
        for (size_t m = 0; m < span; ++m) {
            const size_t idx = lo + m;
            const double term =
                idx + static_cast<size_t>(d) < hi
                    ? y[idx - base] * y[idx + static_cast<size_t>(d) - base]
                    : 0.0;
            pref[m + 1] = pref[m] + term;
        }
    }
    auto lag_sum = [&](int d, size_t m_begin, size_t m_end) {
        const double* pref =
            prefix.data() + static_cast<size_t>(d) * (span + 1);
        return pref[m_end - lo] - pref[m_begin - lo];
    };
    std::vector<std::vector<double>> matrix(
        static_cast<size_t>(order),
        std::vector<double>(static_cast<size_t>(order), 0.0));
    std::vector<double> rhs(static_cast<size_t>(order), 0.0);
    for (int i = 0; i < order; ++i) {
        rhs[static_cast<size_t>(i)] =
            lag_sum(i + 1, begin - 1 - static_cast<size_t>(i),
                    hi - 1 - static_cast<size_t>(i));
        for (int j = 0; j < order; ++j) {
            const int d = i >= j ? i - j : j - i;
            const int later = std::max(i, j);
            matrix[static_cast<size_t>(i)][static_cast<size_t>(j)] =
                lag_sum(d, begin - 1 - static_cast<size_t>(later),
                        hi - 1 - static_cast<size_t>(later));
        }
    }
    double trace = 0;
    for (int i = 0; i < order; ++i)
        trace += matrix[static_cast<size_t>(i)][static_cast<size_t>(i)];
    const double lambda = trace / static_cast<double>(order) * 1e-7 + 1.0;
    for (int i = 0; i < order; ++i)
        matrix[static_cast<size_t>(i)][static_cast<size_t>(i)] += lambda;
    return solve_linear(matrix, rhs, coeffs);
}

// Joint OLS on double signals for kind 5: own history (order taps on y)
// plus 8 cross taps on ry at lags 0..7, rows [begin, hi). Every Gram
// block is a lag/shift prefix sum, so the cost stays O(len*order)
// instead of joint_ols_coefficients' O(len*p^2).
bool joint_ols_double(const std::vector<double>& y,
                      const std::vector<double>& ry, size_t base,
                      size_t begin, size_t hi, int order,
                      std::vector<double>& coeffs) {
    const int cross = 8;
    const int p = order + cross;
    // The prefix window starts max(order, cross-1) before begin:
    // the reference Gram reads ry[n-j] for j up to cross-1 at rows
    // n >= begin, so its range sums start at begin-(cross-1),
    // which precedes begin-order once DDS has stepped a kind-5
    // incumbent below order 7. With lo = begin-order that range
    // start underflowed the prefix row (ASan heap-buffer-overflow,
    // CI sanitizers round_trips 2026-12-19). The caller must
    // materialize history back to lo (base <= lo).
    const size_t history =
        static_cast<size_t>(std::max(order, cross - 1));
    const size_t lo = begin > history ? begin - history : 0;
    if (order < 1 || base > lo ||
        begin < base + static_cast<size_t>(order) || hi <= begin + 64)
        return false;
    const size_t span = hi - lo;
    // Shift prefixes: for shift t, pref[m] = sum_{s<m} u[lo+s]*v[lo+s+t]
    // with out-of-range terms zero. Own lags d=0..order (u=v=y), ref
    // lags d=0..cross (u=v=ry), cross shifts t=-cross..order (u=y,v=ry).
    auto build = [&](const std::vector<double>& u,
                     const std::vector<double>& v, int t_min, int t_max) {
        const int count = t_max - t_min + 1;
        std::vector<double> pref(static_cast<size_t>(count) * (span + 1),
                                 0.0);
        for (int t = t_min; t <= t_max; ++t) {
            double* row =
                pref.data() + static_cast<size_t>(t - t_min) * (span + 1);
            for (size_t m = 0; m < span; ++m) {
                const int64_t idx = static_cast<int64_t>(lo + m);
                const int64_t jdx = idx + t;
                double term = 0.0;
                if (jdx >= static_cast<int64_t>(base) &&
                    jdx < static_cast<int64_t>(hi))
                    term = u[static_cast<size_t>(idx) - base] *
                           v[static_cast<size_t>(jdx) - base];
                row[m + 1] = row[m] + term;
            }
        }
        return pref;
    };
    const std::vector<double> own_pref = build(y, y, 0, order);
    const std::vector<double> ref_pref = build(ry, ry, 0, cross);
    const std::vector<double> cross_pref = build(y, ry, -cross, order);
    auto range_sum = [&](const std::vector<double>& pref, int t, int t_min,
                         size_t m_begin, size_t m_end) {
        const double* row =
            pref.data() + static_cast<size_t>(t - t_min) * (span + 1);
        return row[m_end - lo] - row[m_begin - lo];
    };
    std::vector<std::vector<double>> gram(
        static_cast<size_t>(p),
        std::vector<double>(static_cast<size_t>(p), 0.0));
    std::vector<double> rhs(static_cast<size_t>(p), 0.0);
    for (int i = 0; i < order; ++i) {
        rhs[static_cast<size_t>(i)] =
            range_sum(own_pref, i + 1, 0, begin - 1 - static_cast<size_t>(i),
                      hi - 1 - static_cast<size_t>(i));
        for (int j = 0; j < order; ++j) {
            const int d = i >= j ? i - j : j - i;
            const int later = std::max(i, j);
            gram[static_cast<size_t>(i)][static_cast<size_t>(j)] = range_sum(
                own_pref, d, 0, begin - 1 - static_cast<size_t>(later),
                hi - 1 - static_cast<size_t>(later));
        }
        for (int j = 0; j < cross; ++j) {
            // sum_n y[n-1-i] * ry[n-j]; m = n-1-i, shift 1+i-j.
            const double v = range_sum(cross_pref, 1 + i - j, -cross,
                                       begin - 1 - static_cast<size_t>(i),
                                       hi - 1 - static_cast<size_t>(i));
            gram[static_cast<size_t>(i)][static_cast<size_t>(order + j)] = v;
            gram[static_cast<size_t>(order + j)][static_cast<size_t>(i)] = v;
        }
    }
    for (int j = 0; j < cross; ++j) {
        // sum_n y[n] * ry[n-j]: m = n, shift -j.
        rhs[static_cast<size_t>(order + j)] =
            range_sum(cross_pref, -j, -cross, begin, hi);
        for (int k = 0; k < cross; ++k) {
            const int d = j >= k ? j - k : k - j;
            const int later = std::max(j, k);
            // Rows n < later have a negative reference index (zero
            // term in the prefix), so clamp the range start at 0
            // (== lo whenever the clamp engages) instead of
            // underflowing when begin < later.
            const size_t start =
                begin > static_cast<size_t>(later)
                    ? begin - static_cast<size_t>(later)
                    : 0;
            gram[static_cast<size_t>(order + j)]
                [static_cast<size_t>(order + k)] =
                range_sum(ref_pref, d, 0, std::max(start, lo),
                          hi - static_cast<size_t>(later));
        }
    }
    double trace = 0;
    for (int i = 0; i < p; ++i)
        trace += gram[static_cast<size_t>(i)][static_cast<size_t>(i)];
    const double lambda = trace / static_cast<double>(p) * 1e-7 + 1.0;
    for (int i = 0; i < p; ++i)
        gram[static_cast<size_t>(i)][static_cast<size_t>(i)] += lambda;
    return solve_linear(gram, rhs, coeffs);
}

struct GainTrendVariant {
    PredictorSpec spec;
    size_t screen_bits = SIZE_MAX;
};

// Partitioned-Rice size of primary residuals (1024-sample blocks, the
// screening metric of docs/EXTREME.md B14) plus coefficient header bits.
size_t gain_trend_screen_bits(const std::vector<int64_t>& residuals,
                              const PredictorSpec& spec) {
    size_t bits = 0;
    for (int32_t q : spec.coeffs) {
        const uint64_t mag = q >= 0 ? static_cast<uint64_t>(q)
                                    : static_cast<uint64_t>(-(q + 1)) + 1;
        const int mag_bits = std::bit_width(mag);
        bits += 3 + 2 * static_cast<size_t>(mag_bits > 0 ? mag_bits - 1 : 0);
    }
    for (int32_t q : spec.cross_coeffs) {
        const uint64_t mag = q >= 0 ? static_cast<uint64_t>(q)
                                    : static_cast<uint64_t>(-(q + 1)) + 1;
        const int mag_bits = std::bit_width(mag);
        bits += 3 + 2 * static_cast<size_t>(mag_bits > 0 ? mag_bits - 1 : 0);
    }
    const size_t block = 1024;
    for (size_t begin = 0; begin < residuals.size(); begin += block) {
        const size_t count = std::min(block, residuals.size() - begin);
        int k = 0;
        bits += 5 + best_rice_bits(residuals.data() + begin, count, k);
    }
    return bits;
}

// Refit variants of the incumbent leaf under exponential gain-trend
// weights (total trend in dB over the segment, both signs: positive
// emphasizes the segment end, negative the start). Same
// kind/order/shift/cascade; only the quantized coefficients change.
std::vector<GainTrendVariant> gain_trend_variants(
    const std::vector<int64_t>& stream, size_t offset, size_t len,
    const PredictorSpec& incumbent,
    const std::vector<int64_t>* reference) {
    std::vector<GainTrendVariant> out;
    const int order = incumbent.order;
    if (order < 1 || len < 8192) return out;
    if (incumbent.kind != 3 && incumbent.kind != 4 &&
        incumbent.kind != 5 && incumbent.kind != 6 &&
        incumbent.kind != 7)
        return out;
    if (incumbent.kind == 5 && !reference) return out;
    if (incumbent.kind == 6 && !incumbent.synth_blocks) return out;
    const size_t hi = offset + len;
    const size_t begin = std::max(offset, static_cast<size_t>(order));
    // Kind 5 cross taps read the reference up to 7 samples before
    // the first fitted row, so its window starts max(order, 7)
    // before begin (joint_ols_double requires base at or before
    // that start); other kinds need only their own order of
    // history. Clamped at 0 for segments at the stream start.
    const size_t history = static_cast<size_t>(
        incumbent.kind == 5 ? std::max(order, 7) : order);
    const size_t base = begin > history ? begin - history : 0;
    if (hi <= begin + 64) return out;
    // Signal the incumbent LPC predicts: the stream itself (kinds 3/5),
    // the pitch/template correction (kinds 4/7, zero before the lag as
    // in candidate generation; section-history leaves read their
    // materialized template/x-prefix through template_at/stream_x_at,
    // exactly as compute_residuals does), or the synth-model residual
    // (kind 6, plain stream history before the segment, as in
    // compute_residuals).
    std::vector<double> signal(hi - base, 0.0);
    if (incumbent.kind == 4 || incumbent.kind == 7) {
        const size_t lag = static_cast<size_t>(incumbent.pitch_lag);
        for (size_t n = base; n < hi; ++n) {
            if (!incumbent.template_values && n < lag) continue;
            signal[n - base] =
                static_cast<double>(stream_x_at(
                    incumbent, stream, offset, static_cast<int64_t>(n))) -
                static_cast<double>(floor_div_pow2(
                    static_cast<int64_t>(incumbent.pitch_gain_q10) *
                            template_at(incumbent, stream, offset,
                                        static_cast<int64_t>(n)) +
                        512,
                    10));
        }
    } else if (incumbent.kind == 6) {
        const std::vector<int64_t> model = synth_model_segment(
            incumbent.synth_block, *incumbent.synth_blocks, len);
        for (size_t n = base; n < hi; ++n)
            signal[n - base] = static_cast<double>(
                stream[n] - (n >= offset ? model[n - offset] : 0));
    } else {
        for (size_t n = base; n < hi; ++n)
            signal[n - base] = static_cast<double>(stream[n]);
    }
    std::vector<double> ref_signal;
    if (incumbent.kind == 5) {
        ref_signal.assign(hi - base, 0.0);
        for (size_t n = base; n < hi && n < reference->size(); ++n)
            ref_signal[n - base] = static_cast<double>((*reference)[n]);
    }

    auto make_variant = [&](const std::vector<double>& y,
                            const std::vector<double>& ry, double taper_a) {
        std::vector<double> coeffs;
        const bool ok =
            incumbent.kind == 5
                ? joint_ols_double(y, ry, base, begin, hi, order, coeffs)
                : ols_double(y, base, begin, hi, order, coeffs);
        if (!ok) return;
        // Map fitted coefficients back to the original domain: own tap
        // i scales by exp(-a*(i+1)/len), cross tap j by exp(-a*j/len).
        {

            const double step =
                std::exp(-taper_a / static_cast<double>(len));
            double scale = step;
            for (int i = 0; i < order; ++i) {
                coeffs[static_cast<size_t>(i)] *= scale;
                scale *= step;
            }
            scale = 1.0;
            for (size_t j = order; j < coeffs.size(); ++j) {
                coeffs[j] *= scale;
                scale *= step;
            }
        }
        GainTrendVariant variant;
        variant.spec = incumbent;
        variant.spec.cached_residuals.reset();
        std::vector<double> own(coeffs.begin(), coeffs.begin() + order);
        if (!quantize_coefficients(own, incumbent.shift,
                                   variant.spec.coeffs))
            return;
        if (incumbent.kind == 5) {
            std::vector<double> cross(coeffs.begin() + order, coeffs.end());
            if (!quantize_coefficients(cross, incumbent.shift,
                                       variant.spec.cross_coeffs))
                return;
            int64_t combined = 0;
            for (int32_t q : variant.spec.coeffs)
                combined += q >= 0 ? q : -static_cast<int64_t>(q);
            for (int32_t q : variant.spec.cross_coeffs)
                combined += q >= 0 ? q : -static_cast<int64_t>(q);
            if (combined > (64ll << incumbent.shift) ||
                combined > (1 << 22))
                return;
        }
        if (variant.spec.coeffs == incumbent.coeffs &&
            variant.spec.cross_coeffs == incumbent.cross_coeffs)
            return;
        const std::vector<int64_t>& residuals = compute_residuals(
            stream, offset, len, variant.spec, reference);
        variant.screen_bits =
            gain_trend_screen_bits(residuals, variant.spec);
        out.push_back(std::move(variant));
    };

    // Exponential gain-trend grid. The screening probe's chosen decay
    // sat at its +-12 dB grid edge in over half the blocks, and exact
    // in-codec trials kept improving as the grid widened (Rosevere
    // 262144-sample crop at effort 6: -0.64% at +-36 dB, -1.28% at
    // +-60, -1.56% at +-120), so the grid runs to +-120 dB. At the
    // extremes the weight ratio across the segment is enormous and
    // the fit effectively prices one end of the leaf -- a subset fit
    // that keeps cascade continuity, unlike a split.
    static constexpr double kDecayDbGrid[] = {
        -120, -90, -60, -48, -36, -24, -18, -12, -8,  -5.5, -3.5, -2,
        2,    3.5, 5.5, 8,   12,  18,  24,  36,  48,  60,   90,   120};
    std::vector<double> y(signal.size()), ry(ref_signal.size());
    for (double decay_db : kDecayDbGrid) {
        const double a = decay_db * std::log(10.0) / 20.0;
        const double step = std::exp(a / static_cast<double>(len));
        double gain = std::exp(a * (static_cast<double>(base) -
                                     static_cast<double>(offset)) /
                               static_cast<double>(len));
        for (size_t i = 0; i < signal.size(); ++i) {
            y[i] = signal[i] * gain;
            if (!ry.empty()) ry[i] = ref_signal[i] * gain;
            gain *= step;
        }
        make_variant(y, ry, a);
    }
    std::sort(out.begin(), out.end(),
              [](const GainTrendVariant& a, const GainTrendVariant& b) {
                  return a.screen_bits < b.screen_bits;
              });
    return out;
}

SegmentResult encode_segment(const std::vector<int64_t>& stream, size_t offset,
                             size_t len, int stream_bits,
                             const EffortParams& params, int depth,
                             const std::vector<int64_t>* reference = nullptr,
                             const ResidualDumpContext* dump_context = nullptr,
                             const CrossResiduals* cross = nullptr,
                             const PredictorSpec* warm = nullptr,
                             const PredictorSpec* prev_lpc = nullptr);

// Encodes one segment tree node, returning the smallest complete encoding.
// When dump_context is non-null, the winning leaf/leaves are also
// recorded for the residual dump; losing trials are discarded with
// their bitstreams, so the dump always describes the published file.
SegmentResult encode_segment_search(const std::vector<int64_t>& stream, size_t offset, size_t len,
                             int stream_bits, const EffortParams& params, int depth,
                             const std::vector<int64_t>* reference = nullptr,
                             const ResidualDumpContext* dump_context = nullptr,
                             const CrossResiduals* cross = nullptr,
                             const PredictorSpec* warm = nullptr,
                             const PredictorSpec* prev_lpc = nullptr) {
    // A warm-start spec may carry the coefficient-inheritance
    // flag from the leaf it won; outside that leaf's predecessor
    // context the flag is meaningless and must not leak into
    // derived candidates (their coefficients are written out).
    PredictorSpec warm_storage;
    if (warm && warm->inherit_coeffs) {
        warm_storage = *warm;
        warm_storage.inherit_coeffs = false;
        warm = &warm_storage;
    }
    std::vector<PredictorSpec> specs =
        candidate_specs(stream, offset, len, params, depth, reference, stream_bits);
    std::vector<std::pair<size_t, size_t>> ranked; // (estimate, spec index)
    for (size_t i = 0; i < specs.size(); ++i)
        ranked.emplace_back(
            estimate_leaf_bits(stream, offset, len, stream_bits, specs[i], reference), i);
    std::sort(ranked.begin(), ranked.end());
    bool gpu_extra_base = false;
    if (params.try_nlms) {
        // NLMS variants only for the best few base predictors: trialling a
        // cascade on every candidate costs far more than it can save.
        // Optional accelerator: GPU candidate-energy ranking over the
        // LPC bases nominates one extra NLMS base at the segment-tree
        // top. It only widens the portfolio (exact trials grow by one
        // below); empty GPU result = pure CPU selection.
        size_t gpu_base = SIZE_MAX;
        if (params.accelerator && depth + params.depth_offset == 0 && len >= 4096) {
            std::vector<size_t> lpc_indices;
            std::vector<std::vector<float>> candidates;
            uint32_t max_order = 0;
            for (size_t i = 0; i < specs.size(); ++i) {
                if (specs[i].kind != 3) continue;
                lpc_indices.push_back(i);
                max_order = std::max(max_order, static_cast<uint32_t>(specs[i].order));
                std::vector<float> coeffs;
                const float scale = 1.0f / static_cast<float>(1 << specs[i].shift);
                for (int32_t q : specs[i].coeffs)
                    coeffs.push_back(static_cast<float>(q) * scale);
                candidates.push_back(std::move(coeffs));
            }
            if (candidates.size() >= 2 && max_order >= 1 && max_order <= 32) {
                const std::vector<uint32_t> energies =
                    params.accelerator->candidate_energy(
                        stream.data() + offset, len, candidates, max_order);
                if (energies.size() == candidates.size()) {
                    size_t winner = 0;
                    for (size_t i = 1; i < energies.size(); ++i)
                        if (energies[i] < energies[winner]) winner = i;
                    gpu_base = lpc_indices[winner];
                }
            }
        }
        std::vector<PredictorSpec> variants;
        int added = 0;
        bool gpu_added = gpu_base == SIZE_MAX;
        for (const auto& [estimate, index] : ranked) {
            (void)estimate;
            if (added >= params.nlms_bases && gpu_added) break;
            if (specs[index].kind < 2 || specs[index].kind == 6) continue;
            const bool is_gpu_base = index == gpu_base;
            if (added >= params.nlms_bases && !is_gpu_base) continue;
            if (is_gpu_base && added >= params.nlms_bases) gpu_extra_base = true;
            for (auto [order, mu] :
                 {std::pair{8, 4096}, std::pair{16, 2048}, std::pair{16, 4096},
                  std::pair{16, 8192}, std::pair{32, 4096}, std::pair{64, 2048}, std::pair{128, 1024}, std::pair{128, 2048}, std::pair{256, 512}, std::pair{256, 1024}}) {
                if (order > params.nlms_max_order) continue;
                // Large orders only on long segments (gate depth is
                // length-based, see segment_gate_depth): short leaves
                // cannot amortize adaptation, and encoder time
                // explodes (Beethoven effort 6 was 6.5 min/20 s).
                if (order > 64 && depth > 2) continue;
                if (order > 32 && depth > 4) continue;
                PredictorSpec variant = specs[index];
                variant.use_nlms = true;
                variant.nlms_order = order;
                variant.nlms_mu_q14 = mu;
                variants.push_back(variant);
            }
            for (auto [o1, m1, o2, m2] :
                 {std::tuple{128, 1024, 32, 2048}, std::tuple{64, 2048, 64, 1024}}) {
                PredictorSpec variant = specs[index];
                variant.use_nlms = true;
                variant.nlms_order = o1;
                variant.nlms_mu_q14 = m1;
                variant.use_nlms2 = true;
                variant.nlms2_order = o2;
                variant.nlms2_mu_q14 = m2;
                variants.push_back(variant);
                if (params.nlms_max_order >= 128 && depth <= 2 && o1 == 128) {
                    // Sweep 2026-12-15 (effort 6, single-variant):
                    // 256/8 best on pop (890,436 vs 890,665 for 128/16)
                    // and Haydn (2,649,215 vs 2,652,611). Offering both
                    // crowded exact candidates and lost (pop 890,526).
                    PredictorSpec ss = variant;
                    ss.use_signsign = true;
                    ss.signsig_order = 256;
                    ss.signsig_step = 8;
                    variants.push_back(ss);
                }
            }
            if (params.nlms_max_order < 128 && depth <= 2) {
                // Effort 5: smaller sign-sign third stage on a single
                // NLMS-32 first stage (no second NLMS stage).
                // Measured 2026-12-15 effort 5: pop 894,199 -> 893,201
                // (-0.11%), Komiku/Monplaisir unchanged, ~+10% time.
                // 64/8 lost on pop (+163, exact-candidate crowding);
                // 256/8 won pop (-0.38%) but lost Komiku (+35).
                PredictorSpec ss = specs[index];
                ss.use_nlms = true;
                ss.nlms_order = 32;
                ss.nlms_mu_q14 = 4096;
                ss.use_signsign = true;
                ss.signsig_order = 128;
                ss.signsig_step = 8;
                variants.push_back(ss);
            }
            if (is_gpu_base) gpu_added = true;
            if (!is_gpu_base || added < params.nlms_bases) ++added;
        }
        for (const PredictorSpec& variant : variants) {
            ranked.emplace_back(
                estimate_leaf_bits(stream, offset, len, stream_bits, variant, reference),
                specs.size());
            specs.push_back(variant);
        }
        std::sort(ranked.begin(), ranked.end());
    }

    SegmentResult best_leaf;
    size_t best_bits = SIZE_MAX;
    PredictorSpec best_spec; // Spec of the incumbent leaf (archival
                             // long sign-sign trials derive from it).
    bool have_best_spec = false;
    // A GPU-nominated extra base also gets one extra exact trial, so
    // widening the portfolio cannot crowd out a CPU-selected trial.
    const size_t exact_count = std::min<size_t>(
        ranked.size(),
        static_cast<size_t>(params.exact_candidates) + (gpu_extra_base ? 1 : 0));
    // Mode-3 (bundle/mlp) and bundled C4/C5 trials run only on
    // the final incumbent leaf (run_mode3_final / run_bundled
    // below), not on every exact candidate: they are the most
    // expensive entropy trials per leaf, and candidate ranking by
    // non-mode-3 size differs from mode-3-inclusive ranking only
    // second-order. Exact admission is preserved: the incumbent
    // is re-encoded with the trials offered and kept only if
    // strictly smaller.
    auto try_exact = [&](const PredictorSpec& spec,
                         bool with_mode3 = false,
                         bool bundled = false) {
        BitWriter w;
        w.write_bit(0); // Not split.
        EntropyMeta meta = params.entropy_meta;
        meta.depth = depth + params.depth_offset;
        int entropy_mode = -1;
        const int method = write_leaf(
            w, stream, offset, len, stream_bits, spec,
            params.allow_arith, reference, cross, meta,
            with_mode3 ? params.entropy_effort : 0, bundled,
            &entropy_mode);
        if (w.bit_count() < best_bits) {
            best_bits = w.bit_count();
            best_spec = spec;
            best_spec.cached_residuals.reset();
            have_best_spec = true;
            best_leaf.writer = std::move(w);
            best_leaf.used_section_history = spec.uses_section_history;
            best_leaf.records.clear();
            best_leaf.winning_spec = best_spec;
            best_leaf.has_winning_spec = true;
            best_leaf.winning_len = len;
            if (spec.kind == 3 || spec.kind == 4 || spec.kind == 5 ||
                spec.kind == 7) {
                best_leaf.last_lpc_spec = spec;
                best_leaf.has_last_lpc = true;
            } else {
                best_leaf.has_last_lpc = false;
            }
            if (dump_context) {
                ResidualDumpRecord record;
                record.context = *dump_context;
                record.segment_offset = offset;
                record.segment_len = len;
                record.depth = depth + dump_context->depth_offset;
                record.spec = spec;
                record.spec.cached_residuals.reset();
                record.entropy_method = method;
                record.entropy_mode = entropy_mode;
                if (spec.kind == 1) {
                    // Verbatim: the coded values are the stream itself.
                    record.coded_residuals.assign(stream.begin() + offset,
                                                  stream.begin() + offset + len);
                } else if (spec.kind >= 2) {
                    record.warmup = warmup_count(spec, offset, len);
                    record.warmup_values.assign(
                        stream.begin() + offset,
                        stream.begin() + offset + record.warmup);
                    record.primary_residuals =
                        compute_residuals(stream, offset, len, spec, reference);
                    record.coded_residuals =
                        apply_nlms_encode(record.primary_residuals, spec);
                }
                best_leaf.records.push_back(std::move(record));
            }
        }
    };
    auto run_mode3_final = [&]() {
        if (params.entropy_effort >= 5 && have_best_spec)
            try_exact(best_spec, true);
    };
    for (size_t i = 0; i < exact_count; ++i) {
        if (i > 0 && ranked[i].first > best_bits + best_bits / 12) break;
        try_exact(specs[ranked[i].second]);
    }
    // Kind 6 synth specs are exact-trialled as extras (like DDS), so
    // the lane can never crowd a portfolio candidate out of its trial.
    for (size_t i = 0; i < specs.size(); ++i) {
        if (specs[i].kind != 6) continue;
        bool tried = false;
        for (size_t j = 0; j < exact_count; ++j)
            if (ranked[j].second == i) tried = true;
        if (!tried) try_exact(specs[i]);
    }
    // Gain-trend refit trials (B14): additive exact trials derived
    // from the incumbent leaf, run once the leaf is final (after
    // DDS/fine-mu/coefficient descent, and before the effort-9
    // split-acceptance comparison) so they compete with the fully
    // searched stack and can never crowd out a portfolio candidate.
    // Variants are screened by primary-residual partitioned-Rice
    // size; only the best few pay a complete exact encode.
    bool gain_trend_done = false;
    auto run_gain_trend = [&]() {
        if (gain_trend_done || !params.try_gain_trend ||
            !have_best_spec || len < 8192)
            return;
        gain_trend_done = true;
        const PredictorSpec incumbent = best_spec;
        std::vector<GainTrendVariant> variants = gain_trend_variants(
            stream, offset, len, incumbent, reference);
        if (variants.empty()) return;
        const size_t exact_trials =
            std::min<size_t>(variants.size(), 5);
        for (size_t i = 0; i < exact_trials; ++i) {
            BitWriter w;
            w.write_bit(0); // Not split.
            EntropyMeta meta = params.entropy_meta;
            meta.depth = depth + params.depth_offset;
            write_leaf(w, stream, offset, len, stream_bits,
                       variants[i].spec, params.allow_arith, reference,
                       cross, meta, 0);
            if (w.bit_count() < best_bits) try_exact(variants[i].spec);
        }
    };
    // Bundled C4/C5 exact trial (effort >= 5): re-encode the
    // incumbent leaf with the C4/C5 bundle offered (mode 3 also
    // trialled, so admission is against the mode-3 incumbent);
    // write_residuals
    // admits it only when strictly smaller than every other method,
    // and try_exact only replaces the incumbent when smaller, so
    // this is a pure additive trial on the final leaf. Run at leaf
    // return points only (not at internal nodes whose split wins),
    // bounding the screening cost to final leaves.
    bool bundled_done = false;
    auto run_bundled = [&]() {
        // Runs under the section-measure instrument too: the
        // instrument must replicate the file encode exactly, and
        // a lane omitted from both A/B variants still breaks the
        // measured delta whenever it wins asymmetrically (the
        // 2026-12-20 section_measure CI failure).
        if (bundled_done || !params.try_c45 ||
            !have_best_spec || best_spec.kind < 2 || len < 1024)
            return;
        bundled_done = true;
        const PredictorSpec incumbent = best_spec;
        try_exact(incumbent, true, true);
    };
    // Coefficient-inheritance exact trial (wave-6 C12, effort >= 5):
    // the incumbent leaf re-encoded as kind 3 with the previous
    // LPC-bearing leaf's coefficients (order-0 escape syntax, no
    // coefficient bits), cascade and entropy stack unchanged.
    // Held-out exact admission on effort-5 dumps: -0.29% on leaves
    // with a same-frame predecessor, -0.20% with a same-track
    // predecessor (docs/EXTREME.md "C-series deeper (wave 6)").
    // Additive final-leaf trial like run_bundled; runs under the
    // section-measure instrument too (see run_bundled). The
    // measure cache key carries prev_lpc, since this trial makes
    // a segment result depend on it.
    bool inherit_done = false;
    auto run_inherit = [&]() {
        if (inherit_done || !params.try_inherit ||
            !prev_lpc || !have_best_spec ||
            best_spec.kind < 2 || len < 1024)
            return;
        inherit_done = true;
        PredictorSpec variant = best_spec;
        variant.kind = 3;
        variant.order = prev_lpc->order;
        variant.shift = prev_lpc->shift;
        variant.coeffs = prev_lpc->coeffs;
        variant.cross_coeffs.clear();
        variant.pitch_lag = 0;
        variant.pitch_gain_q10 = 0;
        variant.synth_block = 0;
        variant.synth_blocks.reset();
        variant.section_history = false;
        variant.uses_section_history = false;
        variant.template_values.reset();
        variant.x_prefix.reset();
        variant.inherit_coeffs = true;
        variant.cached_residuals.reset();
        if (!same_spec(variant, best_spec))
            try_exact(variant, true, true);
    };
    // DDS-refined specs as extra exact trials (see
    // dds_refine_cascade), so the meta-search can only add
    // candidates, never crowd one out. Effort 8: one start (the
    // best-ranked NLMS variant), actual-depth gating like GPU
    // dispatch, bounding expensive trials per frame. Effort 9:
    // several distinct-base starts (a base without an NLMS variant
    // inherits the best variant's cascade as its starting point),
    // run at terminal segments down to 8192 samples -- the split
    // recursion below decides terminality, so DDS is not paid at
    // internal nodes whose split wins clearly.
    std::vector<PredictorSpec> long_tried;
    auto run_dds = [&](int pass) {
        const bool joint_pass = pass >= 1;
        const bool wave3_pass = pass == 2;
        const PredictorSpec* cascade_template = nullptr;
        for (const auto& [estimate, index] : ranked) {
            (void)estimate;
            if (specs[index].use_nlms) {
                cascade_template = &specs[index];
                break;
            }
        }
        if (!cascade_template) return;
        const int starts_target =
            !params.dds_extreme ? 1
            : len >= 65536      ? params.dds_starts
            : len >= 32768      ? 3
                                : 2;
        std::vector<PredictorSpec> starts;
        auto push_start = [&](PredictorSpec start) {
            if (!start.use_nlms) {
                start.use_nlms = true;
                start.nlms_order = cascade_template->nlms_order;
                start.nlms_mu_q14 = cascade_template->nlms_mu_q14;
                start.use_nlms2 = cascade_template->use_nlms2;
                start.nlms2_order = cascade_template->nlms2_order;
                start.nlms2_mu_q14 = cascade_template->nlms2_mu_q14;
                start.use_signsign = cascade_template->use_signsign;
                start.signsig_order = cascade_template->signsig_order;
                start.signsig_step = cascade_template->signsig_step;
                start.signsig_mode = cascade_template->signsig_mode;
            }
            start.cached_residuals.reset();
            for (const PredictorSpec& seen : starts)
                if (same_spec(seen, start)) return;
            starts.push_back(std::move(start));
        };
        // Warm-start: the previous segment's winning spec (same
        // stream, same frame) and, on the joint pass, the current
        // incumbent, as extra DDS starts. Cascade meta-parameters
        // and base choice persist across neighbouring segments of
        // one track far more than the portfolio ranking suggests;
        // both are additive starts, exact-admitted like every DDS
        // candidate, so they cannot enlarge the file.
        const bool warm_ok = warm && (params.joint_flags & 8) &&
                             params.dds_extreme && warm->kind >= 2 &&
                             warm->kind != 6 && !warm->template_values &&
                             (warm->kind != 5 || reference);
        if (warm_ok && !joint_pass) {
            PredictorSpec warm_spec = *warm;
            warm_spec.cached_residuals.reset();
            if (!have_best_spec || !same_spec(warm_spec, best_spec))
                try_exact(warm_spec);
        }
        if (joint_pass && have_best_spec && best_spec.kind >= 2 &&
            best_spec.kind != 6)
            push_start(best_spec);
        if (warm_ok) push_start(*warm);
        int ranked_starts = 0;
        // The joint pass deepens the search from the incumbent and
        // warm starts only; re-running every ranked start at the
        // deeper settings would multiply DDS cost for starts the
        // baseline pass already refined and exact-trialled.
        const int ranked_target =
            joint_pass && !starts.empty() ? 0 : starts_target;
        for (const auto& [estimate, index] : ranked) {
            (void)estimate;
            if (ranked_starts >= ranked_target) break;
            const PredictorSpec& candidate = specs[index];
            if (candidate.kind < 2 || candidate.kind == 6) continue;
            bool seen_base = false;
            for (const PredictorSpec& s : starts)
                if (s.kind == candidate.kind && s.order == candidate.order &&
                    s.shift == candidate.shift &&
                    s.coeffs == candidate.coeffs &&
                    s.cross_coeffs == candidate.cross_coeffs &&
                    s.pitch_lag == candidate.pitch_lag &&
                    s.pitch_gain_q10 == candidate.pitch_gain_q10)
                    seen_base = true;
            if (seen_base) continue;
            push_start(candidate);
            ++ranked_starts;
        }
        std::vector<PredictorSpec> refined_specs;
        for (const PredictorSpec& start : starts) {
            PredictorSpec refined = dds_refine_cascade(
                stream, offset, len, start, reference, params, stream_bits,
                cross, joint_pass, wave3_pass);
            bool duplicate = false;
            for (size_t i = 0; i < exact_count; ++i)
                if (same_spec(refined, specs[ranked[i].second]))
                    duplicate = true;
            for (const PredictorSpec& previous : refined_specs)
                if (same_spec(refined, previous)) duplicate = true;
            refined_specs.push_back(refined);
            if (!duplicate) try_exact(refined);
        }
        // Archival dense long sign-sign / combiner lane (effort 9
        // only): exact-flagged trials replacing the incumbent
        // leaf's sign-sign stage with a 512/1024-tap dense filter
        // or the {order/16, order/4, order} combiner. The trial
        // set covers every step the format admits at these orders
        // except dense step 8 (dense steps {1,2,4}, combiner base
        // steps {2,4,8}; the original four settings first, so the
        // screen threshold tightens as winners land and later
        // variants must beat a stronger incumbent to earn an exact
        // encode). Additive exact
        // trials like DDS itself: a variant is admitted only when
        // its complete leaf encoding is strictly smaller, so the
        // lane can never enlarge a file; its cost is encode time
        // here and 512-1344 decode MACs/sample on leaves where it
        // wins, which is why it is effort-9-only. Derived from the
        // incumbent spec so base predictor and NLMS stages are the
        // DDS-refined winners, not a portfolio guess.
        if (params.dds_extreme && have_best_spec && best_spec.use_nlms &&
            best_spec.kind >= 2) {
            const PredictorSpec incumbent = best_spec;
            for (auto [order, mode, step] :
                 {std::tuple{512, 0, 1}, std::tuple{1024, 0, 1},
                  std::tuple{512, 1, 4}, std::tuple{1024, 1, 4},
                  std::tuple{1024, 0, 2}, std::tuple{512, 0, 2},
                  std::tuple{1024, 1, 2}, std::tuple{512, 1, 2},
                  std::tuple{1024, 1, 8}, std::tuple{512, 1, 8},
                  std::tuple{1024, 0, 4}, std::tuple{512, 0, 4}}) {
                PredictorSpec variant = incumbent;
                variant.cached_residuals.reset();
                variant.use_signsign = true;
                variant.signsig_order = order;
                variant.signsig_mode = mode;
                variant.signsig_step = step;
                if (same_spec(variant, incumbent)) continue;
                bool already_tried = false;
                for (const PredictorSpec& tried : long_tried)
                    if (same_spec(variant, tried)) already_tried = true;
                if (already_tried) continue;
                long_tried.push_back(variant);
                // Cheap screen before the full exact encode: exact
                // Rice size of the variant's coded residuals. The
                // incumbent's exact bits already include bitplane
                // coding, which beats Rice by a few percent on
                // cascade leaves, so the screen admits variants
                // whose Rice size is within 6% of the incumbent;
                // acceptance is still by complete exact size.
                const std::vector<int64_t>& primary = compute_residuals(
                    stream, offset, len, variant, reference);
                int rice_k = 0;
                const size_t rice_bits = best_rice_bits(
                    apply_nlms_encode(primary, variant), rice_k);
                if (rice_bits > best_bits + best_bits / 16) continue;
                try_exact(variant);
            }
        }
    };
    // Fine-mu trials (docs/ADAPTATION.md): additive exact trials
    // derived from the incumbent leaf, stepping each NLMS stage's
    // mu to neighbouring values of the union classic+fine grid
    // (the audit's optimum sits ~0.625-0.75x the classic searched
    // value, i.e. one fine step down). Admission is by complete
    // exact size including the escape's 4 header bits, so the lane
    // can never enlarge a file or crowd out a portfolio candidate;
    // its cost is encode time. Run only once the leaf is final
    // (split exploration below has decided), at every effort that
    // trials NLMS -- DDS already steps the union grid where it
    // runs (effort >= 8), this covers effort 5-7 and non-DDS
    // leaves. (DDS keeps stepping the classic mu table: stepping
    // the union grid changed its prefix-scored search path and
    // regressed pop e8 by +498 B in exact measurement, while
    // additive trials off the DDS-refined incumbent cannot
    // regress.) Trials are screened by exact Rice size on a
    // 16384-residual prefix (scaled to the leaf; bitplane coding
    // beats Rice by a few percent on cascade leaves, so the screen
    // admits within 6.25% of the incumbent's exact bits) and only
    // the two best-screened variants earn a full exact encode --
    // full-length screening of every neighbour would cost more
    // encoder time than a ~0.1% gain justifies at effort 5-8.
    auto run_fine_mu = [&](const PredictorSpec& incumbent_in) {
        if (!have_best_spec || !incumbent_in.use_nlms ||
            incumbent_in.kind < 2 || len < 8192)
            return;
        const PredictorSpec incumbent = incumbent_in;
        auto mu_index = [](int mu) {
            for (int i = 0; i < 17; ++i)
                if (kNlmsAllMus[i] == mu) return i;
            return -1;
        };
        const int i1 = mu_index(incumbent.nlms_mu_q14);
        const int i2 = incumbent.use_nlms2
                           ? mu_index(incumbent.nlms2_mu_q14)
                           : -1;
        if (i1 < 0 || (incumbent.use_nlms2 && i2 < 0)) return;
        std::vector<std::pair<int, int>> trials; // (mu1, mu2)
        auto add_trial = [&](int d1, int d2) {
            const int j1 = i1 + d1;
            const int j2 = i2 + d2;
            if (j1 < 0 || j1 >= 17) return;
            if (incumbent.use_nlms2 && (j2 < 0 || j2 >= 17)) return;
            const std::pair<int, int> trial{
                kNlmsAllMus[j1],
                incumbent.use_nlms2 ? kNlmsAllMus[j2]
                                    : incumbent.nlms2_mu_q14};
            if (trial.first == incumbent.nlms_mu_q14 &&
                trial.second == incumbent.nlms2_mu_q14)
                return;
            for (const auto& seen : trials)
                if (seen == trial) return;
            trials.push_back(trial);
        };
        // Most likely first: one fine step down (the audit signal),
        // then two down, one up; stage 2 alone and both together.
        add_trial(-1, 0);
        add_trial(-2, 0);
        add_trial(1, 0);
        if (incumbent.use_nlms2) {
            add_trial(0, -1);
            add_trial(-1, -1);
            add_trial(0, -2);
            add_trial(-2, -2);
            add_trial(0, 1);
        }
        const std::vector<int64_t>& primary = compute_residuals(
            stream, offset, len, incumbent, reference);
        const size_t prefix_len = std::min<size_t>(primary.size(), 16384);
        const std::vector<int64_t> prefix(primary.begin(),
                                          primary.begin() + prefix_len);
        std::vector<std::pair<size_t, PredictorSpec>> screened;
        for (const auto& [mu1, mu2] : trials) {
            PredictorSpec variant = incumbent;
            variant.cached_residuals.reset();
            variant.nlms_mu_q14 = mu1;
            variant.nlms2_mu_q14 = mu2;
            int rice_k = 0;
            const size_t rice_bits = best_rice_bits(
                apply_nlms_encode(prefix, variant), rice_k);
            const size_t scaled = prefix_len == 0
                                      ? rice_bits
                                      : rice_bits * primary.size() /
                                            prefix_len;
            if (scaled <= best_bits + best_bits / 16)
                screened.emplace_back(scaled, std::move(variant));
        }
        std::stable_sort(screened.begin(), screened.end(),
                         [](const auto& a, const auto& b) {
                             return a.first < b.first;
                         });
        for (size_t i = 0; i < screened.size() && i < 2; ++i)
            try_exact(screened[i].second);
    };
    // Entropy-aware LPC coefficient coordinate descent (wave 3,
    // effort 9): OLS/autocorrelation refits minimize squared error,
    // not coded bits, and the DDS neighbourhood only moves whole
    // refits (order/shift/source), never the quantized coefficients
    // themselves. This pass perturbs each quantized coefficient
    // (own + cross taps), the pitch/template gain, and a global
    // coefficient scale, screening by an approximate log-magnitude
    // entropy proxy on the primary residuals (incremental: a
    // coefficient delta changes the residual by a known history
    // term), then by exact Rice size after the cascade on a
    // prefix, and exact-trialling the best few complete leaves
    // (all entropy methods, header charged). Combined moves apply
    // the best per-coefficient deltas jointly. Admission is by
    // complete exact size, so the pass can only add candidates;
    // it iterates from the new incumbent while it keeps winning.
    auto run_coeff_descent = [&](const PredictorSpec& incumbent_in) {
        if (!params.dds_extreme || !(params.joint_flags & 32) ||
            len < 4096)
            return;
        PredictorSpec incumbent = incumbent_in;
        auto ue_bits = [](uint64_t value) {
            return static_cast<size_t>(2 * (std::bit_width(value + 1) - 1) + 1);
        };
        auto se_bits = [&](int64_t value) {
            const uint64_t mapped =
                value <= 0 ? static_cast<uint64_t>(-value) * 2
                           : static_cast<uint64_t>(value) * 2 - 1;
            return ue_bits(mapped);
        };
        auto header_delta = [&](const PredictorSpec& s) {
            int64_t delta = 0;
            for (size_t i = 0; i < s.coeffs.size(); ++i)
                delta += static_cast<int64_t>(se_bits(s.coeffs[i])) -
                         static_cast<int64_t>(se_bits(incumbent.coeffs[i]));
            for (size_t i = 0; i < s.cross_coeffs.size(); ++i)
                delta +=
                    static_cast<int64_t>(se_bits(s.cross_coeffs[i])) -
                    static_cast<int64_t>(se_bits(incumbent.cross_coeffs[i]));
            delta += static_cast<int64_t>(se_bits(s.pitch_gain_q10)) -
                     static_cast<int64_t>(se_bits(incumbent.pitch_gain_q10));
            return delta;
        };
        auto l1_ok = [](const PredictorSpec& s) {
            int64_t sum = 0;
            for (int32_t q : s.coeffs)
                sum += q >= 0 ? q : -static_cast<int64_t>(q);
            for (int32_t q : s.cross_coeffs)
                sum += q >= 0 ? q : -static_cast<int64_t>(q);
            return sum <= (64ll << s.shift) && sum <= (1 << 22);
        };
        for (int round = 0; round < 3; ++round) {
            if (incumbent.kind < 3 || incumbent.kind == 6 ||
                incumbent.order < 1 || incumbent.coeffs.empty())
                return;
            const size_t warm_count = warmup_count(incumbent, offset, len);
            const size_t begin = offset + warm_count;
            const std::vector<int64_t> primary = compute_residuals(
                stream, offset, len, incumbent, reference);
            if (primary.size() < 2048) return;
            // Pitch/template history signal e (empty otherwise).
            std::vector<int64_t> e;
            int64_t e_begin = 0;
            if (incumbent.kind == 4 || incumbent.kind == 7) {
                e_begin = static_cast<int64_t>(begin) - incumbent.order;
                e.assign(static_cast<size_t>(
                             static_cast<int64_t>(offset + len) - e_begin),
                         0);
                for (int64_t n = e_begin;
                     n < static_cast<int64_t>(offset + len); ++n) {
                    if (!incumbent.template_values &&
                        n < incumbent.pitch_lag)
                        continue;
                    e[static_cast<size_t>(n - e_begin)] =
                        stream_x_at(incumbent, stream, offset, n) -
                        floor_div_pow2(
                            static_cast<int64_t>(incumbent.pitch_gain_q10) *
                                    template_at(incumbent, stream, offset,
                                                n) +
                                512,
                            10);
                }
            }
            auto y_at = [&](size_t n) {
                return e.empty()
                           ? stream[n]
                           : e[static_cast<size_t>(
                                 static_cast<int64_t>(n) - e_begin)];
            };
            const int total_coeffs =
                static_cast<int>(incumbent.coeffs.size() +
                                 incumbent.cross_coeffs.size());
            auto hist_at = [&](int idx, size_t n) -> int64_t {
                if (idx < incumbent.order) {
                    if (!e.empty())
                        return e[static_cast<size_t>(static_cast<int64_t>(n) - 1 - idx - e_begin)];
                    return stream[n - 1 - static_cast<size_t>(idx)];
                }
                const size_t lag =
                    static_cast<size_t>(idx - incumbent.order);
                if (!reference || n < lag) return 0;
                return (*reference)[n - lag];
            };
            // Strided proxy sample (primary residuals have no
            // adaptation state, so striding is representative).
            std::vector<size_t> js;
            const size_t step =
                std::max<size_t>(1, primary.size() / 65536);
            for (size_t j = 0; j < primary.size(); j += step)
                js.push_back(j);
            auto approx_bits256 = [](int64_t r) {
                const uint64_t mag =
                    r >= 0 ? static_cast<uint64_t>(r)
                           : static_cast<uint64_t>(-(r + 1)) + 1;
                const uint64_t w = 2 * mag + 1;
                const int bw = std::bit_width(w);
                const uint64_t base = 1ull << (bw - 1);
                return static_cast<int64_t>(((bw - 1) << 8) +
                                            (((w - base) << 8) >> (bw - 1)));
            };
            int64_t base_score = 0;
            for (size_t j : js) base_score += approx_bits256(primary[j]);
            const double sample_scale =
                static_cast<double>(primary.size()) /
                static_cast<double>(js.size());
            struct Cand {
                PredictorSpec spec;
                double gain_bits = 0;
                std::vector<std::pair<int, int>> deltas;
                int gain_delta = 0;
                double scale = 1.0;
            };
            std::vector<Cand> pool;
            auto perturbed = [&](const Cand& cand, size_t j) {
                const size_t n = begin + j;
                int64_t r = primary[j];
                if (cand.scale != 1.0) {
                    const int64_t pred = y_at(n) - primary[j];
                    r -= static_cast<int64_t>(
                        std::llround((cand.scale - 1.0) *
                                     static_cast<double>(pred)));
                }
                for (const auto& [idx, d] : cand.deltas)
                    r -= floor_div_pow2(
                        static_cast<int64_t>(d) * hist_at(idx, n) +
                            (incumbent.shift > 0
                                 ? (1ll << (incumbent.shift - 1))
                                 : 0),
                        incumbent.shift);
                if (cand.gain_delta != 0)
                    r -= floor_div_pow2(
                        static_cast<int64_t>(cand.gain_delta) *
                                template_at(incumbent, stream, offset,
                                            static_cast<int64_t>(n)) +
                            512,
                        10);
                return r;
            };
            auto make_cand = [&](std::vector<std::pair<int, int>> deltas,
                                 int gain_delta, double scale) {
                Cand cand;
                cand.spec = incumbent;
                cand.spec.cached_residuals.reset();
                cand.deltas = std::move(deltas);
                cand.gain_delta = gain_delta;
                cand.scale = scale;
                if (scale != 1.0) {
                    for (int32_t& q : cand.spec.coeffs)
                        q = static_cast<int32_t>(
                            std::llround(q * scale));
                    for (int32_t& q : cand.spec.cross_coeffs)
                        q = static_cast<int32_t>(
                            std::llround(q * scale));
                }
                for (const auto& [idx, d] : cand.deltas) {
                    if (idx < incumbent.order)
                        cand.spec.coeffs[static_cast<size_t>(idx)] += d;
                    else
                        cand.spec.cross_coeffs[static_cast<size_t>(
                            idx - incumbent.order)] += d;
                }
                cand.spec.pitch_gain_q10 += gain_delta;
                if (cand.spec.pitch_gain_q10 < -2048 ||
                    cand.spec.pitch_gain_q10 > 2048 || !l1_ok(cand.spec))
                    return;
                int64_t score = 0;
                for (size_t j : js)
                    score += approx_bits256(perturbed(cand, j));
                cand.gain_bits =
                    static_cast<double>(base_score - score) / 256.0 *
                        sample_scale -
                    static_cast<double>(header_delta(cand.spec));
                if (cand.gain_bits > 2.0) pool.push_back(std::move(cand));
            };
            const int unit =
                incumbent.shift > 14 ? 1 << (incumbent.shift - 14) : 1;
            std::vector<std::pair<int, double>> best_per_idx;
            for (int idx = 0; idx < total_coeffs; ++idx) {
                int best_d = 0;
                double best_gain = 0;
                for (int mag : {1, 2, 4, 8, 16}) {
                    for (int sign : {-1, 1}) {
                        const int d = sign * mag * unit;
                        int64_t score = 0;
                        for (size_t j : js) {
                            const size_t n = begin + j;
                            const int64_t r =
                                primary[j] -
                                floor_div_pow2(
                                    static_cast<int64_t>(d) *
                                            hist_at(idx, n) +
                                        (1ll << (incumbent.shift - 1)),
                                    incumbent.shift);
                            score += approx_bits256(r);
                        }
                        const double gain =
                            static_cast<double>(base_score - score) /
                            256.0 * sample_scale;
                        if (gain > best_gain) {
                            best_gain = gain;
                            best_d = d;
                        }
                    }
                }
                if (best_d != 0 && best_gain > 0) {
                    best_per_idx.emplace_back(idx, best_gain);
                    // Keep the single in the pool with its exact
                    // header delta priced by make_cand; stash the
                    // delta for the combined moves below.
                    pool.push_back(Cand{});
                    pool.back().deltas = {{idx, best_d}};
                    pool.back().gain_bits = best_gain;
                }
            }
            // Rebuild single-coefficient candidates properly
            // (spec + header-priced gain), replacing the stashes.
            {
                std::vector<std::pair<int, int>> singles;
                for (const Cand& cand : pool)
                    if (cand.deltas.size() == 1)
                        singles.push_back(cand.deltas[0]);
                pool.clear();
                for (const auto& [idx, d] : singles)
                    make_cand({{idx, d}}, 0, 1.0);
            }
            int best_gain_delta = 0;
            if (incumbent.kind == 4 || incumbent.kind == 7) {
                double best_gain = 0;
                for (int d : {-8, -4, -2, -1, 1, 2, 4, 8}) {
                    Cand probe;
                    probe.gain_delta = d;
                    int64_t score = 0;
                    for (size_t j : js)
                        score += approx_bits256(perturbed(probe, j));
                    const double gain =
                        static_cast<double>(base_score - score) / 256.0 *
                        sample_scale;
                    if (gain > best_gain) {
                        best_gain = gain;
                        best_gain_delta = d;
                    }
                }
                if (best_gain_delta != 0)
                    make_cand({}, best_gain_delta, 1.0);
            }
            for (double scale : {1.0 - 1.0 / 256, 1.0 + 1.0 / 256,
                                 1.0 - 1.0 / 128, 1.0 + 1.0 / 128,
                                 1.0 - 1.0 / 64, 1.0 + 1.0 / 64})
                make_cand({}, 0, scale);
            if (best_per_idx.size() >= 2) {
                std::vector<std::pair<int, int>> all;
                for (const auto& [idx, gain] : best_per_idx) {
                    (void)gain;
                    for (const Cand& cand : pool)
                        if (cand.deltas.size() == 1 &&
                            cand.deltas[0].first == idx) {
                            all.push_back(cand.deltas[0]);
                            break;
                        }
                }
                if (all.size() >= 2) make_cand(all, best_gain_delta, 1.0);
                std::vector<std::pair<int, double>> ranked_idx =
                    best_per_idx;
                std::sort(ranked_idx.begin(), ranked_idx.end(),
                          [](const auto& a, const auto& b) {
                              return a.second > b.second;
                          });
                std::vector<std::pair<int, int>> top;
                for (size_t i = 0; i < ranked_idx.size() && i < 8; ++i)
                    for (const auto& [idx, d] : all)
                        if (idx == ranked_idx[i].first)
                            top.emplace_back(idx, d);
                if (top.size() >= 2 && top.size() < all.size())
                    make_cand(top, best_gain_delta, 1.0);
            }
            if (pool.empty()) return;
            std::sort(pool.begin(), pool.end(),
                      [](const Cand& a, const Cand& b) {
                          return a.gain_bits > b.gain_bits;
                      });
            if (pool.size() > 8) pool.resize(8);
            // Cascade screen: exact Rice size of the approximately
            // perturbed primary residuals through the incumbent
            // cascade on a prefix; only the best few earn a full
            // exact leaf encode.
            const size_t prefix_len =
                std::min<size_t>(primary.size(), 16384);
            std::vector<std::pair<size_t, size_t>> screened;
            for (size_t i = 0; i < pool.size(); ++i) {
                std::vector<int64_t> approx;
                approx.reserve(prefix_len);
                for (size_t j = 0; j < prefix_len; ++j)
                    approx.push_back(perturbed(pool[i], j));
                int rice_k = 0;
                const size_t rice_bits = best_rice_bits(
                    apply_nlms_encode(approx, pool[i].spec), rice_k);
                screened.emplace_back(rice_bits, i);
            }
            std::sort(screened.begin(), screened.end());
            const size_t bits_before = best_bits;
            for (size_t t = 0; t < screened.size() && t < 3; ++t) {
                const PredictorSpec& spec = pool[screened[t].second].spec;
                if (have_best_spec && same_spec(spec, best_spec)) continue;
                try_exact(spec);
            }
            if (best_bits >= bits_before || !have_best_spec) return;
            incumbent = best_spec;
        }
    };
    if (params.dds_search && !params.dds_extreme &&
        depth + params.depth_offset <= 2 && len >= 8192)
        run_dds(0);

    // Template exact trials (kind 7, effort >= 8): extra trials
    // after the portfolio/DDS incumbent is known and before the split
    // decision, so the template leaf competes with both the full
    // stack leaf and the split, and can never crowd out a stack
    // candidate. Admission is by complete coded size, header (lag,
    // gain, LPC coefficients, cascade flags) charged. A Rice-estimate
    // pre-screen with the same 8% margin as the exact-trial loop
    // above keeps hopeless segments (the Haydn control) from paying
    // full exact encodes.
    //
    // Two lag sources, one leaf form: the bar-template FFT search
    // over in-frame history (docs/BEAT_GRID.md), and the section
    // graph (B12): fingerprint-retrieved copy lags reaching back
    // over the whole track, materialized in this stream's
    // coordinates from the original PCM. Section lags are trialled
    // at any segment offset (including the frame start, where the
    // copy source is necessarily in an earlier frame) and are
    // gated on screened waveform correlation: below |corr| 0.6 the
    // correction residual cannot beat the cascade stack (the B12
    // probe's sub-0.5 buckets held 0.5% of the gross saving).
    if (params.try_template && len >= 32768) {
        struct LagTrial {
            int lag;
            bool section; // Materialize template from PCM history.
        };
        std::vector<LagTrial> lag_trials;
        const uint64_t segment_abs =
            params.section ? params.section->frame_abs + offset : offset;
        if (params.section && params.section->graph &&
            !params.section->graph->empty()) {
            const size_t block =
                static_cast<size_t>(segment_abs / SectionGraph::kBlock);
            if (block < params.section->graph->by_block.size()) {
                for (const SectionCandidate& cand :
                     params.section->graph->by_block[block]) {
                    if (std::fabs(cand.corr) < 0.6) continue;
                    // No segment_abs >= lag gate: the absolute
                    // warm-up rule stores leading samples verbatim
                    // exactly when the template would reach before
                    // position 0, so a repeat of the file's opening
                    // section (lag == segment_abs) is admissible.
                    if (cand.lag < kMinTemplateLag ||
                        cand.lag > kMaxSectionLag)
                        continue;
                    // A long section leaf only pays when the copy
                    // run covers the whole node: every 32768 block
                    // in the node must carry a candidate at (nearly)
                    // the same lag. Otherwise the children price
                    // the edit boundary exactly and the ancestor
                    // trial is wasted search.
                    if (len > SectionGraph::kBlock) {
                        if (segment_abs % SectionGraph::kBlock != 0 ||
                            len % SectionGraph::kBlock != 0)
                            continue;
                        bool covers = true;
                        const size_t node_blocks =
                            len / SectionGraph::kBlock;
                        for (size_t b = 0; b < node_blocks && covers;
                             ++b) {
                            const size_t blk = block + b;
                            bool found = false;
                            if (blk < params.section->graph->by_block
                                          .size())
                                for (const SectionCandidate& other :
                                     params.section->graph
                                         ->by_block[blk])
                                    if (std::fabs(other.corr) >= 0.6 &&
                                        std::abs(other.lag - cand.lag) <=
                                            4096)
                                        found = true;
                            if (!found) covers = false;
                        }
                        if (!covers) continue;
                    }
                    lag_trials.push_back({cand.lag, true});
                    if (lag_trials.size() >= 2) break;
                }
            }
        }
        if (offset >= 8192) {
            int bar_lag = 0;
            int32_t bar_gain = 0;
            if (find_template(stream, offset, len, bar_lag, bar_gain)) {
                bool duplicate = false;
                for (const LagTrial& trial : lag_trials)
                    if (trial.lag == bar_lag) duplicate = true;
                if (!duplicate) lag_trials.push_back({bar_lag, false});
            }
        }
        for (const LagTrial& trial : lag_trials) {
            const int template_lag = trial.lag;
            PredictorSpec plain;
            plain.kind = 7;
            plain.order = 16;
            plain.shift = 13;
            plain.lpc_source = 1;
            plain.pitch_lag = template_lag;
            if (trial.section) {
                // Materialize template samples (aligned to segment
                // positions [offset-32, offset+len)) and the
                // stream-coordinate prefix before the segment, in
                // this frame's decorrelation coordinates.
                auto values = std::make_shared<std::vector<int64_t>>(
                    len + 32, 0);
                for (size_t i = 0; i < len + 32; ++i) {
                    const int64_t pos =
                        static_cast<int64_t>(segment_abs) - 32 +
                        static_cast<int64_t>(i) - template_lag;
                    // Positions before 0 are never referenced (the
                    // warm-up rule covers them); store 0 rather
                    // than reading outside the PCM.
                    (*values)[i] =
                        pos < 0
                            ? 0
                            : section_coord(
                                  *params.section,
                                  static_cast<uint64_t>(pos));
                }
                auto prefix =
                    std::make_shared<std::vector<int64_t>>(32, 0);
                for (size_t i = 0; i < 32; ++i) {
                    const int64_t pos =
                        static_cast<int64_t>(segment_abs) - 32 +
                        static_cast<int64_t>(i);
                    (*prefix)[i] =
                        pos < 0 ? 0
                        : pos < static_cast<int64_t>(
                                    params.section->frame_abs)
                            ? section_coord(
                                  *params.section,
                                  static_cast<uint64_t>(pos))
                            : stream[static_cast<size_t>(
                                  pos - static_cast<int64_t>(
                                            params.section->frame_abs))];
                }
                plain.template_values = values;
                plain.x_prefix = prefix;
                plain.section_history = true;
                plain.segment_abs = segment_abs;
                // First referenced absolute position: e-history
                // seeding reaches warm-16-lag from the segment
                // start (warm = absolute warm-up count, order 16).
                {
                    const int64_t need =
                        static_cast<int64_t>(template_lag) + 16;
                    const int64_t warm_count =
                        need > static_cast<int64_t>(segment_abs)
                            ? std::min<int64_t>(
                                  need - static_cast<int64_t>(
                                             segment_abs),
                                  static_cast<int64_t>(len))
                            : 0;
                    plain.uses_section_history =
                        static_cast<int64_t>(segment_abs) + warm_count - 16 -
                            template_lag <
                        static_cast<int64_t>(
                            params.section->frame_abs);
                }
            }
            // Least-squares gain over the segment (exact copies give
            // gain exactly 1024: the sums are integers below 2^53).
            double num = 0, tpl_energy = 0;
            for (size_t n = offset; n < offset + len; ++n) {
                const double a = static_cast<double>(stream[n]);
                const double b = static_cast<double>(template_at(
                    plain, stream, offset, static_cast<int64_t>(n)));
                num += a * b;
                tpl_energy += b * b;
            }
            if (tpl_energy <= 0) continue;
            const double gain =
                std::max(-2.0, std::min(2.0, num / tpl_energy));
            const int32_t template_gain = static_cast<int32_t>(
                std::llround(gain * 1024.0));
            if (template_gain < 128 && template_gain > -128) continue;
            plain.pitch_gain_q10 = template_gain;
            // Correction signal e over [offset-16, offset+len) for
            // the OLS LPC fit on the correction.
            std::vector<int64_t> e(len + 16, 0);
            for (size_t i = 0; i < len + 16; ++i) {
                const int64_t n =
                    static_cast<int64_t>(offset) - 16 +
                    static_cast<int64_t>(i);
                if (!plain.template_values && n < template_lag) continue;
                e[i] = stream_x_at(plain, stream, offset, n) -
                       floor_div_pow2(
                           static_cast<int64_t>(template_gain) *
                                   template_at(plain, stream, offset, n) +
                               512,
                           10);
            }
            std::vector<double> coeffs;
            if (!ols_coefficients(e, 16, len, 16, coeffs)) continue;
            if (!quantize_coefficients(coeffs, plain.shift, plain.coeffs))
                continue;
            std::vector<PredictorSpec> template_specs;
            template_specs.push_back(plain);
            // Inherit the best-ranked cascade configuration: the
            // correction residual gets the same adaptive stack the
            // incumbent leaf uses.
            for (const auto& [estimate, index] : ranked) {
                (void)estimate;
                if (!specs[index].use_nlms) continue;
                PredictorSpec cascaded = plain;
                cascaded.use_nlms = true;
                cascaded.nlms_order = specs[index].nlms_order;
                cascaded.nlms_mu_q14 = specs[index].nlms_mu_q14;
                cascaded.use_nlms2 = specs[index].use_nlms2;
                cascaded.nlms2_order = specs[index].nlms2_order;
                cascaded.nlms2_mu_q14 = specs[index].nlms2_mu_q14;
                cascaded.use_signsign = specs[index].use_signsign;
                cascaded.signsig_order = specs[index].signsig_order;
                cascaded.signsig_step = specs[index].signsig_step;
                cascaded.signsig_mode = specs[index].signsig_mode;
                template_specs.push_back(cascaded);
                break;
            }
            const size_t bits_before = best_bits;
            for (const PredictorSpec& spec : template_specs) {
                const size_t estimate = estimate_leaf_bits(
                    stream, offset, len, stream_bits, spec, reference);
                if (estimate > best_bits + best_bits / 12) continue;
                try_exact(spec);
            }
            // Effort 9: a template leaf that actually wins gets the
            // same DDS meta-search as stack leaves, at the baseline,
            // joint and wave-3 settings, so each pass can only add
            // a candidate.
            if (params.dds_extreme && best_bits < bits_before &&
                template_specs.size() > 1) {
                const int passes[3] = {
                    0, (params.joint_flags & 4) ? 1 : -1,
                    (params.joint_flags & 16) ? 2 : -1};
                for (int pass : passes) {
                    if (pass < 0) continue;
                    PredictorSpec refined = dds_refine_cascade(
                        stream, offset, len, template_specs.back(),
                        reference, params, stream_bits, cross,
                        pass >= 1, pass == 2);
                    if (!same_spec(refined, template_specs.back()))
                        try_exact(refined);
                }
            }
        }
    }

    bool explore_split = false;
    if (len >= 2 * params.min_segment && depth < 6) {
        // Gate the recursion: splitting only pays when the halves differ
        // statistically or the leaf is costly. Exact comparison still
        // decides whenever the gate opens.
        const size_t half = len / 2;
        double energy_a = 0, energy_b = 0;
        for (size_t i = offset + 1; i < offset + half; ++i) {
            const double d = static_cast<double>(stream[i] - stream[i - 1]);
            energy_a += d * d;
        }
        for (size_t i = offset + half + 1; i < offset + len; ++i) {
            const double d = static_cast<double>(stream[i] - stream[i - 1]);
            energy_b += d * d;
        }
        const double ratio = (energy_a + 1.0) / (energy_b + 1.0);
        explore_split = ratio > 1.5 || ratio < 0.67 ||
                        best_bits > len * 6; // >6 bits/sample: try harder.
        // Joint boundary search (effort 9): explore the dyadic
        // split at every node down to 16384 samples regardless of
        // the energy gate. The gate is a time heuristic, not an
        // optimality condition -- stationary-looking halves still
        // refit LPC/cascade per half, and only the exact split
        // comparison below can price that. Acceptance still
        // compares against the DDS-refined parent leaf (below), so
        // ungating cannot regress against the gated search.
        if (params.dds_extreme && (params.joint_flags & 1) &&
            len >= 16384)
            explore_split = true;
        // Wave 3: ungate one level deeper, to 8192-sample nodes
        // (4096-sample children). Shorter children refit per half
        // where the energy gate sees a stationary node; acceptance
        // still compares against the fully searched parent leaf
        // below, so this can only add a candidate.
        if (params.dds_extreme && (params.joint_flags & 128) &&
            len >= 8192)
            explore_split = true;
        // Section graph (B12): a copy candidate inside this node
        // can only be priced at 32768-sample leaves (the graph's
        // block size) or at this node with the first block's lag;
        // an edit boundary inside the node (copy run ending, lag
        // jump) is invisible to the energy gate when the repeated
        // material is stationary, so explore the split down to
        // block-size children whenever a gated candidate exists in
        // the node's range. Exact comparison still decides.
        if (!explore_split && params.section && params.section->graph &&
            len > SectionGraph::kBlock) {
            const uint64_t node_abs = params.section->frame_abs + offset;
            const size_t first_block =
                static_cast<size_t>(node_abs / SectionGraph::kBlock);
            const size_t last_block = static_cast<size_t>(
                (node_abs + len - 1) / SectionGraph::kBlock);
            const auto& by_block = params.section->graph->by_block;
            for (size_t b = first_block;
                 b <= last_block && b < by_block.size() && !explore_split;
                 ++b)
                for (const SectionCandidate& cand : by_block[b])
                    if (std::fabs(cand.corr) >= 0.6) explore_split = true;
        }
    }
    if (explore_split) {
        const size_t half = len / 2;
        const PredictorSpec* left_warm =
            (params.joint_flags & 8) && have_best_spec ? &best_spec : warm;
        SegmentResult left = encode_segment(stream, offset, half, stream_bits, params,
                                            depth + 1, reference, dump_context, cross,
                                            left_warm, prev_lpc);
        SegmentResult right =
            encode_segment(stream, offset + half, len - half, stream_bits, params,
                           depth + 1, reference, dump_context, cross,
                           left.has_winning_spec ? &left.winning_spec
                                                 : left_warm,
                           left.has_last_lpc ? &left.last_lpc_spec
                                             : prev_lpc);
        const size_t split_bits =
            1 + left.writer.bit_count() + right.writer.bit_count();
        run_mode3_final();
        if (split_bits < best_bits) {
            SegmentResult split;
            split.writer.write_bit(1);
            append_writer(split.writer, left.writer);
            append_writer(split.writer, right.writer);
            split.used_section_history = left.used_section_history ||
                                         right.used_section_history;
            if (right.has_last_lpc) {
                split.last_lpc_spec = right.last_lpc_spec;
                split.has_last_lpc = true;
            } else if (left.has_last_lpc) {
                split.last_lpc_spec = left.last_lpc_spec;
                split.has_last_lpc = true;
            }
            split.records = std::move(left.records);
            split.records.insert(split.records.end(),
                                 std::make_move_iterator(right.records.begin()),
                                 std::make_move_iterator(right.records.end()));
            if (left.has_winning_spec &&
                (!right.has_winning_spec ||
                 left.winning_len >= right.winning_len)) {
                split.winning_spec = left.winning_spec;
                split.has_winning_spec = true;
                split.winning_len = left.winning_len;
            } else if (right.has_winning_spec) {
                split.winning_spec = right.winning_spec;
                split.has_winning_spec = true;
                split.winning_len = right.winning_len;
            }
            // Effort 9: a split that only narrowly beats the leaf
            // may still lose to a DDS-refined parent leaf; pay for
            // the parent search only in that close case. With
            // ungated boundary exploration the parent search is
            // always paid before a split is accepted, so the split
            // must beat the fully refined leaf, not the portfolio
            // leaf the gate used to protect.
            if (params.dds_extreme && len >= 8192 &&
                ((params.joint_flags & 129) ||
                 split_bits > best_bits - best_bits / 100)) {
                run_dds(0);
                if (params.joint_flags & 4) run_dds(1);
                if (params.joint_flags & 16) run_dds(2);
                // Price the parent leaf with the same fine-mu and
                // coefficient-descent trials the terminal path
                // gets, so a split never wins against a parent
                // that was denied its final search stages.
                if (have_best_spec) {
                    run_fine_mu(best_spec);
                    run_coeff_descent(best_spec);
                }
                run_gain_trend();
                run_mode3_final();
                run_bundled();
                run_inherit();
                if (best_bits < split_bits) return best_leaf;
            }
            return split;
        }
    }
    PredictorSpec pre_joint_incumbent;
    bool have_pre_joint = false;
    size_t pre_joint_bits = SIZE_MAX;
    if (params.dds_extreme && len >= 8192) {
        run_dds(0);
        if ((params.joint_flags & 4) && have_best_spec) {
            pre_joint_incumbent = best_spec;
            have_pre_joint = true;
            pre_joint_bits = best_bits;
            run_dds(1);
        }
        if (params.joint_flags & 16) run_dds(2);
    }
    if (have_best_spec) run_fine_mu(best_spec);
    // Fine-mu neighbours of the pre-joint incumbent are a different
    // trial set from the joint incumbent's; trialling both keeps
    // the joint pass a strict superset of the baseline search.
    if (have_pre_joint && !same_spec(pre_joint_incumbent, best_spec))
        run_fine_mu(pre_joint_incumbent);
    if (have_best_spec) run_coeff_descent(best_spec);
    // Coefficient descent from the pre-joint basin too, when it
    // was close: its coefficients sit at a different local optimum
    // the joint/wave-3 passes may have moved away from.
    if (have_pre_joint && !same_spec(pre_joint_incumbent, best_spec) &&
        pre_joint_bits <= best_bits + best_bits / 200)
        run_coeff_descent(pre_joint_incumbent);
    run_gain_trend();
    run_mode3_final();
    run_bundled();
    run_inherit();
    return best_leaf;
}

// Segment entry point: production encodes go straight to the search;
// section-history measurement (params.measure_cache, effort 8) may
// reuse/store exact node results across the two variants of a frame
// (SegmentMeasureCache documents why reuse is exact).
SegmentResult encode_segment(const std::vector<int64_t>& stream, size_t offset,
                             size_t len, int stream_bits,
                             const EffortParams& params, int depth,
                             const std::vector<int64_t>* reference,
                             const ResidualDumpContext* dump_context,
                             const CrossResiduals* cross,
                             const PredictorSpec* warm,
                             const PredictorSpec* prev_lpc) {
    SegmentMeasureCache* cache = params.measure_cache;
    if (!cache)
        return encode_segment_search(stream, offset, len, stream_bits,
                                     params, depth, reference,
                                     dump_context, cross, warm, prev_lpc);
    const auto key = std::make_tuple(
        params.measure_prefix, offset, len,
        prev_lpc ? prev_lpc->order : -1,
        prev_lpc ? prev_lpc->shift : 0,
        prev_lpc ? prev_lpc->coeffs : std::vector<int32_t>{});
    const bool eligible =
        cache->eligible(offset, len, cross, params.measure_prefix);
    if (eligible && cache->reuse_phase) {
        const auto it = cache->entries.find(key);
        if (it != cache->entries.end()) return it->second;
    }
    SegmentResult result = encode_segment_search(
        stream, offset, len, stream_bits, params, depth, reference,
        dump_context, cross, warm, prev_lpc);
    if (eligible && !cache->reuse_phase)
        cache->entries.emplace(key, result);
    return result;
}

void validate_spec(const PredictorSpec& spec) {
    if (spec.kind < 0 || spec.kind > 7) throw std::runtime_error("flsound: invalid predictor kind");
    if (spec.kind == 6) {
        if (spec.synth_block != 1024 && spec.synth_block != 2048 &&
            spec.synth_block != 4096)
            throw std::runtime_error("flsound: invalid synth block size");
        if (spec.order < 0 || spec.order > kMaxLpcOrder)
            throw std::runtime_error("flsound: invalid LPC order");
        if (spec.order > 0) {
            if (spec.shift < 8 || spec.shift > 20)
                throw std::runtime_error("flsound: invalid LPC shift");
            int64_t sum_abs = 0;
            for (int32_t q : spec.coeffs) sum_abs += q >= 0 ? q : -static_cast<int64_t>(q);
            if (sum_abs > (64ll << spec.shift) || sum_abs > (1 << 22))
                throw std::runtime_error("flsound: LPC coefficients out of bounds");
        }
    }
    if (spec.kind == 2 && (spec.order < 1 || spec.order > 4))
        throw std::runtime_error("flsound: invalid fixed predictor order");
    if (spec.kind == 3 || spec.kind == 4 || spec.kind == 5 ||
        spec.kind == 7) {
        if (spec.order < 1 || spec.order > kMaxLpcOrder)
            throw std::runtime_error("flsound: invalid LPC order");
        if (spec.shift < 8 || spec.shift > 20)
            throw std::runtime_error("flsound: invalid LPC shift");
        int64_t sum_abs = 0;
        for (int32_t q : spec.coeffs) sum_abs += q >= 0 ? q : -static_cast<int64_t>(q);
        for (int32_t q : spec.cross_coeffs) sum_abs += q >= 0 ? q : -static_cast<int64_t>(q);
        if (spec.kind == 5 && spec.cross_coeffs.size() != 8)
            throw std::runtime_error("flsound: invalid cross coefficient count");
        if (sum_abs > (64ll << spec.shift) || sum_abs > (1 << 22))
            throw std::runtime_error("flsound: LPC coefficients out of bounds");
    }
    if (spec.use_nlms) {
        auto legal_stage = [](int order, int mu) {
            bool order_ok = false;
            for (int legal : kNlmsOrders) order_ok |= legal == order;
            bool mu_ok = false;
            for (int legal : kNlmsAllMus) mu_ok |= legal == mu;
            return order_ok && mu_ok;
        };
        if (!legal_stage(spec.nlms_order, spec.nlms_mu_q14) ||
            (spec.use_nlms2 &&
             !legal_stage(spec.nlms2_order, spec.nlms2_mu_q14)))
            throw std::runtime_error("flsound: invalid NLMS order or mu");
    }
    if (spec.use_signsign) {
        const bool classic_order =
            spec.signsig_order == 8 || spec.signsig_order == 16 ||
            spec.signsig_order == 32 || spec.signsig_order == 64 ||
            spec.signsig_order == 128 || spec.signsig_order == 256;
        const bool long_order =
            spec.signsig_order == 512 || spec.signsig_order == 1024;
        if (!classic_order && !long_order)
            throw std::runtime_error("flsound: invalid sign-sign order");
        if (spec.signsig_mode == 1 && !long_order)
            throw std::runtime_error("flsound: invalid sign-sign mode");
        if (spec.signsig_mode < 0 || spec.signsig_mode > 1 ||
            spec.signsig_step < 1 || spec.signsig_step > 256)
            throw std::runtime_error("flsound: invalid sign-sign step");
    }
    if (spec.kind == 4 || spec.kind == 7) {
        const int lag_lo = spec.kind == 4 ? 16 : kMinTemplateLag;
        const int lag_hi = spec.kind == 4 ? kMaxPitchLag
                           : spec.section_history ? kMaxSectionLag
                                                  : kMaxTemplateLag;
        if (spec.pitch_lag < lag_lo || spec.pitch_lag > lag_hi)
            throw std::runtime_error("flsound: invalid pitch lag");
        if (spec.pitch_gain_q10 < -2048 || spec.pitch_gain_q10 > 2048)
            throw std::runtime_error("flsound: invalid pitch gain");
    }
}

// Decoded PCM history for section-template references (B12). When
// the header must-understand section-history flag is set, kind-7
// leaves may reference stream-coordinate values at absolute
// positions before their frame; the decoder retains the last
// kMaxSectionLag+64 PCM samples per channel (the lag cap plus
// e-history slack) and recomputes coordinates under the current
// frame's mode/coefficient/wasted-bits rules, exactly as the
// encoder materialized them. Without the flag no history is
// retained and cross-frame references are refused.
struct SectionHistoryStorage {
    uint64_t start_abs = 0;  // Absolute position of planar[*][0].
    std::vector<std::vector<int32_t>> planar;

    void append_frame(const AudioBuffer& frame, uint64_t abs_pos) {
        if (planar.size() != frame.channels)
            planar.assign(frame.channels, {});
        if (planar.empty() || planar[0].empty()) start_abs = abs_pos;
        for (size_t c = 0; c < frame.channels; ++c)
            planar[c].insert(planar[c].end(), frame.planar[c].begin(),
                             frame.planar[c].end());
        const size_t keep = static_cast<size_t>(kMaxSectionLag) + 64;
        if (!planar.empty() && planar[0].size() > keep) {
            const size_t drop = planar[0].size() - keep;
            for (auto& channel : planar)
                channel.erase(channel.begin(),
                              channel.begin() +
                                  static_cast<std::ptrdiff_t>(drop));
            start_abs += drop;
        }
    }
};
struct SectionHistory {
    bool declared = false;
    uint64_t frame_abs = 0;  // Absolute position of current frame.
    const SectionHistoryStorage* storage = nullptr;
    // Per-frame/stream coordinate parameters (set by
    // decode_frame_plain on a copy for each stream).
    int mode = 0;
    int32_t generalized_k = 0;
    int wasted = 0;
    int stream_index = 0;

    // Stream-coordinate value at absolute position pos (< frame_abs).
    int64_t coord_at(uint64_t pos) const {
        if (!storage || pos < storage->start_abs || pos >= frame_abs ||
            storage->planar.empty() ||
            pos - storage->start_abs >= storage->planar[0].size())
            throw std::runtime_error(
                "flsound: section template reference outside retained "
                "history");
        const size_t idx =
            static_cast<size_t>(pos - storage->start_abs);
        const auto& planar = storage->planar;
        int64_t v = 0;
        if (planar.size() != 2 || mode == 0) {
            v = planar[static_cast<size_t>(stream_index)][idx];
        } else {
            const int64_t l = planar[0][idx];
            const int64_t r = planar[1][idx];
            const int64_t side =
                mode == 4
                    ? l - floor_div_pow2(
                              static_cast<int64_t>(generalized_k) * r, 10)
                    : l - r;
            if (stream_index == 1)
                v = side;
            else if (mode == 2)
                v = l;
            else if (mode == 3)
                v = r;
            else
                v = r + floor_div_pow2(side, 1);
        }
        return floor_div_pow2(v, wasted);
    }
};

void decode_segment(BitReader& reader, std::vector<int64_t>& stream, size_t offset, size_t len,
                    int stream_bits, int depth,
                    const std::vector<int64_t>* reference = nullptr,
                    const CrossResiduals* cross = nullptr,
                    CrossResiduals* capture = nullptr,
                    const SectionHistory* section = nullptr,
                    const EntropyMeta& meta_in = EntropyMeta{},
                    PredictorSpec* prev_lpc = nullptr) {
    if (depth > 32) throw std::runtime_error("flsound: segment tree too deep");
    if (reader.read_bit() == 1) {
        if (len < 2) throw std::runtime_error("flsound: split of tiny segment");
        const size_t half = len / 2;
        decode_segment(reader, stream, offset, half, stream_bits, depth + 1, reference,
                       cross, capture, section, meta_in, prev_lpc);
        decode_segment(reader, stream, offset + half, len - half, stream_bits, depth + 1,
                       reference, cross, capture, section, meta_in, prev_lpc);
        return;
    }
    PredictorSpec spec;
    spec.kind = static_cast<int>(reader.read_bits(3));
    if (spec.kind == 0) {
        const int64_t value = reader.read_signed(stream_bits);
        for (size_t n = offset; n < offset + len; ++n) stream[n] = value;
        return;
    }
    if (spec.kind == 1) {
        for (size_t n = offset; n < offset + len; ++n) stream[n] = reader.read_signed(stream_bits);
        return;
    }
    if (spec.kind == 2) {
        spec.order = static_cast<int>(reader.read_bits(2)) + 1;
    } else if (spec.kind == 6) {
        const uint64_t block_code = reader.read_bits(2);
        if (block_code > 2)
            throw std::runtime_error("flsound: invalid synth block size");
        spec.synth_block = block_code == 0 ? 1024 : block_code == 1 ? 2048 : 4096;
        const int fb = synth_freq_bits(spec.synth_block);
        auto blocks = std::make_shared<std::vector<SynthBlock>>();
        const size_t b = static_cast<size_t>(spec.synth_block);
        for (size_t start = 0; start < len; start += b) {
            SynthBlock blk;
            blk.admitted = reader.read_bit() != 0;
            if (blk.admitted) {
                const size_t k = static_cast<size_t>(reader.read_bits(4)) + 1;
                blk.coef_shift = static_cast<int>(reader.read_bits(5)) - 6;
                if (blk.coef_shift > 24)
                    throw std::runtime_error("flsound: invalid synth coef shift");
                for (size_t pi2 = 0; pi2 < k; ++pi2) {
                    SynthPartial part;
                    part.freq_code = static_cast<uint32_t>(reader.read_bits(fb));
                    if (part.freq_code < 1 ||
                        part.freq_code >= static_cast<uint32_t>(spec.synth_block * 64))
                        throw std::runtime_error("flsound: invalid synth frequency");
                    for (int j = 0; j < 6; ++j)
                        part.coef[j] =
                            static_cast<int32_t>(reader.read_bits(12)) - 2048;
                    blk.partials.push_back(part);
                }
            }
            blocks->push_back(std::move(blk));
        }
        spec.synth_blocks = blocks;
        spec.order = static_cast<int>(reader.read_bits(6));
        if (spec.order < 0 || spec.order > kMaxLpcOrder)
            throw std::runtime_error("flsound: invalid LPC order");
        if (spec.order > 0) {
            spec.shift = static_cast<int>(reader.read_bits(5));
            spec.coeffs.reserve(static_cast<size_t>(spec.order));
            for (int i = 0; i < spec.order; ++i) {
                const int64_t q = reader.read_se();
                if (q < -(1ll << 22) || q > (1ll << 22))
                    throw std::runtime_error("flsound: LPC coefficients out of bounds");
                spec.coeffs.push_back(static_cast<int32_t>(q));
            }
        }
    } else if (spec.kind == 3 || spec.kind == 4 || spec.kind == 5 ||
               spec.kind == 7) {
        if (spec.kind == 4 || spec.kind == 7) {
            // Range-check the 64-bit Exp-Golomb values before narrowing:
            // casting first would let crafted values wrap into range.
            const int lag_base = spec.kind == 4 ? 16 : kMinTemplateLag;
            const int lag_max =
                spec.kind == 4 ? kMaxPitchLag
                : (section && section->declared) ? kMaxSectionLag
                                                 : kMaxTemplateLag;
            const uint64_t lag_code = reader.read_ue();
            if (lag_code > static_cast<uint64_t>(lag_max - lag_base))
                throw std::runtime_error("flsound: invalid pitch lag");
            spec.pitch_lag = static_cast<int>(lag_code) + lag_base;
            const int64_t gain = reader.read_se();
            if (gain < -2048 || gain > 2048)
                throw std::runtime_error("flsound: invalid pitch gain");
            spec.pitch_gain_q10 = static_cast<int32_t>(gain);
        }
        spec.order = static_cast<int>(reader.read_bits(6));
        if (spec.kind == 3 && spec.order == 0) {
            // Coefficient-inheritance escape (wave-6 C12): u2 form;
            // form 0 inherits the previous LPC-bearing leaf's
            // order/shift/coefficients in this stream and frame.
            // Other forms are refused.
            const uint64_t form = reader.read_bits(2);
            if (form != 0 || !prev_lpc || prev_lpc->coeffs.empty())
                throw std::runtime_error(
                    "flsound: coefficient inheritance without predecessor");
            spec.order = prev_lpc->order;
            spec.shift = prev_lpc->shift;
            spec.coeffs = prev_lpc->coeffs;
            spec.inherit_coeffs = true;
        } else {
            // Validate kind+order before reading the u5 shift
            // (wave-30 E2 pin, docs/E2_DESIGN.md section 8 item
            // 12): an illegal order (incl. 33 on kinds 3/4/5/7
            // today) refuses as invalid-order even if the shift
            // bits are truncated, matching kind 6 and pydecoder.
            // Error precedence on crafted inputs only; no valid
            // file is affected.
            if (spec.order < 1 || spec.order > kMaxLpcOrder)
                throw std::runtime_error("flsound: invalid LPC order");
            spec.shift = static_cast<int>(reader.read_bits(5));
            spec.coeffs.reserve(static_cast<size_t>(spec.order));
            for (int i = 0; i < spec.order; ++i) {
                const int64_t q = reader.read_se();
                if (q < -(1ll << 22) || q > (1ll << 22))
                    throw std::runtime_error("flsound: LPC coefficients out of bounds");
                spec.coeffs.push_back(static_cast<int32_t>(q));
            }
        }
        if (spec.kind == 5) {
            if (!reference)
                throw std::runtime_error("flsound: cross predictor without reference stream");
            for (int i = 0; i < 8; ++i) {
                const int64_t q = reader.read_se();
                if (q < -(1ll << 22) || q > (1ll << 22))
                    throw std::runtime_error("flsound: LPC coefficients out of bounds");
                spec.cross_coeffs.push_back(static_cast<int32_t>(q));
            }
        }
    } else {
        throw std::runtime_error("flsound: invalid predictor kind");
    }
    spec.use_nlms = reader.read_bit() != 0;
    if (spec.use_nlms) {
        // One NLMS stage: classic u3 order code (0-5) + u3 mu code,
        // or order code 6, the fine-mu escape (u3 classic order
        // code, then u4 fine-mu code; see kNlmsFineMus). Order
        // code 7, and a nested escape, must be refused.
        auto read_nlms_stage = [&](int& order, int& mu) {
            const uint64_t order_code = reader.read_bits(3);
            if (order_code < 6) {
                order = kNlmsOrders[order_code];
                mu = kNlmsMus[reader.read_bits(3)];
            } else if (order_code == 6) {
                const uint64_t inner_code = reader.read_bits(3);
                if (inner_code >= 6)
                    throw std::runtime_error("flsound: invalid NLMS order");
                order = kNlmsOrders[inner_code];
                mu = kNlmsFineMus[reader.read_bits(4)];
            } else {
                throw std::runtime_error("flsound: invalid NLMS order");
            }
        };
        read_nlms_stage(spec.nlms_order, spec.nlms_mu_q14);
        spec.use_nlms2 = reader.read_bit() != 0;
        if (spec.use_nlms2)
            read_nlms_stage(spec.nlms2_order, spec.nlms2_mu_q14);
        spec.use_signsign = reader.read_bit() != 0;
        if (spec.use_signsign) {
            const uint64_t order3_code = reader.read_bits(3);
            const uint64_t step_code = reader.read_bits(3);
            if (order3_code < 6) {
                spec.signsig_order = kNlmsOrders[order3_code];
                spec.signsig_step = kSignsigSteps[step_code];
                spec.signsig_mode = 0;
            } else {
                // Archival long sign-sign: order 512/1024, step code
                // reinterpreted (see kLongSignsigDenseSteps).
                spec.signsig_order = order3_code == 6 ? 512 : 1024;
                if (step_code < 4) {
                    spec.signsig_mode = 0;
                    spec.signsig_step = kLongSignsigDenseSteps[step_code];
                } else if (step_code < 7) {
                    spec.signsig_mode = 1;
                    spec.signsig_step =
                        kLongSignsigCombinerSteps[step_code - 4];
                } else {
                    throw std::runtime_error(
                        "flsound: invalid sign-sign step");
                }
            }
        }
    }
    if (spec.kind == 7 && section && section->declared) {
        spec.section_history = true;
        spec.segment_abs = section->frame_abs + offset;
    }
    validate_spec(spec);
    if (prev_lpc && (spec.kind == 3 || spec.kind == 4 ||
                     spec.kind == 5 || spec.kind == 7))
        *prev_lpc = spec;
    // Reconstructed values must fit the effective (post-wasted-bits)
    // stream width. Checking per sample keeps predictor history
    // bounded for crafted files and rejects out-of-range streams
    // before the wasted-bits shift in decode_frame can overflow.
    const int64_t stream_lo = -(1ll << (stream_bits - 1));
    const int64_t stream_hi = (1ll << (stream_bits - 1)) - 1;
    auto checked_stream_value = [&](int64_t v) {
        if (v < stream_lo || v > stream_hi)
            throw std::runtime_error("flsound: decoded stream value out of range");
        return v;
    };
    const size_t warm = warmup_count(spec, offset, len);
    for (size_t i = 0; i < warm; ++i) stream[offset + i] = reader.read_signed(stream_bits);
    EntropyMeta meta = meta_in;
    meta.depth = depth;
    meta.pred_kind = spec.kind;
    meta.order = spec.order;
    meta.nlms = spec.use_nlms;
    meta.nlms_order = spec.use_nlms ? spec.nlms_order : 0;
    meta.stage2 = spec.use_nlms && spec.use_nlms2;
    meta.signsign = spec.use_nlms && spec.use_signsign;
    const std::vector<int64_t> coded =
        read_residuals(reader, len - warm, cross, offset + warm, meta);
    if (capture)
        for (size_t i = 0; i < coded.size(); ++i)
            capture->store(offset + warm + i, coded[i]);
    const std::vector<int64_t> residuals = apply_nlms_decode(coded, spec);
    const size_t begin = offset + warm;
    if (spec.kind == 4 || spec.kind == 7) {
        // Warm-up can cover the whole segment (crafted lag far beyond
        // the segment): then there is no e history to seed, and
        // seeding it would read before the available history.
        if (residuals.empty()) return;
        // Coordinate accessor over absolute positions: in-frame
        // positions are decoded stream values; earlier positions
        // (section-history files only) are recomputed from retained
        // PCM history. The template sample at n-lag and the
        // e-history x samples use the same accessor, which is the
        // normative definition. Without the header flag the warm-up
        // rule keeps every referenced position inside the frame.
        const uint64_t frame_abs =
            (section && section->declared) ? section->frame_abs : 0;
        auto coord_at = [&](uint64_t pos) -> int64_t {
            if (pos >= frame_abs)
                return stream[static_cast<size_t>(pos - frame_abs)];
            return section->coord_at(pos);
        };
        const uint64_t begin_abs = frame_abs + begin;
        // e over [begin_abs-order, begin_abs+residuals.size()).
        std::vector<int64_t> e(
            static_cast<size_t>(spec.order) + residuals.size(), 0);
        for (int i = 0; i < spec.order; ++i) {
            const uint64_t m =
                begin_abs - static_cast<uint64_t>(spec.order) +
                static_cast<uint64_t>(i);
            e[static_cast<size_t>(i)] =
                coord_at(m) -
                floor_div_pow2(static_cast<int64_t>(spec.pitch_gain_q10) *
                                       coord_at(m - static_cast<uint64_t>(
                                                        spec.pitch_lag)) +
                                   512,
                               10);
        }
        for (size_t i = 0; i < residuals.size(); ++i) {
            const size_t idx = static_cast<size_t>(spec.order) + i;
            int64_t acc = 0;
            for (int j = 0; j < spec.order; ++j)
                acc += static_cast<int64_t>(
                           spec.coeffs[static_cast<size_t>(j)]) *
                       e[idx - 1 - static_cast<size_t>(j)];
            if (spec.shift > 0) acc += 1ll << (spec.shift - 1);
            e[idx] = residuals[i] + floor_div_pow2(acc, spec.shift);
            // e = x - template prediction, with x in stream range
            // and |gain| <= 2: |e| stays far below this bound
            // legitimately.
            if (e[idx] > (1ll << 40) || e[idx] < -(1ll << 40))
                throw std::runtime_error("flsound: decoded stream value out of range");
            const uint64_t n_abs = begin_abs + i;
            stream[begin + i] = checked_stream_value(
                e[idx] +
                floor_div_pow2(
                    static_cast<int64_t>(spec.pitch_gain_q10) *
                            coord_at(n_abs - static_cast<uint64_t>(
                                                 spec.pitch_lag)) +
                        512,
                    10));
        }
        return;
    }
    if (spec.kind == 6) {
        const std::vector<int64_t> model =
            synth_model_segment(spec.synth_block, *spec.synth_blocks, len);
        const int64_t e_limit = 1ll << std::min(stream_bits + 1, 40);
        const size_t base =
            begin > static_cast<size_t>(spec.order)
                ? begin - static_cast<size_t>(spec.order)
                : 0;
        std::vector<int64_t> e(begin - base + residuals.size(), 0);
        for (size_t n = base; n < begin; ++n) {
            const int64_t ev = stream[n] - (n >= offset ? model[n - offset] : 0);
            if (ev > e_limit || ev < -e_limit)
                throw std::runtime_error("flsound: decoded stream value out of range");
            e[n - base] = ev;
        }
        for (size_t i = 0; i < residuals.size(); ++i) {
            const size_t n = begin + i;
            const int64_t pred =
                spec.order > 0 ? lpc_predict(e, n - base, spec) : 0;
            const int64_t ev = residuals[i] + pred;
            if (ev > e_limit || ev < -e_limit)
                throw std::runtime_error("flsound: decoded stream value out of range");
            e[n - base] = ev;
            stream[n] = checked_stream_value(ev + model[n - offset]);
        }
        return;
    }
    for (size_t i = 0; i < residuals.size(); ++i) {
        const size_t n = begin + i;
        int64_t pred = 0;
        if (spec.kind == 2) pred = fixed_predict(stream, n, spec.order);
        if (spec.kind == 3) pred = lpc_predict(stream, n, spec);
        if (spec.kind == 5 && reference) pred = cross_predict(stream, *reference, n, spec);
        stream[n] = checked_stream_value(residuals[i] + pred);
    }
}

// ---------------------------------------------------------------------------
// Frames: channel decorrelation portfolio over segment-encoded streams.
// ---------------------------------------------------------------------------

struct FrameStreams {
    int mode = 0; // 0 independent, 1 mid/side, 2 left/side, 3 right/side, 4 generalized
    int32_t generalized_k = 0; // Q10 coefficient for mode 4.
    std::vector<std::vector<int64_t>> streams;
    std::vector<int> stream_bits;
};

FrameStreams decorrelate(const std::vector<std::vector<int32_t>>& planar, size_t offset, size_t len,
                         int bits_per_sample, int mode, int32_t generalized_k) {
    FrameStreams out;
    out.mode = mode;
    out.generalized_k = generalized_k;
    const size_t channels = planar.size();
    if (channels != 2 || mode == 0) {
        out.mode = 0;
        for (size_t c = 0; c < channels; ++c) {
            std::vector<int64_t> stream(len);
            for (size_t i = 0; i < len; ++i) stream[i] = planar[c][offset + i];
            out.streams.push_back(std::move(stream));
            out.stream_bits.push_back(bits_per_sample);
        }
        return out;
    }
    std::vector<int64_t> first(len), second(len);
    for (size_t i = 0; i < len; ++i) {
        const int64_t l = planar[0][offset + i];
        const int64_t r = planar[1][offset + i];
        switch (mode) {
            case 1: { // mid/side
                const int64_t side = l - r;
                first[i] = r + floor_div_pow2(side, 1);
                second[i] = side;
                break;
            }
            case 2: // left/side
                first[i] = l;
                second[i] = l - r;
                break;
            case 3: // right/side
                first[i] = r;
                second[i] = l - r;
                break;
            case 4: { // generalized: side = L - k*R, mid = R + side/2
                const int64_t side = l - floor_div_pow2(static_cast<int64_t>(generalized_k) * r, 10);
                first[i] = r + floor_div_pow2(side, 1);
                second[i] = side;
                break;
            }
            default:
                throw std::invalid_argument("invalid decorrelation mode");
        }
    }
    out.streams.push_back(std::move(first));
    out.streams.push_back(std::move(second));
    if (mode == 4) {
        out.stream_bits = {bits_per_sample + 1, bits_per_sample + 2};
    } else if (mode == 1) {
        out.stream_bits = {bits_per_sample + 1, bits_per_sample + 1};
    } else {
        out.stream_bits = {bits_per_sample, bits_per_sample + 1};
    }
    return out;
}

void recorrelate(const FrameStreams& in, std::vector<std::vector<int32_t>>& planar, size_t offset,
                 size_t len, int bits_per_sample) {
    const int64_t lo = -(1ll << (bits_per_sample - 1));
    const int64_t hi = (1ll << (bits_per_sample - 1)) - 1;
    auto checked = [&](int64_t v) {
        if (v < lo || v > hi) throw std::runtime_error("flsound: decoded sample out of range");
        return static_cast<int32_t>(v);
    };
    if (in.mode == 0) {
        for (size_t c = 0; c < planar.size(); ++c)
            for (size_t i = 0; i < len; ++i) planar[c][offset + i] = checked(in.streams[c][i]);
        return;
    }
    for (size_t i = 0; i < len; ++i) {
        const int64_t first = in.streams[0][i];
        const int64_t second = in.streams[1][i];
        int64_t l = 0, r = 0;
        switch (in.mode) {
            case 1:
                r = first - floor_div_pow2(second, 1);
                l = r + second;
                break;
            case 2:
                l = first;
                r = l - second;
                break;
            case 3:
                r = first;
                l = r + second;
                break;
            case 4:
                r = first - floor_div_pow2(second, 1);
                l = second + floor_div_pow2(static_cast<int64_t>(in.generalized_k) * r, 10);
                break;
            default:
                throw std::runtime_error("flsound: invalid decorrelation mode");
        }
        planar[0][offset + i] = checked(l);
        planar[1][offset + i] = checked(r);
    }
}

// --- Frame-boundary encoder checkpoint/resume (EncodeOptions) ---
// Scratch state only; never part of the .fls output. A frame payload
// depends only on the input PCM and the encode options (section
// history reads earlier input PCM, not decoded frames), so persisting
// exact payloads per planned frame and reassembling in fixed order
// reproduces an uninterrupted encode byte for byte.
std::string checkpoint_hex(const std::array<uint8_t, 32>& digest) {
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(64);
    for (uint8_t b : digest) {
        out.push_back(kHex[b >> 4]);
        out.push_back(kHex[b & 15]);
    }
    return out;
}

// Write tmp, fsync it, rename over the final name, then fsync the
// parent directory (POSIX). Rename alone is not durability: without
// the fsyncs a crash/VM restart can lose the payload, the meta, or
// the rename itself, silently discarding a checkpoint that exit 3
// reported as durable. (The meta hash check keeps that fail-closed
// -- a torn frame is re-encoded, never trusted -- but the finished
// frame's work is lost.) On Windows _commit flushes the file data;
// directory-entry durability relies on NTFS metadata journaling.
void checkpoint_write_atomic(const std::filesystem::path& path,
                             const uint8_t* data, size_t size) {
    std::filesystem::path tmp = path;
    tmp += ".tmp";
    {
#if defined(_WIN32)
        std::FILE* out = nullptr;
        if (_wfopen_s(&out, tmp.wstring().c_str(), L"wb") != 0) out = nullptr;
#else
        std::FILE* out = std::fopen(tmp.string().c_str(), "wb");
#endif
        if (!out) throw std::runtime_error("checkpoint: cannot write " + tmp.string());
        bool ok = size == 0 || std::fwrite(data, 1, size, out) == size;
        if (ok && std::fflush(out) != 0) ok = false;
        if (ok) {
#if defined(_WIN32)
            if (_commit(_fileno(out)) != 0) ok = false;
#else
            if (::fsync(::fileno(out)) != 0) ok = false;
#endif
        }
        if (std::fclose(out) != 0) ok = false;
        if (!ok) {
            std::error_code ec;
            std::filesystem::remove(tmp, ec);
            throw std::runtime_error("checkpoint: write failed " + tmp.string());
        }
    }
    std::error_code ec;
    std::filesystem::rename(tmp, path, ec);
    if (ec) { // Windows rename does not replace; remove then retry.
        std::filesystem::remove(path, ec);
        ec.clear();
        std::filesystem::rename(tmp, path, ec);
        if (ec) throw std::runtime_error("checkpoint: rename failed " + path.string());
    }
#if !defined(_WIN32)
    std::filesystem::path parent = path.parent_path();
    if (parent.empty()) parent = ".";
    const int dfd = ::open(parent.string().c_str(), O_RDONLY);
    if (dfd < 0)
        throw std::runtime_error("checkpoint: cannot sync dir " + parent.string());
    const bool synced = ::fsync(dfd) == 0;
    ::close(dfd);
    if (!synced)
        throw std::runtime_error("checkpoint: dir sync failed " + parent.string());
#endif
}

std::optional<std::vector<uint8_t>> checkpoint_read_file(
    const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return std::nullopt;
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(in),
                                std::istreambuf_iterator<char>());
}

std::filesystem::path checkpoint_frame_path(const std::string& dir, size_t index,
                                            const char* ext) {
    char name[64];
    std::snprintf(name, sizeof(name), "frame-%06zu.%s", index, ext);
    return std::filesystem::path(dir) / name;
}

// Frame meta hash (wave 145 hardening): binds the manifest
// fingerprint (via its SHA-256 hex, `binding`), the frame index and
// the used_section flag into the payload hash. Before this the hash
// covered the payload only, so the flag was unchecksummed (a 0/1
// flip parsed and changed the header must-understand bit) and a
// frame file transplanted from another encode/frame was adopted
// whenever its self-consistent meta travelled with it. Meta text
// format is unchanged; pre-hardening metas simply fail the hash
// and their frames are re-encoded (byte-identical output, lost
// work only -- do not port this to a pinned in-flight checkpoint
// dir mid-file). The domain string is not length-prefixed; that is
// safe only because every field is machine-generated from a fixed
// alphabet (64-hex binding, decimal index, one flag char) -- revisit
// if a field ever embeds user input or newlines. Binding is
// integrity against corruption/transplant, not authentication: a
// writer who can read manifest.txt can forge a hash-valid payload.
// Since manifest v2 (wave 193) the fingerprint binds the format
// and encoder-search versions and the D7/D4 lane flags, so a
// checkpoint from another search version or lane-flag state fails
// the manifest comparison before any frame is adopted -- provided
// search changes bump kEncoderSearchVersion as documented there.
std::string checkpoint_frame_hash(const std::string& binding, size_t index,
                                  bool used_section,
                                  const std::vector<uint8_t>& payload) {
    Sha256 h;
    const std::string domain = "flitzsound-frame-v2\n" + binding +
                               "\nframe=" + std::to_string(index) +
                               "\nused_section=" +
                               (used_section ? "1\n" : "0\n");
    h.update(reinterpret_cast<const uint8_t*>(domain.data()), domain.size());
    if (!payload.empty()) h.update(payload.data(), payload.size());
    return checkpoint_hex(h.finish());
}

// Persist one frame: payload first, then meta (size, bound SHA-256,
// used_section). Meta presence + hash match is the commit point; a
// crash between the two leaves an orphan payload that resume ignores.
void checkpoint_store_frame(const std::string& dir, size_t index,
                            const std::vector<uint8_t>& payload,
                            bool used_section, const std::string& binding) {
    checkpoint_write_atomic(checkpoint_frame_path(dir, index, "bin"),
                            payload.data(), payload.size());
    const std::string meta = std::to_string(payload.size()) + " " +
                             checkpoint_frame_hash(binding, index, used_section,
                                                   payload) +
                             (used_section ? " 1\n" : " 0\n");
    checkpoint_write_atomic(checkpoint_frame_path(dir, index, "meta"),
                            reinterpret_cast<const uint8_t*>(meta.data()),
                            meta.size());
}

// Load a checkpointed frame; nullopt (re-encode) on any inconsistency.
std::optional<std::pair<std::vector<uint8_t>, bool>> checkpoint_load_frame(
    const std::string& dir, size_t index, const std::string& binding) {
    const auto meta = checkpoint_read_file(checkpoint_frame_path(dir, index, "meta"));
    const auto payload = checkpoint_read_file(checkpoint_frame_path(dir, index, "bin"));
    if (!meta || !payload) return std::nullopt;
    const std::string text(meta->begin(), meta->end());
    // Manual parse of "<size> <64-hex> <0|1>" (std::sscanf is a
    // deprecated-CRT warning-as-error under MSVC /WX). Strict: any
    // deviation from the written format is an inconsistency.
    size_t pos = 0;
    size_t size = 0;
    if (pos >= text.size() || text[pos] < '0' || text[pos] > '9')
        return std::nullopt;
    while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') {
        const size_t digit = static_cast<size_t>(text[pos] - '0');
        if (size > (SIZE_MAX - digit) / 10) return std::nullopt;
        size = size * 10 + digit;
        ++pos;
    }
    if (pos >= text.size() || text[pos] != ' ') return std::nullopt;
    ++pos;
    if (pos + 64 > text.size()) return std::nullopt;
    const std::string hash = text.substr(pos, 64);
    for (char c : hash) {
        const bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        if (!hex) return std::nullopt;
    }
    pos += 64;
    if (pos + 2 > text.size() || text[pos] != ' ' ||
        (text[pos + 1] != '0' && text[pos + 1] != '1'))
        return std::nullopt;
    const int used_section = text[pos + 1] - '0';
    pos += 2;
    while (pos < text.size() &&
           (text[pos] == '\n' || text[pos] == '\r' || text[pos] == ' ' ||
            text[pos] == '\t'))
        ++pos;
    if (pos != text.size()) return std::nullopt;
    // A planned frame payload is never legitimately empty; an empty
    // adopted payload would assemble into an undecodable frame.
    if (size == 0 || size != payload->size()) return std::nullopt;
    if (checkpoint_frame_hash(binding, index, used_section == 1, *payload) !=
        hash)
        return std::nullopt;
    return std::pair{*payload, used_section == 1};
}


// --- Trial-level (sub-frame) checkpoint, effort <= 8 (wave 123) ---
// Inside a frame the exact-admission trials (decorrelation modes,
// swapped order, C8 DP, sparse-lane inner modes) are a short
// deterministic sequence; persisting each finished trial bounds a
// kill's loss to one trial instead of a whole frame. At effort <= 8
// the only cross-trial state is the incumbent payload/mode and the
// tried-mode list, both replayable from persisted trial payloads:
// warm-start specs are consumed only under joint_flags & 8 &&
// dds_extreme (effort >= 9), and residual records exist only for the
// dump, already incompatible with checkpointing. Effort >= 9 keeps
// frame-boundary behaviour. Trial files are additive scratch beside
// the frame files; the manifest format is unchanged, so existing
// frame checkpoints remain resumable and trial files found without a
// pre-existing matching manifest are never adopted (wave-120 rule).
struct TrialCheckpoint {
    std::string dir;
    // SHA-256 hex of the manifest fingerprint; bound into every
    // trial hash so a trial file transplanted from another
    // encode/frame/ordinal/prefix fails adoption and recomputes.
    std::string binding;
    size_t frame_index = 0;
    // File-name prefix distinguishing trial sequences within a frame
    // ("plain", "sparse<i>-lane<lane>") so ordinals cannot collide.
    std::string prefix;
    // Descriptor prefix binding the sequence identity (sparse lane
    // parameters) into every trial descriptor/hash.
    std::string descriptor_prefix;
    bool adopt = false; // Pre-existing matching manifest only.
    // Shared new-trial budget (checkpoint_trial_limit); null = no
    // limit. Claimed before computing a non-adopted trial.
    std::atomic<uint32_t>* budget = nullptr;
};

std::filesystem::path checkpoint_trial_path(const TrialCheckpoint& ctx,
                                            size_t ordinal,
                                            const char* ext) {
    char frame[32];
    std::snprintf(frame, sizeof(frame), "frame-%06zu", ctx.frame_index);
    char trial[32];
    std::snprintf(trial, sizeof(trial), ".trial-%02zu.", ordinal);
    return std::filesystem::path(ctx.dir) /
           (std::string(frame) + "." + ctx.prefix + trial + ext);
}

// SHA-256 over manifest binding + frame index + prefix + ordinal +
// descriptor + used-section flag + payload (wave 145 hardening).
// Before this the hash covered descriptor + flag + payload only:
// the filename bound frame/prefix/ordinal positionally, but a
// self-consistent bin+meta pair copied to another frame (same
// descriptor, e.g. mode=0) or another encode was adopted as-is.
// Pre-hardening trial metas fail the hash and recompute. As with
// the frame hash, the domain string is not length-prefixed and is
// safe only because binding/prefix/descriptor are machine-generated
// from fixed alphabets (no newlines; grid_sha is hex); revisit if
// a descriptor/prefix ever embeds user input. Integrity, not
// authentication (see checkpoint_frame_hash).
std::string checkpoint_trial_hash(const TrialCheckpoint& ctx, size_t ordinal,
                                  const std::string& descriptor,
                                  bool used_section,
                                  const std::vector<uint8_t>& payload) {
    Sha256 h;
    const std::string domain = "flitzsound-trial-v2\n" + ctx.binding +
                               "\nframe=" + std::to_string(ctx.frame_index) +
                               "\nprefix=" + ctx.prefix +
                               "\nordinal=" + std::to_string(ordinal) +
                               "\ndescriptor=" + descriptor +
                               "\nused_section=" +
                               (used_section ? "1\n" : "0\n");
    h.update(reinterpret_cast<const uint8_t*>(domain.data()), domain.size());
    if (!payload.empty()) h.update(payload.data(), payload.size());
    return checkpoint_hex(h.finish());
}

void checkpoint_store_trial(const TrialCheckpoint& ctx, size_t ordinal,
                            const std::string& descriptor,
                            const std::vector<uint8_t>& payload,
                            bool used_section) {
    checkpoint_write_atomic(checkpoint_trial_path(ctx, ordinal, "bin"),
                            payload.data(), payload.size());
    const std::string meta = descriptor + "\n" +
                             std::to_string(payload.size()) + " " +
                             checkpoint_trial_hash(ctx, ordinal, descriptor,
                                                   used_section, payload) +
                             (used_section ? " 1\n" : " 0\n");
    checkpoint_write_atomic(checkpoint_trial_path(ctx, ordinal, "meta"),
                            reinterpret_cast<const uint8_t*>(meta.data()),
                            meta.size());
}

// Load a persisted trial; nullopt (recompute) on any inconsistency,
// including a descriptor that does not match the trial about to run.
std::optional<std::pair<std::vector<uint8_t>, bool>> checkpoint_load_trial(
    const TrialCheckpoint& ctx, size_t ordinal,
    const std::string& descriptor) {
    if (!ctx.adopt) return std::nullopt;
    const auto meta =
        checkpoint_read_file(checkpoint_trial_path(ctx, ordinal, "meta"));
    const auto payload =
        checkpoint_read_file(checkpoint_trial_path(ctx, ordinal, "bin"));
    if (!meta || !payload) return std::nullopt;
    const std::string text(meta->begin(), meta->end());
    const size_t nl = text.find('\n');
    if (nl == std::string::npos || text.substr(0, nl) != descriptor)
        return std::nullopt;
    size_t pos = nl + 1;
    size_t size = 0;
    if (pos >= text.size() || text[pos] < '0' || text[pos] > '9')
        return std::nullopt;
    while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') {
        const size_t digit = static_cast<size_t>(text[pos] - '0');
        if (size > (SIZE_MAX - digit) / 10) return std::nullopt;
        size = size * 10 + digit;
        ++pos;
    }
    if (pos >= text.size() || text[pos] != ' ') return std::nullopt;
    ++pos;
    if (pos + 64 > text.size()) return std::nullopt;
    const std::string hash = text.substr(pos, 64);
    pos += 64;
    if (pos + 2 > text.size() || text[pos] != ' ' ||
        (text[pos + 1] != '0' && text[pos + 1] != '1'))
        return std::nullopt;
    const bool used_section = text[pos + 1] == '1';
    pos += 2;
    while (pos < text.size() &&
           (text[pos] == '\n' || text[pos] == '\r' || text[pos] == ' ' ||
            text[pos] == '\t'))
        ++pos;
    if (pos != text.size() || size != payload->size()) return std::nullopt;
    if (checkpoint_trial_hash(ctx, ordinal, descriptor, used_section,
                              *payload) != hash)
        return std::nullopt;
    return std::pair{*payload, used_section};
}

// Claim one new-trial slot; throws CheckpointIncomplete when the
// per-call trial budget is spent (caught in encode()'s worker, never
// allowed to escape a thread).
void checkpoint_claim_trial(const TrialCheckpoint& ctx) {
    if (!ctx.budget) return;
    uint32_t budget = ctx.budget->load();
    for (;;) {
        if (budget == 0)
            throw CheckpointIncomplete(
                "checkpoint trial limit reached in " + ctx.dir +
                "; resume with identical audio and options");
        if (ctx.budget->compare_exchange_weak(budget, budget - 1)) return;
    }
}

// Encodes one frame payload, trying decorrelation modes as a portfolio and
// keeping the smallest complete payload. Candidate trials are independent,
// which is what makes this stage GPU-parallelizable (docs/GPU.md); the CPU
// path here is the normative reference.
// When dump_records is non-null it receives the winning mode's leaf
// records (frame_index labels them); losing modes' records are dropped.
std::vector<uint8_t> encode_frame_plain(const AudioBuffer& audio, size_t offset, size_t len,
                                  int effort,
                                  std::vector<ResidualDumpRecord>* dump_records = nullptr,
                                  uint64_t frame_index = 0,
                                  uint64_t dump_frame_offset = UINT64_MAX,
                                  const SearchAccelerator* accelerator = nullptr,
                                  size_t nominal_frame_samples = 0,
                                  const SectionGraph* section_graph = nullptr,
                                  bool* used_section_history = nullptr,
                                  SegmentMeasureCache* measure_cache = nullptr,
                                  bool allow_wrapped_modes = true,
                                  TrialCheckpoint* trial_ckpt = nullptr) {
    EffortParams params = effort_params(effort);
    params.measure_cache = measure_cache;
    params.sample_rate = audio.sample_rate;
    params.accelerator = accelerator;
    if (nominal_frame_samples == 0) nominal_frame_samples = len;
    params.depth_offset = -segment_gate_depth(nominal_frame_samples);
    std::vector<std::pair<int, int32_t>> modes;
    int32_t regression_k = 0;
    bool have_regression_k = false;
    modes.emplace_back(0, 0);
    if (audio.channels == 2) {
        modes.emplace_back(1, 0);
        if (effort >= 3) {
            modes.emplace_back(2, 0);
            modes.emplace_back(3, 0);
        }
        if (effort >= 6) {
            double cov = 0, var_r = 0;
            for (size_t i = 0; i < len; ++i) {
                cov += static_cast<double>(audio.planar[0][offset + i]) *
                       static_cast<double>(audio.planar[1][offset + i]);
                const double r = static_cast<double>(audio.planar[1][offset + i]);
                var_r += r * r;
            }
            if (var_r > 0) {
                const double a = cov / var_r;
                const int32_t k = static_cast<int32_t>(
                    clamp_i64(std::llround(a * 1024.0), -2048, 2048));
                regression_k = k;
                have_regression_k = true;
                modes.emplace_back(4, k);
                if (effort >= 8) {
                    // A finer k ladder (+-16/32/128, gap 2 experiment
                    // 2026-12-16) measured worse on pop/Komiku (+187/
                    // +180 B): the energy pre-rank displaced better
                    // modes from the exact top-3. Per-segment k would
                    // need a format change (k is per-frame).
                    modes.emplace_back(4, static_cast<int32_t>(clamp_i64(k - 64, -2048, 2048)));
                    modes.emplace_back(4, static_cast<int32_t>(clamp_i64(k + 64, -2048, 2048)));
                    if (effort >= 9 && (params.joint_flags & 2)) {
                        // Finer/wider k ladder, additive only (see
                        // the pre-rank keep rule below): the earlier
                        // finer ladder regressed by displacing modes
                        // from the exact top-3, not by losing exact
                        // comparisons.
                        for (int dk : {-128, -32, 32, 128})
                            modes.emplace_back(
                                4, static_cast<int32_t>(
                                       clamp_i64(k + dk, -2048, 2048)));
                    }
                }
            }
        }
    }

    // Pre-rank modes by fixed-predictor residual energy and exact-encode
    // only the most promising few. The trials are independent, which is
    // also the GPU batch shape (docs/GPU.md).
    std::vector<std::pair<int, int32_t>> preranked = modes;
    if (modes.size() > 2) {
        std::vector<std::pair<double, size_t>> scored;
        for (size_t m = 0; m < modes.size(); ++m) {
            FrameStreams probe = decorrelate(audio.planar, offset, len, audio.bits_per_sample,
                                             modes[m].first, modes[m].second);
            double score = 0;
            for (const auto& stream : probe.streams) {
                double energy = 0;
                for (size_t i = 1; i < stream.size(); ++i) {
                    const double d = static_cast<double>(stream[i] - stream[i - 1]);
                    energy += d * d;
                }
                score += std::log1p(energy / static_cast<double>(std::max<size_t>(len, 1)));
            }
            scored.emplace_back(score, m);
        }
        std::sort(scored.begin(), scored.end());
        preranked.clear();
        for (const auto& [score, index] : scored) {
            (void)score;
            preranked.push_back(modes[index]);
        }
        const size_t keep = effort >= 8 ? 3 : 2;
        std::vector<std::pair<int, int32_t>> kept;
        for (size_t i = 0; i < std::min(keep, scored.size()); ++i)
            kept.push_back(modes[scored[i].second]);
        if (effort >= 9 && (params.joint_flags & 2)) {
            // Joint decorrelation: exact-encode the next two
            // pre-ranked modes (including the finer k ladder) as
            // additive trials. The energy pre-rank is a
            // fixed-predictor proxy; it cannot price how the full
            // LPC+cascade+DDS stack codes each decorrelated stream.
            // Keeping the pre-ranked top-3 first makes this a pure
            // superset of the current search; two extra modes bound
            // the cost at 5/3 of the current frame search.
            size_t extra = 0;
            for (const auto& [score, index] : scored) {
                (void)score;
                if (extra >= 2) break;
                bool already = false;
                for (const auto& mode : kept)
                    if (mode == modes[index]) already = true;
                if (!already) {
                    kept.push_back(modes[index]);
                    ++extra;
                }
            }
        }
        modes = kept;
    }

    struct ModeResult {
        std::vector<uint8_t> payload;
        bool used_section_history = false;
        std::vector<ResidualDumpRecord> records;
        // Winning leaf spec per stream, for warm-starting the
        // wave-3 decorrelation coordinate trials.
        std::vector<PredictorSpec> winning_specs;
    };
    // swap=true encodes the frame in swapped stream order (frame
    // mode 7, wave-6 C5 reverse): stream 1's segment tree first,
    // then stream 0 with the cross residuals / reference stream /
    // bundled C5 partner taken from stream 1. Exact-admission
    // trialled against the plain frame at effort >= 5 (see below).
    auto encode_mode = [&](int mode, int32_t k,
                           const std::vector<PredictorSpec>* warm_specs,
                           bool swap = false) {
        ModeResult result;
        result.winning_specs.assign(audio.channels, PredictorSpec{});

        FrameStreams frame = decorrelate(audio.planar, offset, len, audio.bits_per_sample, mode, k);
        BitWriter w;
        if (swap) w.write_bits(7, 3); // Swapped-order frame.
        w.write_bits(static_cast<uint64_t>(frame.mode), 3);
        if (frame.mode == 4) w.write_se(frame.generalized_k);
        std::vector<int64_t> shifted_first;
        CrossResiduals cross;
        cross.resize(len);
        std::vector<ResidualDumpRecord> mode_records;
        // Decode order: stream indices in the order their segment
        // trees are stored. The second decoded stream gets the
        // reference stream and cross residuals of the first.
        std::vector<size_t> decode_order;
        for (size_t s = 0; s < frame.streams.size(); ++s)
            decode_order.push_back(s);
        if (swap && decode_order.size() == 2)
            std::swap(decode_order[0], decode_order[1]);
        for (size_t di = 0; di < decode_order.size(); ++di) {
            const size_t s = decode_order[di];
            // Wasted bits: common trailing zero bits of the whole stream
            // (e.g. 16-bit content padded to 24-bit) are stored once as a
            // count and shifted out before prediction. Exact by
            // construction; FLAC does the same per subframe.
            uint64_t or_all = 0;
            for (int64_t v : frame.streams[s]) or_all |= static_cast<uint64_t>(v);
            // The count is stored in u5, so it caps at 31 even though
            // 32-bit stereo streams are 33/34 bits wide: an uncapped
            // count for a silent/padded 32-bit stream would truncate
            // in the bitstream and corrupt the frame.
            const int wasted_cap = std::min(frame.stream_bits[s] - 1, 31);
            int wasted = 0;
            while (wasted < wasted_cap && ((or_all >> wasted) & 1u) == 0)
                ++wasted;
            if (or_all == 0) wasted = wasted_cap;
            w.write_bits(static_cast<uint64_t>(wasted), 5);
            std::vector<int64_t> shifted = frame.streams[s];
            if (wasted > 0)
                for (int64_t& v : shifted) v >>= wasted;
            const std::vector<int64_t>* reference =
                (di == 1 && frame.streams.size() == 2) ? &shifted_first : nullptr;
            ResidualDumpContext dump_context;
            dump_context.frame_index = frame_index;
            dump_context.frame_offset =
                dump_frame_offset == UINT64_MAX ? offset : dump_frame_offset;
            dump_context.stream = static_cast<int>(s);
            dump_context.decorrelation_mode = frame.mode;
            dump_context.generalized_k = frame.generalized_k;
            dump_context.stream_bits = frame.stream_bits[s];
            dump_context.wasted_bits = wasted;
            const int gate_depth = segment_gate_depth(nominal_frame_samples);
            dump_context.depth_offset = -gate_depth;
            // Records are also collected for stereo without a dump:
            // stream 0's chosen coded residuals feed stream 1's
            // cross mode (exact-trialled per leaf).
            const bool collect_records =
                dump_records || frame.streams.size() == 2;
            const PredictorSpec* warm_spec =
                warm_specs && s < warm_specs->size() &&
                        (*warm_specs)[s].kind >= 2
                    ? &(*warm_specs)[s]
                    : nullptr;
            SectionStreamContext section_ctx;
            if (section_graph && !section_graph->empty()) {
                section_ctx.graph = section_graph;
                section_ctx.audio = &audio;
                section_ctx.frame_abs = offset;
                section_ctx.mode = frame.mode;
                section_ctx.generalized_k = frame.generalized_k;
                section_ctx.wasted = wasted;
                section_ctx.stream_index = static_cast<int>(s);
                params.section = &section_ctx;
            } else {
                params.section = nullptr;
            }
            if (measure_cache) {
                // Cache identity: everything the segment search reads
                // besides offset/length and prev_lpc (stream content
                // is fixed by mode/k/wasted for this frame; decode
                // order/swap fix which stream supplies the reference
                // and cross residuals).
                params.measure_prefix =
                    (static_cast<uint64_t>(frame.mode) << 56) ^
                    (static_cast<uint64_t>(
                         static_cast<uint32_t>(frame.generalized_k))
                     << 24) ^
                    (static_cast<uint64_t>(s) << 16) ^
                    (static_cast<uint64_t>(swap ? 1 : 0) << 14) ^
                    (static_cast<uint64_t>(di) << 13) ^
                    (static_cast<uint64_t>(wasted) << 8) ^
                    static_cast<uint64_t>(frame.stream_bits[s]);
                if (di == 1 && frame.streams.size() == 2 &&
                    !measure_cache->reuse_phase)
                    measure_cache->first_cross[params.measure_prefix] =
                        cross;
            }
            params.entropy_meta.stream = static_cast<int>(s);
            params.entropy_meta.stream_bits = frame.stream_bits[s];
            params.entropy_meta.wasted = wasted;
            params.entropy_meta.decorr = frame.mode;
            SegmentResult segment = encode_segment(
                shifted, 0, len, frame.stream_bits[s] - wasted, params, gate_depth,
                reference, collect_records ? &dump_context : nullptr,
                di == 1 && frame.streams.size() == 2 ? &cross : nullptr,
                warm_spec);
            params.section = nullptr;
            result.used_section_history =
                result.used_section_history || segment.used_section_history;
            if (segment.has_winning_spec)
                result.winning_specs[s] = segment.winning_spec;
            if (di == 0) {
                shifted_first = shifted;
                for (const ResidualDumpRecord& record : segment.records) {
                    if (record.entropy_method < 0) continue;
                    for (size_t i = 0; i < record.coded_residuals.size(); ++i)
                        cross.store(record.segment_offset + record.warmup + i,
                                    record.coded_residuals[i]);
                }
            }
            append_writer(w, segment.writer);
            mode_records.insert(mode_records.end(),
                                std::make_move_iterator(segment.records.begin()),
                                std::make_move_iterator(segment.records.end()));
        }
        result.payload = w.finish();
        result.records = std::move(mode_records);
        return result;
    };

    std::vector<uint8_t> best;
    bool best_used_section = false;
    std::vector<ResidualDumpRecord> best_records;
    std::pair<int, int32_t> best_mode{0, 0};
    std::vector<PredictorSpec> best_winning;
    std::vector<std::pair<int, int32_t>> tried_modes;
    // Trial-level checkpoint (effort <= 8 only; see TrialCheckpoint).
    // Adopted trials carry payload + used-section only: winning specs
    // and records are inert at effort <= 8 (warm-start consumption is
    // gated on joint_flags & 8 && dds_extreme; records feed only the
    // dump, incompatible with checkpointing).
    const bool trial_active =
        trial_ckpt != nullptr && effort <= 8 && dump_records == nullptr;
    size_t trial_ordinal = 0;
    auto checkpointed_trial = [&](const std::string& descriptor,
                                  auto&& compute) -> ModeResult {
        if (!trial_active) return compute();
        const std::string full = trial_ckpt->descriptor_prefix + descriptor;
        const size_t ordinal = trial_ordinal++;
        if (auto loaded =
                checkpoint_load_trial(*trial_ckpt, ordinal, full);
            loaded && !loaded->first.empty()) {
            // An empty payload is never a legitimate mode/swap trial
            // result (only the DP trial persists an empty marker,
            // handled at its own site): adopting one would make it
            // the incumbent best (size 0) and suppress every real
            // trial. Fall through and recompute instead.
            ModeResult result;
            result.payload = std::move(loaded->first);
            result.used_section_history = loaded->second;
            result.winning_specs.assign(audio.channels, PredictorSpec{});
            return result;
        }
        checkpoint_claim_trial(*trial_ckpt);
        ModeResult result = compute();
        checkpoint_store_trial(*trial_ckpt, ordinal, full, result.payload,
                               result.used_section_history);
        return result;
    };
    auto try_mode = [&](int mode, int32_t k, bool warm_start) {
        for (const auto& tried : tried_modes)
            if (tried == std::pair<int, int32_t>{mode, k}) return false;
        tried_modes.emplace_back(mode, k);
        ModeResult result = checkpointed_trial(
            "mode=" + std::to_string(mode) + " k=" + std::to_string(k) +
                " swap=0",
            [&] {
                return encode_mode(
                    mode, k,
                    warm_start && !best_winning.empty() ? &best_winning
                                                        : nullptr);
            });
        if (!result.payload.empty() &&
            (best.empty() || result.payload.size() < best.size())) {
            best_used_section = result.used_section_history;
            best = std::move(result.payload);
            best_records = std::move(result.records);
            best_mode = {mode, k};
            best_winning = std::move(result.winning_specs);
            return true;
        }
        return false;
    };
    for (const auto& [mode, k] : modes) try_mode(mode, k, false);
    // Wave-3 decorrelation coordinate search (effort 9): the joint
    // search exact-encodes the pre-ranked top-5 modes; the energy
    // pre-rank still decides which modes exist at all, and the
    // generalized coefficient only ever sits on the coarse ladder
    // around the regression estimate, which prices side-stream
    // energy, not the full LPC+cascade+DDS coded size of both
    // streams. Coordinate descent on the exact objective: the
    // next two pre-ranked modes, then generalized-k steps of
    // +-16 and +-8 around the current winner (re-centring while
    // a step wins, bounded trials). Every trial is a complete
    // exact frame encode warm-started from the winner's segment
    // specs, admitted only when strictly smaller, so the search
    // is a strict superset of the joint search.
    if (effort >= 9 && (params.joint_flags & 64) &&
        audio.channels == 2 && len >= 8192) {
        size_t extra = 0;
        for (const auto& [mode, k] : preranked) {
            if (extra >= 2) break;
            bool already = false;
            for (const auto& tried : tried_modes)
                if (tried == std::pair<int, int32_t>{mode, k})
                    already = true;
            if (!already) {
                try_mode(mode, k, true);
                ++extra;
            }
        }
        if (have_regression_k) {
            int32_t centre =
                best_mode.first == 4 ? best_mode.second : regression_k;
            int k_trials = 0;
            for (int step : {16, 8}) {
                bool moved = true;
                while (moved && k_trials < 4) {
                    moved = false;
                    for (int sign : {-1, 1}) {
                        if (k_trials >= 4) break;
                        const int32_t k = static_cast<int32_t>(clamp_i64(
                            centre + sign * step, -2048, 2048));
                        bool already = false;
                        for (const auto& tried : tried_modes)
                            if (tried ==
                                std::pair<int, int32_t>{4, k})
                                already = true;
                        if (already) continue;
                        ++k_trials;
                        if (try_mode(4, k, true) &&
                            best_mode.first == 4) {
                            centre = best_mode.second;
                            moved = true;
                        }
                    }
                }
            }
        }
    }
    // Swapped-order frame trial (wave-6 C5 reverse, frame mode 7;
    // docs/EXTREME.md "C-series deeper (wave 6)"): stream 1 decoded
    // first loses the cross context and forward bundled C5, stream
    // 0 decoded second gains reverse C5 + cross context + kind-5
    // reference from stream 1. Held-out frame-level exact admission
    // on effort-5 dumps: -0.021% (bundle payload) to -0.026%
    // (time-varying alpha, not integrated) of leaf entropy bits,
    // 202/297 frames winning. The trial re-encodes the winning
    // decorrelation mode in swapped order with the full segment
    // search (warm-started from the winner's specs) and is admitted
    // only when the complete frame payload is strictly smaller, so
    // it cannot regress a frame. Runs under the section-measure
    // instrument too: omitting it from both A/B variants broke
    // the measured delta whenever it won asymmetrically
    // (2026-12-20 section_measure CI failure); the measure cache
    // prefix carries the decode order so swapped-order segment
    // results never alias plain-order ones.
    if (effort >= 5 && audio.channels == 2 && len >= 8192 &&
        allow_wrapped_modes && !best.empty()) {
        ModeResult result = checkpointed_trial(
            "mode=" + std::to_string(best_mode.first) +
                " k=" + std::to_string(best_mode.second) + " swap=1",
            [&] {
                return encode_mode(
                    best_mode.first, best_mode.second,
                    best_winning.empty() ? nullptr : &best_winning,
                    /*swap=*/true);
            });
        if (!result.payload.empty() && result.payload.size() < best.size()) {
            best_used_section = result.used_section_history;
            best = std::move(result.payload);
            best_records = std::move(result.records);
            best_winning = std::move(result.winning_specs);
        }
    }
    // Bundled C8 DP segmentation frame trial (effort >= 8, frame
    // mode 6; docs/EXTREME.md "C8 DP segmentation", docs/FORMAT.md
    // "DP-segmented frame"): dynamic programming over segment
    // boundaries on a 4096-sample lattice with candidate interval
    // lengths {4096,8192,16384,24576,32768,49152} (plus a final partial
    // interval to the frame end), instead of only the dyadic split
    // tree. Interval costs in the DP are the prototype's exact
    // screening coder (OLS-16 shift-12, coefficients and ue length
    // syntax charged, exact optimal Rice bits): exact-cost DP over
    // that coder was -0.31% vs dyadic greedy held-out, and pricing
    // every interval with the full segment search measured >3.6x
    // the plain effort-8 encode time on a 3 s crop before finishing
    // (2026-12-20), so the full search is spent only where it
    // decides: the DP-chosen intervals are exact-encoded with the
    // bounded segment search (no DDS/template/section trials
    // inside intervals, so the trial never uses section history),
    // then each interior boundary is exact-refined by +-4096
    // shifts of its two adjacent intervals. (Lattice refined
    // 8192 -> 4096 in wave 6: screening-coder DP -0.88% at 4096
    // and -1.22% at 2048 vs the 8192 lattice, 33/33 held-out
    // tracks; docs/EXTREME.md "C-series deeper (wave 6)".) The whole DP frame
    // (mode 6 + inner decorrelation mode + per-stream interval
    // counts/lengths, all charged) is admitted only when strictly
    // smaller than the plain frame payload, so it cannot regress
    // a frame. Runs under the section-measure instrument too
    // (the instrument replicates the file encode; DP intervals
    // themselves stay cache-free and section-free in both), and
    // is skipped below 131072 samples where boundary syntax
    // cannot amortize.
    bool dp_trial_done = false;
    bool dp_trial_pending = false;
    size_t dp_trial_ordinal = 0;
    std::string dp_trial_descriptor;
    if (trial_active && params.try_c8_dp && len >= 131072 &&
        allow_wrapped_modes && !best.empty()) {
        dp_trial_descriptor = trial_ckpt->descriptor_prefix +
                              "dp mode=" + std::to_string(best_mode.first) +
                              " k=" + std::to_string(best_mode.second);
        dp_trial_ordinal = trial_ordinal++;
        if (auto loaded = checkpoint_load_trial(
                *trial_ckpt, dp_trial_ordinal, dp_trial_descriptor)) {
            // An empty persisted payload marks a finished DP trial
            // that produced nothing (dp_ok false); never admitted.
            if (!loaded->first.empty() &&
                loaded->first.size() < best.size()) {
                best = std::move(loaded->first);
                best_records.clear();
                best_used_section = false;
            }
            dp_trial_done = true;
        } else {
            checkpoint_claim_trial(*trial_ckpt);
            dp_trial_pending = true;
        }
    }
    if (!dp_trial_done && params.try_c8_dp && len >= 131072 &&
        allow_wrapped_modes && !best.empty()) {
        EffortParams dp_params = params;
        dp_params.section = nullptr;
        dp_params.measure_cache = nullptr;
        dp_params.try_template = false;
        dp_params.dds_search = false;
        dp_params.dds_extreme = false;
        dp_params.joint_flags = 0;
        // Bounded interval search: the DP frame must beat the plain
        // frame that already paid the full search, so intervals get
        // a leaner portfolio (no synth/pitch/gain-trend trials, one
        // NLMS base, two exact candidates). Bundled C4/C5 stays on:
        // it is the other half of this lane.
        dp_params.exact_candidates = 2;
        dp_params.nlms_bases = 1;
        dp_params.try_synth = false;
        dp_params.try_pitch = false;
        dp_params.try_gain_trend = false;
        dp_params.try_inherit = false; // Interval cache is prev-independent.
        dp_params.lpc_orders = {8, 16, 24};
        const int mode = best_mode.first;
        const int32_t k = best_mode.second;
        FrameStreams frame = decorrelate(audio.planar, offset, len,
                                         audio.bits_per_sample, mode, k);
        BitWriter w;
        w.write_bits(6, 3); // DP-segmented frame.
        w.write_bits(static_cast<uint64_t>(frame.mode), 3);
        if (frame.mode == 4) w.write_se(frame.generalized_k);
        std::vector<int64_t> shifted_first;
        CrossResiduals cross;
        cross.resize(len);
        std::vector<ResidualDumpRecord> dp_records;
        bool dp_ok = true;
        for (size_t s = 0; s < frame.streams.size() && dp_ok; ++s) {
            uint64_t or_all = 0;
            for (int64_t v : frame.streams[s])
                or_all |= static_cast<uint64_t>(v);
            const int wasted_cap = std::min(frame.stream_bits[s] - 1, 31);
            int wasted = 0;
            while (wasted < wasted_cap && ((or_all >> wasted) & 1u) == 0)
                ++wasted;
            if (or_all == 0) wasted = wasted_cap;
            std::vector<int64_t> shifted = frame.streams[s];
            if (wasted > 0)
                for (int64_t& v : shifted) v >>= wasted;
            const std::vector<int64_t>* reference =
                (s == 1 && frame.streams.size() == 2) ? &shifted_first
                                                      : nullptr;
            const CrossResiduals* stream_cross =
                (s == 1 && frame.streams.size() == 2) ? &cross : nullptr;
            dp_params.entropy_meta.stream = static_cast<int>(s);
            dp_params.entropy_meta.stream_bits = frame.stream_bits[s];
            dp_params.entropy_meta.wasted = wasted;
            dp_params.entropy_meta.decorr = frame.mode;
            // DP over lattice positions, screening-coder costs.
            std::vector<size_t> positions;
            for (size_t p = 0; p < len; p += 4096) positions.push_back(p);
            positions.push_back(len);
            const size_t np = positions.size();
            const size_t kInf = SIZE_MAX / 4;
            std::vector<size_t> dp(np, kInf);
            std::vector<int> prev(np, -1);
            std::map<std::pair<size_t, size_t>, size_t> proxy_costs;
            auto proxy_cost = [&](size_t pos, size_t interval_len) {
                const auto key = std::make_pair(pos, interval_len);
                const auto it = proxy_costs.find(key);
                if (it != proxy_costs.end()) return it->second;
                size_t cost = kInf;
                std::vector<double> coeffs;
                PredictorSpec spec;
                spec.kind = 3;
                spec.order = 16;
                spec.shift = 12;
                if (ols_coefficients(shifted, pos, interval_len, 16,
                                     coeffs) &&
                    quantize_coefficients(coeffs, spec.shift,
                                          spec.coeffs)) {
                    const std::vector<int64_t>& residuals =
                        compute_residuals(shifted, pos, interval_len, spec,
                                          reference);
                    int rice_k = 0;
                    cost = ue_bits(interval_len - 1) + 3 + 6 + 5 + 1 +
                           2 + 5 + best_rice_bits(residuals, rice_k);
                    for (int32_t q : spec.coeffs) {
                        const uint64_t mapped =
                            q <= 0 ? static_cast<uint64_t>(-static_cast<int64_t>(q)) * 2
                                   : static_cast<uint64_t>(q) * 2 - 1;
                        cost += ue_bits(mapped);
                    }
                }
                proxy_costs.emplace(key, cost);
                return cost;
            };
            dp[0] = 0;
            const size_t lengths[] = {4096, 8192, 16384, 24576, 32768, 49152};
            for (size_t i = 0; i + 1 < np; ++i) {
                if (dp[i] == kInf) continue;
                const size_t pos = positions[i];
                auto try_edge = [&](size_t end) {
                    if (end <= pos || end > len) return;
                    size_t j = i + 1;
                    while (j < np && positions[j] < end) ++j;
                    if (j >= np || positions[j] != end) return;
                    const size_t cost =
                        dp[i] + proxy_cost(pos, end - pos);
                    if (cost < dp[j]) {
                        dp[j] = cost;
                        prev[j] = static_cast<int>(i);
                    }
                };
                for (size_t interval_len : lengths)
                    try_edge(pos + interval_len);
                if (len - pos >= 4096 && len - pos <= 65536)
                    try_edge(len);
            }
            if (dp[np - 1] == kInf) {
                dp_ok = false;
                break;
            }
            std::vector<std::pair<size_t, size_t>> chosen;
            for (int j = static_cast<int>(np) - 1; j > 0;) {
                const int i = prev[static_cast<size_t>(j)];
                if (i < 0) {
                    dp_ok = false;
                    break;
                }
                chosen.emplace_back(positions[static_cast<size_t>(i)],
                                    positions[static_cast<size_t>(j)] -
                                        positions[static_cast<size_t>(i)]);
                j = i;
            }
            if (!dp_ok) break;
            std::reverse(chosen.begin(), chosen.end());
            // Exact-encode chosen intervals (bounded search), then
            // exact-refine each interior boundary by +-4096.
            std::map<std::pair<size_t, size_t>, SegmentResult> intervals;
            auto exact_interval = [&](size_t pos, size_t interval_len)
                -> const SegmentResult& {
                const auto key = std::make_pair(pos, interval_len);
                auto it = intervals.find(key);
                if (it == intervals.end()) {
                    SegmentResult seg = encode_segment(
                        shifted, pos, interval_len,
                        frame.stream_bits[s] - wasted, dp_params,
                        segment_gate_depth(interval_len), reference,
                        nullptr, stream_cross, nullptr);
                    it = intervals.emplace(key, std::move(seg)).first;
                }
                return it->second;
            };
            auto exact_bits = [&](size_t pos, size_t interval_len) {
                return ue_bits(interval_len - 1) +
                       exact_interval(pos, interval_len)
                           .writer.bit_count();
            };
            for (const auto& [pos, interval_len] : chosen)
                (void)exact_interval(pos, interval_len);
            for (size_t b = 0; b + 1 < chosen.size(); ++b) {
                const size_t left_pos = chosen[b].first;
                const size_t boundary = left_pos + chosen[b].second;
                const size_t right_end =
                    chosen[b + 1].first + chosen[b + 1].second;
                size_t best_boundary = boundary;
                const size_t best_cost =
                    exact_bits(left_pos, boundary - left_pos) +
                    exact_bits(boundary, right_end - boundary);
                // Proxy-screen the two shifts; exact-trial only the
                // proxy-best shift when it beats the current
                // boundary in the screening coder.
                const size_t proxy_current =
                    proxy_cost(left_pos, boundary - left_pos) +
                    proxy_cost(boundary, right_end - boundary);
                size_t proxy_best = proxy_current;
                size_t cand_boundary = boundary;
                for (int shift : {-4096, 4096}) {
                    const int64_t cand =
                        static_cast<int64_t>(boundary) + shift;
                    if (cand - static_cast<int64_t>(left_pos) < 4096 ||
                        static_cast<int64_t>(right_end) - cand < 4096)
                        continue;
                    const size_t cand_b = static_cast<size_t>(cand);
                    const size_t proxy =
                        proxy_cost(left_pos, cand_b - left_pos) +
                        proxy_cost(cand_b, right_end - cand_b);
                    if (proxy < proxy_best) {
                        proxy_best = proxy;
                        cand_boundary = cand_b;
                    }
                }
                if (cand_boundary != boundary) {
                    const size_t cost =
                        exact_bits(left_pos, cand_boundary - left_pos) +
                        exact_bits(cand_boundary,
                                   right_end - cand_boundary);
                    if (cost < best_cost) best_boundary = cand_boundary;
                }
                chosen[b].second = best_boundary - left_pos;
                chosen[b + 1].first = best_boundary;
                chosen[b + 1].second = right_end - best_boundary;
            }
            w.write_bits(static_cast<uint64_t>(wasted), 5);
            w.write_ue(chosen.size() - 1);
            for (const auto& [pos, interval_len] : chosen) {
                w.write_ue(interval_len - 1);
                append_writer(
                    w, intervals.at(std::make_pair(pos, interval_len))
                           .writer);
            }
            // Records for cross residuals (stream 0) and the dump:
            // re-encode chosen intervals with record collection.
            // The search is deterministic in (stream, interval,
            // params, reference, cross), so this reproduces the
            // DP-priced writers exactly; only the records are new.
            if ((s == 0 && frame.streams.size() == 2) || dump_records) {
                ResidualDumpContext dump_context;
                dump_context.frame_index = frame_index;
                dump_context.frame_offset =
                    dump_frame_offset == UINT64_MAX ? offset
                                                    : dump_frame_offset;
                dump_context.stream = static_cast<int>(s);
                dump_context.decorrelation_mode = frame.mode;
                dump_context.generalized_k = frame.generalized_k;
                dump_context.stream_bits = frame.stream_bits[s];
                dump_context.wasted_bits = wasted;
                dump_context.depth_offset =
                    -segment_gate_depth(nominal_frame_samples);
                for (const auto& [pos, interval_len] : chosen) {
                    SegmentResult seg = encode_segment(
                        shifted, pos, interval_len,
                        frame.stream_bits[s] - wasted, dp_params,
                        segment_gate_depth(interval_len), reference,
                        &dump_context, stream_cross, nullptr);
                    if (s == 0 && frame.streams.size() == 2)
                        for (const ResidualDumpRecord& record :
                             seg.records) {
                            if (record.entropy_method < 0) continue;
                            for (size_t i = 0;
                                 i < record.coded_residuals.size(); ++i)
                                cross.store(record.segment_offset +
                                                record.warmup + i,
                                            record.coded_residuals[i]);
                        }
                    dp_records.insert(
                        dp_records.end(),
                        std::make_move_iterator(seg.records.begin()),
                        std::make_move_iterator(seg.records.end()));
                }
            }
            if (s == 0) shifted_first = shifted;
        }
        if (dp_ok) {
            std::vector<uint8_t> payload = w.finish();
            if (dp_trial_pending)
                checkpoint_store_trial(*trial_ckpt, dp_trial_ordinal,
                                       dp_trial_descriptor, payload, false);
            if (payload.size() < best.size()) {
                best = std::move(payload);
                best_records = std::move(dp_records);
                best_used_section = false;
            }
        } else if (dp_trial_pending) {
            checkpoint_store_trial(*trial_ckpt, dp_trial_ordinal,
                                   dp_trial_descriptor, {}, false);
        }
    }
    if (used_section_history) *used_section_history = best_used_section;
    if (dump_records) *dump_records = std::move(best_records);
    return best;
}

void decode_frame_plain(const uint8_t* payload, size_t payload_size, AudioBuffer& audio,
                  size_t offset, size_t len,
                  const SectionHistory* section = nullptr,
                  bool allow_dp = true) {
    BitReader reader(payload, payload_size);
    FrameStreams frame;
    frame.mode = static_cast<int>(reader.read_bits(3));
    // Mode 6: DP-segmented frame (docs/FORMAT.md); an inner
    // decorrelation mode 0-4 follows, then per stream a list of
    // segment-tree intervals tiling the frame. Mode 7: swapped-order
    // frame (wave-6 C5 reverse); an inner decorrelation mode 0-4
    // follows, then stream 1's segment tree, then stream 0's, with
    // cross residuals / reference taken from stream 1.
    const bool dp_segmented = frame.mode == 6 && allow_dp;
    const bool swapped = frame.mode == 7 && allow_dp;
    if (dp_segmented || swapped)
        frame.mode = static_cast<int>(reader.read_bits(3));
    if (frame.mode > 4) throw std::runtime_error("flsound: invalid decorrelation mode");
    if (frame.mode == 4) {
        const int64_t k = reader.read_se();
        if (k < -2048 || k > 2048)
            throw std::runtime_error("flsound: generalized coefficient out of bounds");
        frame.generalized_k = static_cast<int32_t>(k);
    }
    if (audio.channels != 2 && frame.mode != 0)
        throw std::runtime_error("flsound: stereo mode in non-stereo stream");
    if (swapped && audio.channels != 2)
        throw std::runtime_error("flsound: swapped frame in non-stereo stream");
    const size_t stream_count = audio.channels;
    // Stream bit widths must match decorrelate() exactly.
    if (frame.mode == 0) {
        frame.stream_bits.assign(stream_count, audio.bits_per_sample);
    } else if (frame.mode == 4) {
        frame.stream_bits = {audio.bits_per_sample + 1, audio.bits_per_sample + 2};
    } else if (frame.mode == 1) {
        frame.stream_bits = {audio.bits_per_sample + 1, audio.bits_per_sample + 1};
    } else {
        frame.stream_bits = {audio.bits_per_sample, audio.bits_per_sample + 1};
    }
    frame.streams.assign(stream_count, std::vector<int64_t>(len, 0));
    // The second stream's cross predictor references the first stream
    // in its wasted-bit-shifted domain, so the first stream's shift
    // is deferred until both are decoded instead of copying it.
    int wasted_first = 0;
    size_t first_stream = 0;
    CrossResiduals cross;
    cross.resize(len);
    std::vector<size_t> decode_order;
    for (size_t s = 0; s < stream_count; ++s) decode_order.push_back(s);
    if (swapped && decode_order.size() == 2)
        std::swap(decode_order[0], decode_order[1]);
    for (size_t di = 0; di < decode_order.size(); ++di) {
        const size_t s = decode_order[di];
        PredictorSpec prev_lpc; // Coefficient-inheritance state.
        const int wasted = static_cast<int>(reader.read_bits(5));
        if (wasted >= frame.stream_bits[s])
            throw std::runtime_error("flsound: wasted-bits count out of range");
        const std::vector<int64_t>* reference =
            (di == 1 && stream_count == 2)
                ? &frame.streams[decode_order[0]]
                : nullptr;
        SectionHistory stream_section;
        const SectionHistory* section_ptr = nullptr;
        if (section && section->declared) {
            stream_section = *section;
            stream_section.mode = frame.mode;
            stream_section.generalized_k = frame.generalized_k;
            stream_section.wasted = wasted;
            stream_section.stream_index = static_cast<int>(s);
            section_ptr = &stream_section;
        }
        EntropyMeta meta;
        meta.stream = static_cast<int>(s);
        meta.stream_bits = frame.stream_bits[s];
        meta.wasted = wasted;
        meta.decorr = frame.mode;
        if (dp_segmented) {
            const uint64_t interval_count = reader.read_ue() + 1;
            if (interval_count > len)
                throw std::runtime_error(
                    "flsound: DP interval count out of range");
            size_t pos = 0;
            for (uint64_t i = 0; i < interval_count; ++i) {
                const uint64_t interval_len = reader.read_ue() + 1;
                if (interval_len > len - pos)
                    throw std::runtime_error(
                        "flsound: DP intervals overrun frame");
                decode_segment(
                    reader, frame.streams[s], pos,
                    static_cast<size_t>(interval_len),
                    frame.stream_bits[s] - wasted, 0, reference,
                    di == 1 && stream_count == 2 ? &cross : nullptr,
                    di == 0 && stream_count == 2 ? &cross : nullptr,
                    section_ptr, meta, &prev_lpc);
                pos += static_cast<size_t>(interval_len);
            }
            if (pos != len)
                throw std::runtime_error(
                    "flsound: DP intervals do not tile frame");
        } else {
            decode_segment(reader, frame.streams[s], 0, len, frame.stream_bits[s] - wasted, 0,
                           reference,
                           di == 1 && stream_count == 2 ? &cross : nullptr,
                           di == 0 && stream_count == 2 ? &cross : nullptr,
                           section_ptr, meta, &prev_lpc);
        }
        if (di == 0 && stream_count == 2) {
            wasted_first = wasted;
            first_stream = s;
        } else if (wasted > 0) {
            for (int64_t& v : frame.streams[s]) v <<= wasted;
        }
    }
    if (wasted_first > 0)
        for (int64_t& v : frame.streams[first_stream]) v <<= wasted_first;
    recorrelate(frame, audio.planar, offset, len, audio.bits_per_sample);
}

// ---------------------------------------------------------------------------
// Sparse-PCM pre-transform lane (docs/FORMAT.md "Sparse-PCM
// pre-transform", docs/CODEC.md "Sparse-PCM lane"): a frame payload
// whose u3 decorrelation mode is 5 wraps a plain frame payload
// (modes 0-4) coding exactly-invertibly transformed PCM -- per-512-
// block power-of-two grid quotients (block-quantized / lossyWAV-style
// material), G.711 mu-law/A-law level indices (companded material),
// or exact decimation (repeat / zero-stuffed / linear-interpolation
// upsampling). Plain frames are byte-identical to the pre-lane
// format, and the encoder admits a lane only when the complete
// wrapped payload is strictly smaller than the plain payload, so
// clean material cannot regress. Measured slice wins (effort 5,
// exact bytes): grid512 -19% lossyWAV-like / -36% strong-quant,
// mu-law index -58%, decimation -10..-39% (2026-12-17 probe).
// ---------------------------------------------------------------------------

constexpr int kSparseGridBlock = 512;
constexpr int kSparseGridMaxW = 15; // u4 per block.

// Sorted unique G.711 decode levels (255 mu-law: zero has two codes;
// 256 A-law). Generated from the spec formulas in docs/FORMAT.md.
const std::vector<int32_t>& g711_levels(bool mulaw) {
    static const std::vector<int32_t> mu = [] {
        std::vector<int32_t> levels;
        for (int code = 0; code < 256; ++code) {
            const int u = ~code & 0xFF;
            const int sign = (u & 0x80) ? -1 : 1;
            const int exp = (u >> 4) & 7;
            const int mant = u & 0x0F;
            levels.push_back(sign * ((((mant << 3) + 0x84) << exp) - 0x84));
        }
        std::sort(levels.begin(), levels.end());
        levels.erase(std::unique(levels.begin(), levels.end()), levels.end());
        return levels;
    }();
    static const std::vector<int32_t> a = [] {
        std::vector<int32_t> levels;
        for (int code = 0; code < 256; ++code) {
            const int u = code ^ 0x55;
            const int sign = (u & 0x80) ? -1 : 1;
            const int exp = (u >> 4) & 7;
            const int mant = u & 0x0F;
            int v;
            if (exp == 0)
                v = (mant << 4) + 8;
            else if (exp == 1)
                v = (mant << 4) + 0x108;
            else
                v = ((mant << 4) + 0x108) << (exp - 1);
            levels.push_back(sign * v);
        }
        std::sort(levels.begin(), levels.end());
        levels.erase(std::unique(levels.begin(), levels.end()), levels.end());
        return levels;
    }();
    return mulaw ? mu : a;
}

struct SparseCandidate {
    // 0 grid512, 1 mu-law, 2 A-law, 3 decimation, 4 mu-law scaled
    // to >16-bit depth, 5 A-law scaled, 6 grid256.
    int lane = -1;
    int grid_block = kSparseGridBlock; // Lanes 0/6: block size.
    std::vector<int> grid_w; // Lanes 0/6: u4 per block.
    int decim_mode = 0;      // Lane 3: 0 repeat2, 1 repeat4, 2 zero2, 3 interp2.
    AudioBuffer transformed;
};

AudioBuffer sparse_shell(const AudioBuffer& audio, size_t tlen) {
    AudioBuffer out;
    out.sample_rate = audio.sample_rate;
    out.channels = audio.channels;
    out.bits_per_sample = audio.bits_per_sample;
    out.planar.assign(audio.channels, std::vector<int32_t>(tlen, 0));
    return out;
}

// Applicable lane candidates for one frame, in trial order. Every
// transform is exactly invertible by construction (asserted by the
// verify-by-readback encode path); applicability is structural, and
// admission is by exact wrapped size in encode_frame below.
std::vector<SparseCandidate> sparse_candidates(const AudioBuffer& audio,
                                               size_t offset, size_t len,
                                               int effort) {
    std::vector<SparseCandidate> out;
    const size_t channels = audio.channels;

    // Decimation: exact upsampling structure over the whole frame.
    // Repeat-by-4 is tried before repeat-by-2 (it also satisfies the
    // by-2 test, and one lane application cannot decimate twice).
    const struct {
        int mode;
        size_t factor;
    } decim_modes[] = {{1, 4}, {0, 2}, {2, 2}, {3, 2}};
    for (const auto& dm : decim_modes) {
        if (len < dm.factor || len % dm.factor != 0) continue;
        bool ok = true;
        for (size_t c = 0; c < channels && ok; ++c) {
            const int32_t* x = audio.planar[c].data() + offset;
            if (dm.mode == 0 || dm.mode == 1) {
                for (size_t i = 0; i < len; ++i)
                    if (x[i] != x[i - i % dm.factor]) { ok = false; break; }
            } else if (dm.mode == 2) {
                for (size_t i = 1; i < len; i += 2)
                    if (x[i] != 0) { ok = false; break; }
            } else {
                // Interp: odd samples are midpoints of neighbouring
                // evens, except the frame-final odd, which is stored
                // explicitly as an extra transformed sample (below)
                // because in globally interpolated material it is the
                // midpoint toward the next frame's first even.
                for (size_t j = 0; j + 1 < len / 2; ++j) {
                    const int64_t pred = floor_div_pow2(
                        static_cast<int64_t>(x[2 * j]) + x[2 * j + 2], 1);
                    if (x[2 * j + 1] != pred) { ok = false; break; }
                }
            }
        }
        if (!ok) continue;
        SparseCandidate cand;
        cand.lane = 3;
        cand.decim_mode = dm.mode;
        const size_t tlen =
            len / dm.factor + (dm.mode == 3 ? 1 : 0);
        cand.transformed = sparse_shell(audio, tlen);
        for (size_t c = 0; c < channels; ++c) {
            for (size_t j = 0; j < len / dm.factor; ++j)
                cand.transformed.planar[c][j] =
                    audio.planar[c][offset + j * dm.factor];
            if (dm.mode == 3)
                cand.transformed.planar[c][tlen - 1] =
                    audio.planar[c][offset + len - 1];
        }
        out.push_back(std::move(cand));
        break; // One decimation mode per frame is enough.
    }

    // Companding index: PCM whose every sample is a G.711 level
    // (16-bit, lanes 1/2) or a G.711 level scaled by
    // 2^(bits-16) (>16-bit, lanes 4/5 -- a companded source
    // stored in a 24/32-bit container, where the grid lane can
    // only recover the level, not the smooth index). Coded as
    // (level index - level_count/2), a smooth small-range signal,
    // instead of the nonuniform-step PCM.
    if (audio.bits_per_sample >= 16) {
        const int scale_shift = audio.bits_per_sample - 16;
        const int lane0 = scale_shift == 0 ? 1 : 4;
        for (int lane = lane0; lane <= lane0 + 1; ++lane) {
            const std::vector<int32_t>& levels =
                g711_levels(lane == 1 || lane == 4);
            const int center = static_cast<int>(levels.size()) / 2;
            SparseCandidate cand;
            cand.lane = lane;
            cand.transformed = sparse_shell(audio, len);
            bool ok = true;
            for (size_t c = 0; c < channels && ok; ++c) {
                for (size_t i = 0; i < len; ++i) {
                    const int32_t v = audio.planar[c][offset + i];
                    if (scale_shift > 0 &&
                        (v & ((1 << scale_shift) - 1)) != 0) {
                        ok = false;
                        break;
                    }
                    const int32_t level = v >> scale_shift;
                    const auto it = std::lower_bound(
                        levels.begin(), levels.end(), level);
                    if (it == levels.end() || *it != level) {
                        ok = false;
                        break;
                    }
                    cand.transformed.planar[c][i] =
                        static_cast<int32_t>(it - levels.begin()) - center;
                }
            }
            if (ok) {
                out.push_back(std::move(cand));
                break; // A frame cannot be both laws' level sets usefully.
            }
        }
    }

    // Block grid: per-block common trailing-zero count w (all
    // channels jointly, so decorrelation is undamaged), capped at
    // 15; code the quotients. A uniform w is already extracted by
    // frame wasted-bits, so the lane trials only when w varies
    // across blocks -- with mean at least 0.5 below effort 9 (the
    // block-quantized signature, rare on clean material, which
    // bounds the extra exact-trial encode to frames that can
    // plausibly win). At effort 9 the gate relaxes to any varying
    // w with a positive sum (sparse quantization: a few strongly
    // quantized blocks among clean ones, mean < 0.5), and a
    // 256-sample grid (lane 6) is trialled as well for material
    // quantized on a finer block period than 512; admission is
    // exact either way, so the cost is encode time only.
    const struct {
        int lane;
        int block;
    } grid_lanes[] = {{0, kSparseGridBlock}, {6, 256}};
    for (const auto& gl : grid_lanes) {
        if (gl.lane == 6 && effort < 9) continue;
        const size_t block = static_cast<size_t>(gl.block);
        const size_t blocks = (len + block - 1) / block;
        std::vector<int> w(blocks, 0);
        int w_min = kSparseGridMaxW, w_max = 0;
        int64_t w_sum = 0;
        for (size_t b = 0; b < blocks; ++b) {
            const size_t begin = b * block;
            const size_t end = std::min(len, begin + block);
            uint64_t or_all = 0;
            for (size_t c = 0; c < channels; ++c)
                for (size_t i = begin; i < end; ++i)
                    or_all |= static_cast<uint64_t>(
                        static_cast<int64_t>(audio.planar[c][offset + i]));
            int wb = or_all == 0 ? kSparseGridMaxW
                                 : std::countr_zero(or_all);
            wb = std::min(wb, kSparseGridMaxW);
            w[b] = wb;
            w_min = std::min(w_min, wb);
            w_max = std::max(w_max, wb);
            w_sum += wb;
        }
        const bool gate = blocks >= 2 && w_max > w_min &&
                          (effort >= 9
                               ? w_sum > 0
                               : 2 * w_sum >= static_cast<int64_t>(blocks));
        if (gate) {
            SparseCandidate cand;
            cand.lane = gl.lane;
            cand.grid_block = gl.block;
            cand.grid_w = w;
            cand.transformed = sparse_shell(audio, len);
            for (size_t c = 0; c < channels; ++c)
                for (size_t i = 0; i < len; ++i)
                    cand.transformed.planar[c][i] =
                        audio.planar[c][offset + i] >> w[i / block];
            out.push_back(std::move(cand));
        }
    }
    return out;
}

std::vector<uint8_t> encode_frame(const AudioBuffer& audio, size_t offset, size_t len,
                                  int effort,
                                  std::vector<ResidualDumpRecord>* dump_records = nullptr,
                                  uint64_t frame_index = 0,
                                  uint64_t dump_frame_offset = UINT64_MAX,
                                  const SearchAccelerator* accelerator = nullptr,
                                  size_t nominal_frame_samples = 0,
                                  const SectionGraph* section_graph = nullptr,
                                  bool* used_section_history = nullptr,
                                  SegmentMeasureCache* measure_cache = nullptr,
                                  TrialCheckpoint* trial_ckpt = nullptr) {
    std::vector<ResidualDumpRecord> best_records;
    bool best_used_section = false;
    std::vector<uint8_t> best = encode_frame_plain(
        audio, offset, len, effort, dump_records ? &best_records : nullptr,
        frame_index, dump_frame_offset, accelerator, nominal_frame_samples,
        section_graph, &best_used_section, measure_cache, true,
        trial_ckpt);
    // Exact admission: each applicable lane's transformed PCM is
    // encoded with the same plain frame codec at the same effort and
    // wrapped (mode 5 + lane + parameters, byte-aligned, then the
    // inner payload verbatim); it replaces the plain payload only
    // when the complete wrapped payload is strictly smaller. The
    // residual dump, when requested, describes the winning payload's
    // coded residuals (transformed domain for a lane win).
    std::vector<SparseCandidate> sparse = sparse_candidates(audio, offset, len, effort);
    for (size_t sparse_index = 0; sparse_index < sparse.size();
         ++sparse_index) {
        SparseCandidate& cand = sparse[sparse_index];
        const size_t tlen = cand.transformed.frames();
        const size_t nominal =
            nominal_frame_samples == 0
                ? tlen
                : std::max<size_t>(1, nominal_frame_samples * tlen /
                                          std::max<size_t>(len, 1));
        std::vector<ResidualDumpRecord> lane_records;
        // Sparse inner trials persist under a distinct prefix with the
        // lane identity bound into the descriptor, so ordinals cannot
        // collide with the plain trials or another lane.
        TrialCheckpoint sparse_ckpt;
        TrialCheckpoint* sparse_ckpt_ptr = nullptr;
        if (trial_ckpt != nullptr && effort <= 8) {
            sparse_ckpt = *trial_ckpt;
            sparse_ckpt.prefix = "sparse" + std::to_string(sparse_index) +
                                 "-lane" + std::to_string(cand.lane);
            std::vector<uint8_t> grid_bytes;
            for (int wb : cand.grid_w)
                grid_bytes.push_back(static_cast<uint8_t>(wb));
            sparse_ckpt.descriptor_prefix =
                "sparse lane=" + std::to_string(cand.lane) +
                " decim=" + std::to_string(cand.decim_mode) +
                " tlen=" + std::to_string(tlen) + " grid_sha256=" +
                checkpoint_hex(sha256(grid_bytes.data(),
                                      grid_bytes.size())) +
                " ";
            sparse_ckpt_ptr = &sparse_ckpt;
        }
        const std::vector<uint8_t> inner = encode_frame_plain(
            cand.transformed, 0, tlen, effort,
            dump_records ? &lane_records : nullptr, frame_index,
            dump_frame_offset, accelerator, nominal, nullptr, nullptr,
            nullptr, /*allow_wrapped_modes=*/false, sparse_ckpt_ptr);
        BitWriter w;
        w.write_bits(5, 3); // Sparse-PCM pre-transform wrapper.
        w.write_bits(static_cast<uint64_t>(cand.lane), 3);
        if (cand.lane == 0 || cand.lane == 6)
            for (int wb : cand.grid_w) w.write_bits(static_cast<uint64_t>(wb), 4);
        if (cand.lane == 3)
            w.write_bits(static_cast<uint64_t>(cand.decim_mode), 2);
        w.align_to_byte();
        w.write_bytes(inner);
        std::vector<uint8_t> wrapped = w.finish();
        if (wrapped.size() < best.size()) {
            best = std::move(wrapped);
            // Sparse-lane inner frames are frame-local by definition
            // (transformed-domain history is not defined across
            // frames), so a lane win never uses section history.
            best_used_section = false;
            best_records = std::move(lane_records);
        }
    }
    if (best.size() > max_frame_payload(audio.channels,
                                        audio.bits_per_sample,
                                        static_cast<uint32_t>(len)))
        throw std::runtime_error(
            "flsound: encoder produced oversize frame payload (internal bug)");
    if (used_section_history) *used_section_history = best_used_section;
    if (dump_records) *dump_records = std::move(best_records);
    return best;
}

void decode_frame(const uint8_t* payload, size_t payload_size, AudioBuffer& audio,
                  size_t offset, size_t len,
                  const SectionHistory* section = nullptr) {
    BitReader reader(payload, payload_size);
    const int mode = static_cast<int>(reader.read_bits(3));
    if (mode < 5 || mode == 6 || mode == 7) {
        decode_frame_plain(payload, payload_size, audio, offset, len, section);
        return;
    }
    if (mode > 5) throw std::runtime_error("flsound: invalid decorrelation mode");
    const int lane = static_cast<int>(reader.read_bits(3));
    if (lane > 6) throw std::runtime_error("flsound: invalid sparse-PCM lane");
    std::vector<int> grid_w;
    int grid_block = kSparseGridBlock;
    int decim_mode = 0;
    size_t tlen = len;
    if (lane == 0 || lane == 6) {
        grid_block = lane == 0 ? kSparseGridBlock : 256;
        const size_t block = static_cast<size_t>(grid_block);
        const size_t blocks = (len + block - 1) / block;
        grid_w.reserve(blocks);
        for (size_t b = 0; b < blocks; ++b)
            grid_w.push_back(static_cast<int>(reader.read_bits(4)));
    } else if (lane == 1 || lane == 2) {
        if (audio.bits_per_sample != 16)
            throw std::runtime_error(
                "flsound: companding lane in non-16-bit stream");
    } else if (lane == 4 || lane == 5) {
        if (audio.bits_per_sample <= 16)
            throw std::runtime_error(
                "flsound: scaled companding lane in <=16-bit stream");
    } else {
        decim_mode = static_cast<int>(reader.read_bits(2));
        const size_t factor = decim_mode == 1 ? 4 : 2;
        if (len % factor != 0)
            throw std::runtime_error(
                "flsound: decimation lane frame length not divisible");
        tlen = len / factor + (decim_mode == 3 ? 1 : 0);
    }
    reader.align_to_byte();
    const std::vector<uint8_t> inner =
        reader.read_bytes(reader.bits_remaining() / 8);
    if (inner.empty())
        throw std::runtime_error("flsound: empty sparse-PCM inner payload");
    AudioBuffer transformed = sparse_shell(audio, tlen);
    // The inner payload is a plain frame (modes 0-4); a nested mode
    // 5, 6 or 7 is refused by decode_frame_plain.
    decode_frame_plain(inner.data(), inner.size(), transformed, 0, tlen,
                       nullptr, false);

    const int64_t lo = -(1ll << (audio.bits_per_sample - 1));
    const int64_t hi = (1ll << (audio.bits_per_sample - 1)) - 1;
    auto checked = [&](int64_t v) {
        if (v < lo || v > hi)
            throw std::runtime_error("flsound: decoded sample out of range");
        return static_cast<int32_t>(v);
    };
    for (size_t c = 0; c < audio.channels; ++c) {
        const std::vector<int32_t>& q = transformed.planar[c];
        for (size_t i = 0; i < len; ++i) {
            int64_t v = 0;
            switch (lane) {
                case 0:
                case 6:
                    v = static_cast<int64_t>(q[i])
                        << grid_w[i / static_cast<size_t>(grid_block)];
                    break;
                case 1:
                case 2:
                case 4:
                case 5: {
                    const std::vector<int32_t>& levels =
                        g711_levels(lane == 1 || lane == 4);
                    const int64_t index =
                        static_cast<int64_t>(q[i]) +
                        static_cast<int64_t>(levels.size()) / 2;
                    if (index < 0 ||
                        index >= static_cast<int64_t>(levels.size()))
                        throw std::runtime_error(
                            "flsound: companding index out of range");
                    v = static_cast<int64_t>(
                            levels[static_cast<size_t>(index)])
                        << (audio.bits_per_sample - 16);
                    break;
                }
                default:
                    if (decim_mode == 0)
                        v = q[i / 2];
                    else if (decim_mode == 1)
                        v = q[i / 4];
                    else if (decim_mode == 2)
                        v = (i % 2 == 0) ? q[i / 2] : 0;
                    else if (i % 2 == 0)
                        v = q[i / 2];
                    else if (i + 1 == len)
                        v = q[tlen - 1]; // Stored frame-final odd.
                    else
                        v = floor_div_pow2(
                            static_cast<int64_t>(q[i / 2]) + q[i / 2 + 1], 1);
                    break;
            }
            audio.planar[c][offset + i] = checked(v);
        }
    }
}

// ---------------------------------------------------------------------------
// Container: header TLV blocks, frame records, seek table (docs/FORMAT.md).
// ---------------------------------------------------------------------------

struct ParsedHeader {
    StreamInfo info;
    bool section_history = false;
    bool has_table_version = false;
    uint32_t table_version = 0;
    std::array<uint8_t, 32> table_hash{};
    std::array<uint8_t, 32> pcm_sha256{};
    bool has_pcm_hash = false;
    size_t frames_offset = 0;
    struct SeekEntry {
        uint64_t sample_offset;
        uint64_t byte_offset; // Relative to frames_offset.
        uint32_t frame_len;
    };
    std::vector<SeekEntry> seek_table;
    std::optional<Picture> picture;
};

void validate_frame_record(uint32_t frame_len, uint32_t payload_len,
                           const StreamInfo& info) {
    if (frame_len == 0 || frame_len > kMaxFrameSamples)
        throw std::runtime_error("flsound: invalid frame length");
    if (payload_len == 0 ||
        payload_len > max_frame_payload(info.channels,
                                        info.bits_per_sample, frame_len))
        throw std::runtime_error("flsound: frame payload length out of bounds");
}

void append_block(std::vector<uint8_t>& out, uint32_t type, const std::vector<uint8_t>& payload) {
    put_u32(out, type);
    put_u32(out, static_cast<uint32_t>(payload.size()));
    out.insert(out.end(), payload.begin(), payload.end());
}

// Strict UTF-8 validation for tag names/values (docs/FORMAT.md
// leniency rules): rejects overlong forms, surrogates, code points
// above U+10FFFF and truncated sequences. Tag bytes are handed to
// player UIs and other metadata consumers, so invalid UTF-8 is
// refused at the header rather than propagated.
bool valid_utf8(const char* data, size_t size) {
    size_t i = 0;
    while (i < size) {
        const uint8_t c = static_cast<uint8_t>(data[i]);
        if (c < 0x80) { ++i; continue; }
        uint32_t cp = 0;
        size_t extra = 0;
        if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; extra = 3; }
        else return false;
        if (i + extra >= size) return false;
        for (size_t j = 1; j <= extra; ++j) {
            const uint8_t cc = static_cast<uint8_t>(data[i + j]);
            if ((cc & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (cc & 0x3F);
        }
        const uint32_t min_cp = extra == 1 ? 0x80 : extra == 2 ? 0x800 : 0x10000;
        if (cp < min_cp || cp > 0x10FFFF ||
            (cp >= 0xD800 && cp <= 0xDFFF))
            return false;
        i += extra + 1;
    }
    return true;
}

// Channel-mask validation (docs/FORMAT.md leniency rules): 0 means
// unset; a set mask may use only the 18 WAVEFORMATEXTENSIBLE speaker
// positions and must name exactly `channels` positions.
bool valid_channel_mask(uint32_t mask, uint32_t channels) {
    if (mask == 0) return true;
    if (mask & ~0x3FFFFu) return false;
    uint32_t bits = 0;
    for (uint32_t m = mask; m != 0; m &= m - 1) ++bits;
    return bits == channels;
}

ParsedHeader parse_header(const std::vector<uint8_t>& bytes) {
    if (bytes.size() < 8 + 2 + 2 + 4 + 4 + 4)
        throw std::runtime_error("flsound: file too small");
    if (std::memcmp(bytes.data(), kMagic, 8) != 0)
        throw std::runtime_error("flsound: bad magic, not a FlitzSound file");
    ParsedHeader parsed;
    parsed.info.format_major = get_u16(bytes.data() + 8);
    parsed.info.format_minor = get_u16(bytes.data() + 10);
    const uint32_t must_understand = get_u32(bytes.data() + 12);
    // May-ignore flags: unknown bits are ignored by definition
    // (docs/FORMAT.md). A may-ignore bit may only ever be allocated
    // to a feature whose absence still yields correct PCM; anything
    // decode-affecting must use must-understand, a critical block,
    // or a minor-version bump instead.
    const uint32_t may_ignore = get_u32(bytes.data() + 16);
    (void)may_ignore;
    const uint32_t header_len = get_u32(bytes.data() + 20);
    if (parsed.info.format_major != kFormatMajor)
        throw std::runtime_error("flsound: unsupported format major version");
    // Minor version: in the 0.x series a minor bump may change
    // decode semantics (including learned tables), so a decoder
    // refuses files from a newer minor rather than guessing. Older
    // minors parse (probe/info work), but decoding additionally
    // requires a matching TableVersion block (see
    // require_decodable_tables), which pre-preview files lack.
    if (parsed.info.format_minor > kFormatMinor)
        throw std::runtime_error(
            "flsound: unsupported format minor version (file is newer "
            "than this decoder)");
    if (must_understand & ~kMustUnderstandSectionHistory)
        throw std::runtime_error("flsound: unknown must-understand feature flags");
    parsed.section_history =
        (must_understand & kMustUnderstandSectionHistory) != 0;
    parsed.info.section_history = parsed.section_history;
    // 64 MiB header cap, matching StreamDecoder: metadata (tags,
    // picture <= 2 MiB, seek table) never legitimately approaches it,
    // and the cap bounds allocation before any length is trusted.
    if (header_len < 24 || header_len > (64u << 20) || header_len > bytes.size())
        throw std::runtime_error("flsound: invalid header length");

    bool have_stream_info = false;
    bool have_tags = false;
    bool have_seek_table = false;
    bool have_table_version = false;
    size_t pos = 24;
    while (pos < header_len) {
        if (pos + 8 > header_len) throw std::runtime_error("flsound: truncated metadata block");
        const uint32_t type = get_u32(bytes.data() + pos);
        const uint32_t length = get_u32(bytes.data() + pos + 4);
        pos += 8;
        if (pos + length > header_len) throw std::runtime_error("flsound: metadata block overruns header");
        const uint8_t* payload = bytes.data() + pos;
        // StreamInfo is required and first (docs/FORMAT.md); the
        // known singleton blocks must not repeat. Padding may repeat.
        if (!have_stream_info && type != kBlockStreamInfo)
            throw std::runtime_error("flsound: stream info block must be first");
        switch (type) {
            case kBlockStreamInfo: {
                if (have_stream_info)
                    throw std::runtime_error("flsound: duplicate stream info block");
                if (length != 4 + 1 + 1 + 4 + 8 + 4 + 32)
                    throw std::runtime_error("flsound: invalid stream info block");
                parsed.info.sample_rate = get_u32(payload);
                parsed.info.channels = payload[4];
                parsed.info.bits_per_sample = payload[5];
                parsed.info.channel_mask = get_u32(payload + 6);
                parsed.info.total_samples = get_u64(payload + 10);
                parsed.info.frame_samples = get_u32(payload + 18);
                std::memcpy(parsed.pcm_sha256.data(), payload + 22, 32);
                parsed.has_pcm_hash =
                    std::any_of(parsed.pcm_sha256.begin(), parsed.pcm_sha256.end(),
                                [](uint8_t b) { return b != 0; });
                have_stream_info = true;
                break;
            }
            case kBlockTableVersion: {
                if (have_table_version)
                    throw std::runtime_error(
                        "flsound: duplicate table version block");
                have_table_version = true;
                if (length != 4 + 32)
                    throw std::runtime_error(
                        "flsound: invalid table version block");
                parsed.has_table_version = true;
                parsed.table_version = get_u32(payload);
                std::memcpy(parsed.table_hash.data(), payload + 4, 32);
                parsed.info.table_version = parsed.table_version;
                break;
            }
            case kBlockTags: {
                if (have_tags) throw std::runtime_error("flsound: duplicate tags block");
                have_tags = true;
                if (length < 4) throw std::runtime_error("flsound: invalid tags block");
                const uint32_t count = get_u32(payload);
                size_t p = 4;
                for (uint32_t i = 0; i < count; ++i) {
                    if (p + 4 > length) throw std::runtime_error("flsound: truncated tag");
                    const uint32_t tag_len = get_u32(payload + p);
                    p += 4;
                    if (p + tag_len > length) throw std::runtime_error("flsound: truncated tag");
                    const std::string tag(reinterpret_cast<const char*>(payload + p), tag_len);
                    p += tag_len;
                    const size_t eq = tag.find('=');
                    if (eq == std::string::npos || eq == 0)
                        throw std::runtime_error("flsound: tag is not NAME=value");
                    if (!valid_utf8(tag.data(), tag.size()))
                        throw std::runtime_error(
                            "flsound: tag is not valid UTF-8");
                    parsed.info.tags.emplace_back(tag.substr(0, eq), tag.substr(eq + 1));
                }
                if (p != length) throw std::runtime_error("flsound: trailing bytes in tags block");
                break;
            }
            case kBlockSeekTable: {
                if (have_seek_table)
                    throw std::runtime_error("flsound: duplicate seek table block");
                have_seek_table = true;
                if (length < 4) throw std::runtime_error("flsound: invalid seek table");
                const uint32_t count = get_u32(payload);
                if (length != 4 + static_cast<uint64_t>(count) * (8 + 8 + 4))
                    throw std::runtime_error("flsound: invalid seek table length");
                size_t p = 4;
                for (uint32_t i = 0; i < count; ++i) {
                    ParsedHeader::SeekEntry entry;
                    entry.sample_offset = get_u64(payload + p);
                    entry.byte_offset = get_u64(payload + p + 8);
                    entry.frame_len = get_u32(payload + p + 16);
                    p += 20;
                    // A non-empty seek table describes every frame
                    // record, contiguously from sample/byte 0 (an
                    // empty or absent table means "scan instead").
                    // Contiguity is checked here; exact agreement
                    // with the record chain (byte offsets included)
                    // is checked by every decode surface, so a lying
                    // table can never steer a decoder to wrong audio.
                    if (entry.frame_len == 0 || entry.frame_len > kMaxFrameSamples)
                        throw std::runtime_error("flsound: invalid seek table frame length");
                    if (parsed.seek_table.empty()) {
                        if (entry.sample_offset != 0 || entry.byte_offset != 0)
                            throw std::runtime_error(
                                "flsound: seek table does not start at zero");
                    } else {
                        const auto& prev = parsed.seek_table.back();
                        if (entry.sample_offset !=
                            prev.sample_offset + prev.frame_len)
                            throw std::runtime_error(
                                "flsound: seek table sample offsets not contiguous");
                        // Each record is at least a 12-byte header
                        // plus a 1-byte payload.
                        if (entry.byte_offset < prev.byte_offset ||
                            entry.byte_offset - prev.byte_offset < 13)
                            throw std::runtime_error(
                                "flsound: seek table byte offsets not increasing");
                    }
                    if (parsed.info.total_samples > 0 &&
                        (entry.sample_offset > parsed.info.total_samples ||
                         entry.frame_len >
                             parsed.info.total_samples - entry.sample_offset))
                        throw std::runtime_error("flsound: seek table overruns total samples");
                    parsed.seek_table.push_back(entry);
                }
                break;
            }
            case kBlockPicture: {
                if (parsed.picture)
                    throw std::runtime_error("flsound: duplicate picture block");
                if (length < 4)
                    throw std::runtime_error("flsound: invalid picture block");
                const uint32_t mime_len = get_u32(payload);
                // Stored mime must be present and exactly match the
                // sniffed type (validate_picture allows empty only for
                // the encoder API, where empty means "derive").
                if (mime_len == 0 || mime_len > 64 || 4ull + mime_len > length)
                    throw std::runtime_error("flsound: invalid picture block");
                const std::string mime(
                    reinterpret_cast<const char*>(payload + 4), mime_len);
                const uint8_t* image = payload + 4 + mime_len;
                const size_t image_size = length - 4 - mime_len;
                std::string sniffed;
                if (const char* error =
                        validate_picture(image, image_size, mime, &sniffed))
                    throw std::runtime_error(std::string("flsound: ") + error);
                Picture picture;
                picture.mime = sniffed;
                picture.bytes.assign(image, image + image_size);
                parsed.info.has_picture = true;
                parsed.info.picture_mime = sniffed;
                parsed.info.picture_size = static_cast<uint32_t>(image_size);
                parsed.picture = std::move(picture);
                break;
            }
            case kBlockPadding:
                break;
            default:
                if (type & 0x80000000u)
                    throw std::runtime_error("flsound: unknown critical metadata block");
                break; // Unknown optional blocks are skipped.
        }
        pos += length;
    }
    if (!have_stream_info) throw std::runtime_error("flsound: missing stream info block");
    if (parsed.info.channels < 1 || parsed.info.channels > kMaxChannels)
        throw std::runtime_error("flsound: invalid channel count");
    if (parsed.info.bits_per_sample != 8 && parsed.info.bits_per_sample != 16 &&
        parsed.info.bits_per_sample != 24 && parsed.info.bits_per_sample != 32)
        throw std::runtime_error("flsound: invalid bit depth");
    if (parsed.info.sample_rate == 0 || parsed.info.sample_rate > 768000)
        throw std::runtime_error("flsound: invalid sample rate");
    if (parsed.info.frame_samples == 0 || parsed.info.frame_samples > kMaxFrameSamples)
        throw std::runtime_error("flsound: invalid frame size");
    if (!valid_channel_mask(parsed.info.channel_mask, parsed.info.channels))
        throw std::runtime_error("flsound: invalid channel mask");
    // Non-empty seek table + known total: entries must cover the
    // total exactly (contiguity above makes the last end decisive).
    // With total_samples == 0 (unknown length, or empty: the two are
    // indistinguishable by design, docs/FORMAT.md) a non-empty table
    // still must be contiguous from zero and is verified against the
    // records as they are decoded.
    if (!parsed.seek_table.empty() && parsed.info.total_samples > 0) {
        const auto& last = parsed.seek_table.back();
        if (last.sample_offset + last.frame_len != parsed.info.total_samples)
            throw std::runtime_error(
                "flsound: seek table does not cover total samples");
    }
    parsed.frames_offset = header_len;
    return parsed;
}

// Silent-breakage closure (docs/FORMAT.md "Table version"): every
// decode surface calls this after parse_header and before decoding
// any frame. A file without a TableVersion block predates the
// preview format binding and is refused for decoding (probe/info
// still work); a file whose table version/hash differs from this
// decoder's learned tables is refused with both versions named,
// instead of misdecoding or failing the PCM hash with no signal.
void require_decodable_tables(const ParsedHeader& parsed) {
    if (!parsed.has_table_version)
        throw std::runtime_error(
            "flsound: file has no learned-table version block "
            "(pre-preview format); refusing to decode with possibly "
            "different tables");
    if (parsed.table_version != detail::kLearnedTableVersion ||
        parsed.table_hash != detail::kLearnedTableHash)
        throw std::runtime_error(
            "flsound: file needs learned tables version " +
            std::to_string(parsed.table_version) +
            ", this decoder has version " +
            std::to_string(detail::kLearnedTableVersion) +
            "; refusing to decode with different tables");
}

std::vector<uint8_t> build_header(uint32_t sample_rate, uint8_t channels,
                                  uint8_t bits_per_sample, uint32_t channel_mask,
                                  uint64_t total, uint32_t frame_samples,
                                  const std::array<uint8_t, 32>& digest,
                                  const std::vector<std::pair<std::string, std::string>>& tags,
                                  const std::vector<ParsedHeader::SeekEntry>* seek_table,
                                  const std::optional<Picture>& picture = std::nullopt,
                                  uint32_t must_understand = 0) {
    std::vector<uint8_t> header;
    header.insert(header.end(), kMagic, kMagic + 8);
    put_u16(header, kFormatMajor);
    put_u16(header, kFormatMinor);
    put_u32(header, must_understand);
    put_u32(header, 0);
    put_u32(header, 0);
    std::vector<uint8_t> stream_info;
    put_u32(stream_info, sample_rate);
    stream_info.push_back(channels);
    stream_info.push_back(bits_per_sample);
    put_u32(stream_info, channel_mask);
    put_u64(stream_info, total);
    put_u32(stream_info, frame_samples);
    stream_info.insert(stream_info.end(), digest.begin(), digest.end());
    append_block(header, kBlockStreamInfo, stream_info);
    {
        std::vector<uint8_t> table_block;
        put_u32(table_block, detail::kLearnedTableVersion);
        table_block.insert(table_block.end(),
                           detail::kLearnedTableHash.begin(),
                           detail::kLearnedTableHash.end());
        append_block(header, kBlockTableVersion, table_block);
    }
    if (!tags.empty()) {
        std::vector<uint8_t> tag_block;
        put_u32(tag_block, static_cast<uint32_t>(tags.size()));
        for (const auto& [name, value] : tags) {
            if (name.empty() || name.find('=') != std::string::npos ||
                !valid_utf8(name.data(), name.size()) ||
                !valid_utf8(value.data(), value.size()))
                throw std::invalid_argument(
                    "tag names must be non-empty, contain no '=', and "
                    "name and value must be valid UTF-8");
            const std::string tag = name + "=" + value;
            put_u32(tag_block, static_cast<uint32_t>(tag.size()));
            tag_block.insert(tag_block.end(), tag.begin(), tag.end());
        }
        append_block(header, kBlockTags, tag_block);
    }
    if (picture) {
        std::string mime;
        if (const char* error = validate_picture(picture->bytes.data(),
                                                 picture->bytes.size(),
                                                 picture->mime, &mime))
            throw std::invalid_argument(error);
        std::vector<uint8_t> block;
        put_u32(block, static_cast<uint32_t>(mime.size()));
        block.insert(block.end(), mime.begin(), mime.end());
        block.insert(block.end(), picture->bytes.begin(), picture->bytes.end());
        append_block(header, kBlockPicture, block);
    }
    if (seek_table) {
        std::vector<uint8_t> seek;
        put_u32(seek, static_cast<uint32_t>(seek_table->size()));
        for (const auto& entry : *seek_table) {
            put_u64(seek, entry.sample_offset);
            put_u64(seek, entry.byte_offset);
            put_u32(seek, entry.frame_len);
        }
        append_block(header, kBlockSeekTable, seek);
    }
    const uint32_t header_len = static_cast<uint32_t>(header.size());
    for (int i = 0; i < 4; ++i) header[20 + i] = static_cast<uint8_t>(header_len >> (8 * i));
    return header;
}

void validate_audio(const AudioBuffer& audio) {
    if (audio.channels < 1 || audio.channels > kMaxChannels)
        throw std::invalid_argument("channels must be 1..8");
    if (audio.bits_per_sample != 8 && audio.bits_per_sample != 16 &&
        audio.bits_per_sample != 24 && audio.bits_per_sample != 32)
        throw std::invalid_argument("bits_per_sample must be 8, 16, 24 or 32");
    if (audio.sample_rate == 0 || audio.sample_rate > 768000)
        throw std::invalid_argument("sample_rate out of range");
    if (!valid_channel_mask(audio.channel_mask, audio.channels))
        throw std::invalid_argument(
            "channel_mask must be 0 or name exactly `channels` of the "
            "18 WAVEFORMATEXTENSIBLE positions");
    if (audio.planar.size() != audio.channels)
        throw std::invalid_argument("planar channel count mismatch");
    const uint64_t frames = audio.frames();
    const int64_t lo = -(1ll << (audio.bits_per_sample - 1));
    const int64_t hi = (1ll << (audio.bits_per_sample - 1)) - 1;
    for (const auto& channel : audio.planar) {
        if (channel.size() != frames) throw std::invalid_argument("channel lengths differ");
        for (int32_t sample : channel)
            if (sample < lo || sample > hi)
                throw std::invalid_argument("sample out of range for bit depth");
    }
}

} // namespace

std::vector<uint8_t> canonical_pcm_bytes(const AudioBuffer& audio) {
    validate_audio(audio);
    const size_t bytes_per_sample = audio.bits_per_sample / 8;
    std::vector<uint8_t> out;
    out.reserve(static_cast<size_t>(audio.frames()) * audio.channels * bytes_per_sample);
    for (uint64_t i = 0; i < audio.frames(); ++i) {
        for (size_t c = 0; c < audio.channels; ++c) {
            const uint32_t v = static_cast<uint32_t>(audio.planar[c][static_cast<size_t>(i)]);
            for (size_t b = 0; b < bytes_per_sample; ++b)
                out.push_back(static_cast<uint8_t>(v >> (8 * b)));
        }
    }
    return out;
}

std::vector<uint8_t> encode(const AudioBuffer& audio, const EncodeOptions& options) {
    validate_audio(audio);
    if (options.picture) {
        if (const char* error = validate_picture(options.picture->bytes.data(),
                                                 options.picture->bytes.size(),
                                                 options.picture->mime, nullptr))
            throw std::invalid_argument(error);
    }
    const int effort = std::max(0, std::min(10, options.effort));
    const uint64_t total = audio.frames();
    // Effort 10 archival epoch trial (auto frame size only; an explicit
    // frame_samples always overrides and disables the trial): the file
    // is split into epochs of the largest candidate frame size, and
    // each epoch is exact-encoded under every candidate frame
    // partition -- at 44.1/48 kHz {65536, 131072, 262144, 524288,
    // 1048576} samples, i.e. the e9 auto frame scaled by 1/4..4 -- and
    // keeps the partition with the smallest charged bytes (payload +
    // 12-byte record header + 20-byte seek-table entry per frame).
    // Longer frames persist decorrelation, wasted-bits and predictor
    // history across what would be frame resets (the adaptation-
    // persistence effect measured in docs/CODEC.md), while sparse /
    // ambient epochs can still pick short frames; because the e9
    // uniform partition is one of the candidates and the search inside
    // each frame is exactly the e9 search, an e10
    // file is never larger than the e9 auto file. The format already
    // allows any frame record size in 1..2^20 with an exact seek
    // table, so this is encoder-only; the header nominal frame size
    // declares the epoch size and individual records may be smaller.
    // Cost is roughly one encode per candidate partition, parallel
    // across trial frames. The streaming encoder cannot trial (it
    // must emit before seeing the epoch) and uses the e10 auto frame.
    const bool epoch_trial = effort >= 10 && options.frame_samples == 0;
    uint32_t frame_samples = options.frame_samples;
    std::vector<uint32_t> candidates;
    // The e9 auto frame and its index in candidates (trial only);
    // the never-larger bound is charged against that candidate.
    uint32_t epoch_base = 0;
    size_t epoch_base_candidate = 0;
    if (epoch_trial) {
        const uint32_t base = auto_frame_samples(9, audio.sample_rate);
        epoch_base = base;
        for (int shift = -2; shift <= 2; ++shift) {
            const uint64_t scaled =
                shift < 0 ? base >> (-shift)
                          : static_cast<uint64_t>(base) << shift;
            const uint32_t candidate = static_cast<uint32_t>(
                std::min<uint64_t>(scaled, kMaxFrameSamples));
            if (candidate >= 4096 &&
                (candidates.empty() || candidates.back() != candidate))
                candidates.push_back(candidate);
        }
        frame_samples = candidates.back(); // Epoch size / nominal.
        for (size_t c = 0; c < candidates.size(); ++c)
            if (candidates[c] == base) epoch_base_candidate = c;
    } else if (frame_samples == 0) {
        frame_samples = auto_frame_samples(effort, audio.sample_rate);
    }
    if (frame_samples > kMaxFrameSamples) throw std::invalid_argument("frame_samples too large");

    // Encode frames first so the header seek table can carry exact offsets.
    // Frames are independent, so they encode in parallel; assembly order is
    // fixed, making output deterministic regardless of thread scheduling.
    struct PlannedFrame {
        uint64_t offset;
        uint32_t len;
        uint32_t nominal;
        size_t epoch;
        size_t candidate;
    };
    std::vector<PlannedFrame> planned;
    // Planned-index range [begin, end) of each epoch (trial only).
    std::vector<size_t> epoch_begin;
    if (epoch_trial) {
        size_t epoch = 0;
        for (uint64_t epoch_offset = 0; epoch_offset < total;
             epoch_offset += frame_samples, ++epoch) {
            epoch_begin.push_back(planned.size());
            const uint64_t epoch_len =
                std::min<uint64_t>(frame_samples, total - epoch_offset);
            for (size_t c = 0; c < candidates.size(); ++c) {
                for (uint64_t offset = epoch_offset;
                     offset < epoch_offset + epoch_len;
                     offset += candidates[c]) {
                    const uint32_t len = static_cast<uint32_t>(std::min<uint64_t>(
                        candidates[c], epoch_offset + epoch_len - offset));
                    planned.push_back({offset, len, candidates[c], epoch, c});
                }
            }
        }
        epoch_begin.push_back(planned.size());
    } else {
        for (uint64_t offset = 0; offset < total; offset += frame_samples) {
            const uint32_t len = static_cast<uint32_t>(
                std::min<uint64_t>(frame_samples, total - offset));
            planned.push_back({offset, len, frame_samples, 0, 0});
        }
    }
    std::vector<char> frame_used_section(planned.size(), 0);
    // Section graph (B12): whole-file candidate search at archival
    // effort. Frames still encode in parallel -- candidates and
    // template materialization read the original PCM, not decoded
    // frames -- and the header flag is set only if a chosen frame's
    // winning leaf actually references history (epoch-trial losing
    // partitions do not count), so material without section repeats
    // keeps the independent-frame guarantee.
    //
    // Epoch-trial short-file corner: when total <= the e9 auto
    // frame, a standalone e9 encode plans one frame and builds no
    // graph (the planned.size() gate below), while the trial plans
    // several candidate partitions and does build one. Section
    // trials are exact-admission per leaf, but a winning section
    // leaf becomes the incumbent that later lanes (DDS, fine-mu,
    // coefficient descent, gain-trend, split warm-start) derive
    // from, so section presence is not a strict superset of the
    // no-graph search and could in principle enlarge that frame.
    // The e9 candidate therefore encodes without the graph in
    // exactly that case, keeping it byte-identical to standalone
    // e9; every other partition keeps the graph and can only win
    // on exact charged bytes against that candidate.
    SectionGraph section_graph;
    if (effort >= 8 && planned.size() > 1 && options.section_history)
        section_graph = build_section_graph(audio);
    const bool dump_residuals = !options.residual_dump_path.empty();
    std::vector<std::vector<uint8_t>> payloads(planned.size());
    // Checkpoint/resume: fingerprint everything that can change output
    // bytes, verify or create the manifest, preload verified frames.
    const bool checkpoint = !options.checkpoint_dir.empty();
    std::vector<char> frame_done(planned.size(), 0);
    std::atomic<uint32_t> checkpoint_budget{options.checkpoint_frame_limit};
    std::atomic<uint32_t> checkpoint_trial_budget{
        options.checkpoint_trial_limit};
    bool checkpoint_manifest_existed = false;
    std::string checkpoint_binding;
    if (checkpoint) {
        if (dump_residuals)
            throw std::invalid_argument(
                "checkpoint_dir is incompatible with residual_dump_path");
        if (options.accelerator)
            throw std::invalid_argument(
                "checkpoint_dir is incompatible with accelerator");
        std::error_code ec;
        std::filesystem::create_directories(options.checkpoint_dir, ec);
        if (ec)
            throw std::runtime_error("checkpoint: cannot create " +
                                     options.checkpoint_dir);
        const std::vector<uint8_t> pcm = canonical_pcm_bytes(audio);
        // Manifest v2 (wave 193): binds the format version, the
        // encoder-search version and the D7/D4 lane flags, closing
        // the v1 hole where a same-options checkpoint from another
        // encoder search (or, once S3/S5 land, another lane-flag
        // gate arm) resumed silently and mixed frame payloads.
        // Lane flags bind as requested, mirroring section_history
        // below: stricter than the effective (effort >= 6) value,
        // so toggling a flag at any effort fails closed rather
        // than depending on the effective-value rule staying put.
        // A v1 manifest never equals a v2 fingerprint, so old
        // checkpoints fail closed on resume (manifest mismatch)
        // instead of adopting frames under the weaker binding;
        // delete the checkpoint dir to restart such an encode.
        std::string fingerprint = "flitzsound-checkpoint-v2\n";
        fingerprint += "format_major=" + std::to_string(kFormatMajor) + "\n";
        fingerprint += "format_minor=" + std::to_string(kFormatMinor) + "\n";
        fingerprint += "learned_table_version=" +
                       std::to_string(detail::kLearnedTableVersion) + "\n";
        fingerprint += "learned_table_hash=" +
                       checkpoint_hex(detail::kLearnedTableHash) + "\n";
        fingerprint += "encoder_search_version=" +
                       std::to_string(kEncoderSearchVersion) + "\n";
        fingerprint +=
            "try_echo=" + std::to_string(options.try_echo ? 1 : 0) + "\n";
        fingerprint +=
            "try_phase4=" + std::to_string(options.try_phase4 ? 1 : 0) + "\n";
        fingerprint += "effort=" + std::to_string(effort) + "\n";
        fingerprint += "frame_samples=" + std::to_string(frame_samples) + "\n";
        fingerprint += "epoch_trial=" + std::to_string(epoch_trial ? 1 : 0) + "\n";
        fingerprint += "total=" + std::to_string(total) + "\n";
        fingerprint += "rate=" + std::to_string(audio.sample_rate) + "\n";
        fingerprint += "channels=" + std::to_string(audio.channels) + "\n";
        fingerprint += "bits=" + std::to_string(audio.bits_per_sample) + "\n";
        fingerprint += "mask=" + std::to_string(audio.channel_mask) + "\n";
        fingerprint +=
            "section_history=" + std::to_string(options.section_history ? 1 : 0) + "\n";
        fingerprint += "pcm_sha256=" +
                       checkpoint_hex(sha256(pcm.data(), pcm.size())) + "\n";
        std::string tags_blob;
        for (const auto& [name, value] : options.tags)
            tags_blob += name + "=" + value + "\n";
        fingerprint += "tags_sha256=" + checkpoint_hex(sha256(
            reinterpret_cast<const uint8_t*>(tags_blob.data()), tags_blob.size())) + "\n";
        fingerprint += "picture_sha256=";
        if (options.picture) {
            fingerprint += checkpoint_hex(sha256(options.picture->bytes.data(),
                                                 options.picture->bytes.size()));
            fingerprint += " " + options.picture->mime;
        } else {
            fingerprint += "none";
        }
        fingerprint += "\nplanned=" + std::to_string(planned.size()) + "\n";
        for (const PlannedFrame& frame : planned)
            fingerprint += std::to_string(frame.offset) + "," +
                           std::to_string(frame.len) + "," +
                           std::to_string(frame.nominal) + "," +
                           std::to_string(frame.candidate) + "\n";
        checkpoint_binding = checkpoint_hex(sha256(
            reinterpret_cast<const uint8_t*>(fingerprint.data()),
            fingerprint.size()));
        const std::filesystem::path manifest =
            std::filesystem::path(options.checkpoint_dir) / "manifest.txt";
        if (const auto existing = checkpoint_read_file(manifest)) {
            checkpoint_manifest_existed = true;
            if (std::string(existing->begin(), existing->end()) != fingerprint)
                throw std::invalid_argument(
                    "checkpoint manifest mismatch (different audio or options): " +
                    options.checkpoint_dir);
        } else {
            checkpoint_write_atomic(
                manifest,
                reinterpret_cast<const uint8_t*>(fingerprint.data()),
                fingerprint.size());
            // A newly created manifest must not retroactively bind
            // pre-existing frame/trial files: ignoring them only on
            // this call is not enough, because a bounded call (frame
            // or trial limit) overwrites some and the next call --
            // now under a pre-existing manifest -- would adopt the
            // stale remainder, possibly from different audio if the
            // dir was reused. Delete them so adoption can only ever
            // see files written under this manifest.
            std::error_code iter_ec;
            for (const auto& entry : std::filesystem::directory_iterator(
                     options.checkpoint_dir, iter_ec)) {
                const std::string name =
                    entry.path().filename().string();
                if (name.rfind("frame-", 0) == 0)
                    std::filesystem::remove(entry.path(), iter_ec);
            }
        }
        // Frames are adopted only under a pre-existing manifest that
        // matched the fingerprint. Wave-145 metas bind fingerprint +
        // frame index + used_section flag, but the wave-120 manifest
        // gate is retained as defence in depth (dir reuse; and the
        // v2 fingerprint's encoder-search version only distinguishes
        // searches whose authors bumped kEncoderSearchVersion):
        // frame files found without a manifest (crash lost the
        // manifest rename, or the dir was reused) must never be
        // adopted silently; they are
        // ignored and overwritten as their frames are re-encoded.
        for (size_t i = 0; checkpoint_manifest_existed && i < planned.size(); ++i) {
            if (auto loaded = checkpoint_load_frame(options.checkpoint_dir, i,
                                                    checkpoint_binding)) {
                payloads[i] = std::move(loaded->first);
                frame_used_section[i] = loaded->second ? 1 : 0;
                frame_done[i] = 1;
            }
        }
    }
    std::vector<std::vector<ResidualDumpRecord>> dump_by_planned(planned.size());
    const unsigned threads = std::max(1u, std::thread::hardware_concurrency());
    // Trial payloads are discarded per epoch after selection, so
    // encode in waves of epochs to bound memory on long files instead
    // of holding every candidate partition of the whole file.
    std::vector<std::pair<size_t, size_t>> waves;
    if (epoch_trial && epoch_begin.size() > 2) {
        const size_t epochs = epoch_begin.size() - 1;
        const size_t wave_epochs = std::max<size_t>(1, threads);
        for (size_t e = 0; e < epochs; e += wave_epochs)
            waves.push_back({epoch_begin[e],
                             epoch_begin[std::min(epochs, e + wave_epochs)]});
    } else {
        waves.push_back({0, planned.size()});
    }
    std::vector<size_t> chosen; // Planned indices, in file order.
    std::vector<ResidualDumpRecord> dump_records;
    std::vector<uint8_t> frames_blob;
    std::vector<ParsedHeader::SeekEntry> seek_table;
    for (const auto& [wave_begin, wave_end] : waves) {
        std::atomic<size_t> next_frame{wave_begin};
        std::atomic<bool> checkpoint_incomplete{false};
        auto worker = [&] {
            for (;;) {
                const size_t index = next_frame.fetch_add(1);
                if (index >= wave_end) break;
                if (frame_done[index]) continue;
                if (checkpoint && options.checkpoint_frame_limit != 0) {
                    // Claim one new-frame slot; none left = leave the
                    // frame for a later resume (checked after join).
                    uint32_t budget = checkpoint_budget.load();
                    for (;;) {
                        if (budget == 0) break;
                        if (checkpoint_budget.compare_exchange_weak(budget, budget - 1))
                            break;
                    }
                    if (budget == 0) continue;
                }
                const PlannedFrame& frame = planned[index];
                bool used_section = false;
                const bool e9_candidate_without_graph =
                    epoch_trial && total <= epoch_base &&
                    frame.candidate == epoch_base_candidate;
                TrialCheckpoint trial_ckpt;
                trial_ckpt.dir = options.checkpoint_dir;
                trial_ckpt.binding = checkpoint_binding;
                trial_ckpt.frame_index = index;
                trial_ckpt.prefix = "plain";
                trial_ckpt.adopt = checkpoint_manifest_existed;
                trial_ckpt.budget = options.checkpoint_trial_limit != 0
                                        ? &checkpoint_trial_budget
                                        : nullptr;
                try {
                    payloads[index] = encode_frame(
                        audio, static_cast<size_t>(frame.offset), frame.len,
                        effort,
                        dump_residuals ? &dump_by_planned[index] : nullptr,
                        index, frame.offset, options.accelerator.get(),
                        frame.nominal,
                        section_graph.empty() || e9_candidate_without_graph
                            ? nullptr
                            : &section_graph,
                        &used_section, nullptr,
                        checkpoint && effort <= 8 ? &trial_ckpt : nullptr);
                } catch (const CheckpointIncomplete&) {
                    // Trial budget spent mid-frame: finished trials are
                    // durable; the frame resumes on the next call. Never
                    // let this escape the worker thread.
                    checkpoint_incomplete = true;
                    continue;
                }
                frame_used_section[index] = used_section ? 1 : 0;
                frame_done[index] = 1;
                if (checkpoint)
                    checkpoint_store_frame(options.checkpoint_dir, index,
                                           payloads[index], used_section,
                                           checkpoint_binding);
            }
        };
        if (threads > 1 && wave_end - wave_begin > 1) {
            std::vector<std::thread> pool;
            for (unsigned t = 0;
                 t < std::min<unsigned>(threads,
                                        static_cast<unsigned>(wave_end - wave_begin));
                 ++t)
                pool.emplace_back(worker);
            for (auto& thread : pool) thread.join();
        } else {
            worker();
        }
        if (checkpoint) {
            size_t missing = 0;
            for (size_t i = wave_begin; i < wave_end; ++i)
                if (!frame_done[i]) ++missing;
            if (missing != 0 || checkpoint_incomplete)
                throw CheckpointIncomplete(
                    "checkpoint incomplete: " + std::to_string(missing) +
                    " planned frame(s) remain in " + options.checkpoint_dir +
                    "; resume with identical audio and options");
        }
        // Select this wave's frames: per epoch the smallest charged
        // partition (ties keep the smaller frame size, the finer seek
        // granularity at equal bytes); non-trial waves keep everything.
        std::vector<size_t> wave_chosen;
        if (epoch_trial) {
            for (size_t e = 0; e + 1 < epoch_begin.size(); ++e) {
                if (epoch_begin[e] < wave_begin ||
                    epoch_begin[e] >= wave_end)
                    continue;
                size_t best_candidate = 0;
                uint64_t best_bytes = UINT64_MAX;
                for (size_t c = 0; c < candidates.size(); ++c) {
                    uint64_t bytes = 0;
                    for (size_t i = epoch_begin[e]; i < epoch_begin[e + 1];
                         ++i)
                        if (planned[i].candidate == c)
                            bytes += 12 + payloads[i].size() + 20;
                    if (bytes < best_bytes) {
                        best_bytes = bytes;
                        best_candidate = c;
                    }
                }
                for (size_t i = epoch_begin[e]; i < epoch_begin[e + 1]; ++i)
                    if (planned[i].candidate == best_candidate)
                        wave_chosen.push_back(i);
            }
        } else {
            for (size_t i = wave_begin; i < wave_end; ++i)
                wave_chosen.push_back(i);
        }
        for (const size_t index : wave_chosen) {
            const PlannedFrame& frame = planned[index];
            const std::vector<uint8_t>& payload = payloads[index];
            seek_table.push_back({frame.offset, frames_blob.size(), frame.len});
            put_u32(frames_blob, frame.len);
            put_u32(frames_blob, static_cast<uint32_t>(payload.size()));
            put_u32(frames_blob, crc32c(payload.data(), payload.size()));
            frames_blob.insert(frames_blob.end(), payload.begin(), payload.end());
            if (dump_residuals) {
                for (auto& record : dump_by_planned[index]) {
                    record.context.frame_index = chosen.size();
                    dump_records.push_back(std::move(record));
                }
            }
            chosen.push_back(index);
        }
        // Release this wave's trial payloads/dumps before the next.
        for (size_t i = wave_begin; i < wave_end; ++i) {
            payloads[i].clear();
            payloads[i].shrink_to_fit();
            dump_by_planned[i].clear();
            dump_by_planned[i].shrink_to_fit();
        }
    }
    if (total == 0) {
        // Zero-length audio still gets a valid header and empty seek table.
    }

    const std::vector<uint8_t> pcm = canonical_pcm_bytes(audio);
    const std::array<uint8_t, 32> digest = sha256(pcm.data(), pcm.size());

    bool used_section = false;
    for (const size_t index : chosen)
        if (frame_used_section[index]) used_section = true;
    std::vector<uint8_t> header = build_header(
        audio.sample_rate, audio.channels, audio.bits_per_sample, audio.channel_mask,
        total, frame_samples, digest, options.tags, &seek_table, options.picture,
        used_section ? kMustUnderstandSectionHistory : 0);

    std::vector<uint8_t> file = header;
    file.insert(file.end(), frames_blob.begin(), frames_blob.end());

    if (options.verify_after_encode) {
        const AudioBuffer round_trip = decode(file);
        if (round_trip.planar != audio.planar || round_trip.sample_rate != audio.sample_rate ||
            round_trip.channels != audio.channels ||
            round_trip.bits_per_sample != audio.bits_per_sample)
            throw std::runtime_error("flsound: encoder verification failed (internal bug)");
    }
    if (dump_residuals) {
        // Written only after verification, in frame order, so the dump
        // always describes the exact bytes being returned (epoch-trial
        // losing partitions never reach the dump).
        write_residual_dump(
            options.residual_dump_path,
            residual_dump_header(audio.sample_rate, audio.channels,
                                 audio.bits_per_sample, effort, frame_samples,
                                 total, true),
            dump_records, false);
    }
    return file;
}

SectionHistoryMeasure measure_section_history(
    const AudioBuffer& audio, const SectionHistoryMeasureOptions& options) {
    validate_audio(audio);
    if (options.effort < 8 || options.effort > 9)
        throw std::invalid_argument(
            "measure_section_history: effort must be 8 or 9 (section "
            "search is archival; the effort-10 epoch trial is not "
            "measured)");
    const int effort = options.effort;
    const uint64_t total = audio.frames();
    uint32_t frame_samples = options.frame_samples;
    if (frame_samples == 0)
        frame_samples = auto_frame_samples(effort, audio.sample_rate);
    if (frame_samples > kMaxFrameSamples)
        throw std::invalid_argument("frame_samples too large");

    SectionHistoryMeasure result;
    result.frame_samples = frame_samples;
    for (uint64_t offset = 0; offset < total; offset += frame_samples) {
        SectionHistoryFrameMeasure frame;
        frame.offset = offset;
        frame.len = static_cast<uint32_t>(
            std::min<uint64_t>(frame_samples, total - offset));
        result.frames.push_back(frame);
    }
    // Header size is variant-independent (flag bit in a fixed field,
    // fixed-size seek entries, no tags/picture in this measurement);
    // build it once with a dummy seek table of the right count.
    {
        std::vector<ParsedHeader::SeekEntry> seek_table;
        for (const auto& frame : result.frames)
            seek_table.push_back({frame.offset, 0, frame.len});
        const std::array<uint8_t, 32> zero_digest{};
        result.header_bytes = build_header(
            audio.sample_rate, audio.channels, audio.bits_per_sample,
            audio.channel_mask, total, frame_samples, zero_digest, {},
            &seek_table, std::nullopt, 0).size();
    }

    SectionGraph section_graph;
    if (result.frames.size() > 1)
        section_graph = build_section_graph(audio);
    result.total_blocks =
        (total + SectionGraph::kBlock - 1) / SectionGraph::kBlock;
    for (const auto& block : section_graph.by_block)
        for (const SectionCandidate& cand : block)
            if (std::fabs(cand.corr) >= 0.6) {
                ++result.gated_blocks;
                break;
            }
    for (auto& frame : result.frames) {
        const size_t first_block =
            static_cast<size_t>(frame.offset / SectionGraph::kBlock);
        const size_t last_block = static_cast<size_t>(
            (frame.offset + frame.len - 1) / SectionGraph::kBlock);
        for (size_t b = first_block;
             b <= last_block && b < section_graph.by_block.size(); ++b)
            for (const SectionCandidate& cand : section_graph.by_block[b])
                if (std::fabs(cand.corr) >= 0.6)
                    frame.has_gated_candidate = true;
    }

    std::atomic<size_t> next_frame{0};
    std::exception_ptr first_error;
    std::atomic<bool> failed{false};
    auto worker = [&] {
        for (;;) {
            if (failed.load()) return;
            const size_t index = next_frame.fetch_add(1);
            if (index >= result.frames.size()) return;
            SectionHistoryFrameMeasure& frame = result.frames[index];
            if (options.candidate_frames_only &&
                !frame.has_gated_candidate)
                continue;
            if (!options.frame_indices.empty() &&
                std::find(options.frame_indices.begin(),
                          options.frame_indices.end(),
                          index) == options.frame_indices.end())
                continue;
            if (options.graph_only) continue;
            const auto frame_t0 = std::chrono::steady_clock::now();
            try {
                // Without-section first: at effort 8 its segment
                // results memoize exact subtrees for the with-section
                // encode (SegmentMeasureCache).
                SegmentMeasureCache cache;
                SegmentMeasureCache* cache_ptr = nullptr;
                if (effort == 8 && frame.has_gated_candidate) {
                    cache.frame_abs = frame.offset;
                    cache.gated_block.assign(
                        section_graph.by_block.size(), 0);
                    for (size_t b = 0; b < section_graph.by_block.size();
                         ++b)
                        for (const SectionCandidate& cand :
                             section_graph.by_block[b])
                            if (std::fabs(cand.corr) >= 0.6)
                                cache.gated_block[b] = 1;
                    cache_ptr = &cache;
                }
                const std::vector<uint8_t> without_section = encode_frame(
                    audio, static_cast<size_t>(frame.offset), frame.len,
                    effort, nullptr, index, frame.offset, nullptr,
                    frame_samples, nullptr, nullptr, cache_ptr);
                bool used_section = false;
                cache.reuse_phase = true;
                const std::vector<uint8_t> with_section =
                    options.trust_noncandidate_identity &&
                            !frame.has_gated_candidate
                        ? without_section
                        : encode_frame(
                              audio, static_cast<size_t>(frame.offset),
                              frame.len, effort, nullptr, index,
                              frame.offset, nullptr, frame_samples,
                              section_graph.empty() ? nullptr
                                                    : &section_graph,
                              &used_section, cache_ptr);
                frame.encode_seconds =
                    std::chrono::duration<double>(
                        std::chrono::steady_clock::now() - frame_t0)
                        .count();
                frame.encoded = true;
                frame.used_section_history = used_section;
                frame.payload_bytes_with_section = with_section.size();
                frame.payload_bytes_without_section =
                    without_section.size();
                if (options.on_frame) options.on_frame(index, frame);
            } catch (...) {
                if (!failed.exchange(true))
                    first_error = std::current_exception();
                return;
            }
        }
    };
    // Two workers: frame encodes are memory-heavy and measurement
    // runs share the machine; more threads buy contention, not time.
    const unsigned threads = std::max(
        1u, std::min<unsigned>({options.threads,
                                std::thread::hardware_concurrency(),
                                static_cast<unsigned>(
                                    result.frames.size())}));
    if (threads <= 1) {
        worker();
    } else {
        std::vector<std::thread> pool;
        for (unsigned t = 0; t < threads; ++t) pool.emplace_back(worker);
        for (auto& thread : pool) thread.join();
    }
    if (first_error) std::rethrow_exception(first_error);
    return result;
}

AudioBuffer decode(const std::vector<uint8_t>& file_bytes) {
    const ParsedHeader parsed = parse_header(file_bytes);
    require_decodable_tables(parsed);
    AudioBuffer audio;
    audio.sample_rate = parsed.info.sample_rate;
    audio.channels = parsed.info.channels;
    audio.bits_per_sample = parsed.info.bits_per_sample;
    audio.channel_mask = parsed.info.channel_mask;
    const bool unknown_total = parsed.info.total_samples == 0;

    // First pass: validate frame records without allocating from the
    // untrusted header total (fuzz smoke ASan failure 2026-12-14: a
    // mutated total requested a 4 TB allocation). Frames are
    // independently decodable, so they then decode in parallel into
    // per-frame buffers (each bounded by kMaxFrameSamples) and are
    // assembled in order; output is identical to sequential decode.
    struct FrameRecord {
        size_t payload_pos;
        uint32_t payload_len;
        uint32_t frame_len;
        uint32_t expected_crc;
        uint64_t sample_pos;
    };
    std::vector<FrameRecord> records;
    size_t pos = parsed.frames_offset;
    uint64_t sample_pos = 0;
    while (unknown_total ? pos < file_bytes.size()
                         : sample_pos < parsed.info.total_samples) {
        if (pos + 12 > file_bytes.size())
            throw std::runtime_error("flsound: truncated frame record");
        const uint32_t frame_len = get_u32(file_bytes.data() + pos);
        const uint32_t payload_len = get_u32(file_bytes.data() + pos + 4);
        const uint32_t expected_crc = get_u32(file_bytes.data() + pos + 8);
        pos += 12;
        validate_frame_record(frame_len, payload_len, parsed.info);
        if (!unknown_total && sample_pos + frame_len > parsed.info.total_samples)
            throw std::runtime_error("flsound: frame overruns total samples");
        if (pos + payload_len > file_bytes.size())
            throw std::runtime_error("flsound: truncated frame payload");
        records.push_back({pos, payload_len, frame_len, expected_crc, sample_pos});
        pos += payload_len;
        sample_pos += frame_len;
    }
    // No trailing bytes after the final frame record: the file layout
    // is header + frame records, nothing else (StreamDecoder already
    // rejects a partial trailing frame at finish()).
    if (pos != file_bytes.size())
        throw std::runtime_error("flsound: trailing bytes after final frame");
    // A non-empty seek table must describe this exact record chain;
    // full decode does not need it to locate audio, but a lying
    // table is a malformed file and must fail closed everywhere,
    // not only on the seek path.
    if (!parsed.seek_table.empty()) {
        if (parsed.seek_table.size() != records.size())
            throw std::runtime_error(
                "flsound: seek table does not match frame records");
        for (size_t i = 0; i < records.size(); ++i) {
            const auto& entry = parsed.seek_table[i];
            const FrameRecord& rec = records[i];
            if (entry.sample_offset != rec.sample_pos ||
                entry.frame_len != rec.frame_len ||
                entry.byte_offset !=
                    rec.payload_pos - 12 - parsed.frames_offset)
                throw std::runtime_error(
                    "flsound: seek table does not match frame records");
        }
    }

    std::vector<AudioBuffer> decoded(records.size());
    if (parsed.section_history) {
        // Section references make frames depend on decoded history:
        // decode sequentially, retaining the bounded PCM history.
        SectionHistoryStorage storage;
        for (size_t index = 0; index < records.size(); ++index) {
            const FrameRecord& rec = records[index];
            const uint8_t* payload = file_bytes.data() + rec.payload_pos;
            if (crc32c(payload, rec.payload_len) != rec.expected_crc)
                throw std::runtime_error(
                    "flsound: frame CRC mismatch (file is corrupted)");
            AudioBuffer& frame = decoded[index];
            frame.sample_rate = audio.sample_rate;
            frame.channels = audio.channels;
            frame.bits_per_sample = audio.bits_per_sample;
            frame.channel_mask = audio.channel_mask;
            frame.planar.assign(audio.channels,
                                std::vector<int32_t>(rec.frame_len, 0));
            SectionHistory section;
            section.declared = true;
            section.frame_abs = rec.sample_pos;
            section.storage = &storage;
            decode_frame(payload, rec.payload_len, frame, 0,
                         rec.frame_len, &section);
            storage.append_frame(frame, rec.sample_pos);
        }
    } else {
    std::atomic<size_t> next_frame{0};
    std::exception_ptr first_error;
    std::atomic<bool> failed{false};
    auto worker = [&] {
        for (;;) {
            if (failed.load()) return;
            const size_t index = next_frame.fetch_add(1);
            if (index >= records.size()) return;
            const FrameRecord& rec = records[index];
            try {
                const uint8_t* payload = file_bytes.data() + rec.payload_pos;
                if (crc32c(payload, rec.payload_len) != rec.expected_crc)
                    throw std::runtime_error(
                        "flsound: frame CRC mismatch (file is corrupted)");
                AudioBuffer& frame = decoded[index];
                frame.sample_rate = audio.sample_rate;
                frame.channels = audio.channels;
                frame.bits_per_sample = audio.bits_per_sample;
                frame.channel_mask = audio.channel_mask;
                frame.planar.assign(audio.channels,
                                    std::vector<int32_t>(rec.frame_len, 0));
                decode_frame(payload, rec.payload_len, frame, 0, rec.frame_len);
            } catch (...) {
                if (!failed.exchange(true)) first_error = std::current_exception();
                return;
            }
        }
    };
    const unsigned threads = std::max(
        1u, std::min<unsigned>(std::thread::hardware_concurrency(),
                               static_cast<unsigned>(records.size())));
    if (threads <= 1) {
        worker();
    } else {
        std::vector<std::thread> pool;
        for (unsigned t = 0; t < threads; ++t) pool.emplace_back(worker);
        for (auto& th : pool) th.join();
    }
    if (first_error) std::rethrow_exception(first_error);
    }

    audio.planar.assign(audio.channels, {});
    for (auto& channel : audio.planar)
        channel.reserve(static_cast<size_t>(sample_pos));
    for (auto& frame : decoded)
        for (size_t c = 0; c < audio.channels; ++c)
            audio.planar[c].insert(audio.planar[c].end(), frame.planar[c].begin(),
                                   frame.planar[c].end());

    if (parsed.has_pcm_hash) {
        const std::vector<uint8_t> pcm = canonical_pcm_bytes(audio);
        if (sha256(pcm.data(), pcm.size()) != parsed.pcm_sha256)
            throw std::runtime_error("flsound: PCM hash mismatch (file is corrupted)");
    }
    return audio;
}

AudioBuffer decode_range(const std::vector<uint8_t>& file_bytes, uint64_t start_sample,
                         uint64_t sample_count) {
    const ParsedHeader parsed = parse_header(file_bytes);
    require_decodable_tables(parsed);
    // total_samples == 0 means unknown length (streaming) or empty;
    // the two are indistinguishable by design (docs/FORMAT.md), so
    // range decoding -- which needs a known total to bound the
    // request -- accepts only the empty range at 0 for such files.
    // decode()/StreamDecoder read them to end of input instead.
    if (start_sample > parsed.info.total_samples ||
        sample_count > parsed.info.total_samples - start_sample)
        throw std::invalid_argument("flsound: decode range out of bounds");
    const uint64_t end_sample = start_sample + sample_count;

    // Scan the frame-record headers (never payloads of frames
    // outside the range) and validate the whole chain plus the seek
    // table against it before allocating anything sized by the
    // untrusted header total or the requested count: a crafted
    // total_samples must not steer a huge allocation, and a lying
    // seek table must not steer the range to wrong audio. The scan
    // is O(frame count) header arithmetic -- no payload reads -- so
    // it stays cheap next to decoding even one frame.
    struct RangeRecord {
        size_t payload_pos;
        uint32_t payload_len;
        uint32_t frame_len;
        uint32_t expected_crc;
        uint64_t sample_pos;
    };
    std::vector<RangeRecord> overlapping;
    size_t pos = parsed.frames_offset;
    uint64_t sample_pos = 0;
    size_t record_index = 0;
    const bool unknown_total = parsed.info.total_samples == 0;
    while (unknown_total ? pos < file_bytes.size()
                         : sample_pos < parsed.info.total_samples) {
        if (pos + 12 > file_bytes.size())
            throw std::runtime_error("flsound: truncated frame record");
        const uint32_t frame_len = get_u32(file_bytes.data() + pos);
        const uint32_t payload_len = get_u32(file_bytes.data() + pos + 4);
        const uint32_t expected_crc = get_u32(file_bytes.data() + pos + 8);
        validate_frame_record(frame_len, payload_len, parsed.info);
        if (!unknown_total &&
            sample_pos + frame_len > parsed.info.total_samples)
            throw std::runtime_error("flsound: frame overruns total samples");
        if (pos + 12 + payload_len > file_bytes.size())
            throw std::runtime_error("flsound: truncated frame payload");
        if (!parsed.seek_table.empty()) {
            if (record_index >= parsed.seek_table.size())
                throw std::runtime_error(
                    "flsound: seek table does not match frame records");
            const auto& entry = parsed.seek_table[record_index];
            if (entry.sample_offset != sample_pos ||
                entry.frame_len != frame_len ||
                entry.byte_offset != pos - parsed.frames_offset)
                throw std::runtime_error(
                    "flsound: seek table does not match frame records");
        }
        // Section-history files: frames in the range may reference
        // any earlier decoded PCM, so every frame from the start
        // through the range end is a dependency and must decode
        // (seeking is decode-forward; docs/FORMAT.md). Other files
        // decode only the overlapping frames, as before.
        if (sample_count > 0 && sample_pos < end_sample &&
            (sample_pos + frame_len > start_sample ||
             parsed.section_history))
            overlapping.push_back(
                {pos + 12, payload_len, frame_len, expected_crc, sample_pos});
        pos += 12 + payload_len;
        sample_pos += frame_len;
        ++record_index;
    }
    if (pos != file_bytes.size())
        throw std::runtime_error("flsound: trailing bytes after final frame");
    if (!parsed.seek_table.empty() &&
        record_index != parsed.seek_table.size())
        throw std::runtime_error(
            "flsound: seek table does not match frame records");

    // Decode the overlapping frames first (each allocation bounded
    // by kMaxFrameSamples); the output buffer, sized by the
    // requested count, is allocated only after every frame covering
    // the range has CRC-verified and decoded, so its size is backed
    // by real decoded samples, never by header claims alone.
    std::vector<AudioBuffer> decoded;
    std::vector<RangeRecord> decoded_records;
    decoded.reserve(overlapping.size());
    SectionHistoryStorage storage;
    for (const RangeRecord& rec : overlapping) {
        const uint8_t* payload = file_bytes.data() + rec.payload_pos;
        if (crc32c(payload, rec.payload_len) != rec.expected_crc)
            throw std::runtime_error("flsound: frame CRC mismatch (file is corrupted)");
        AudioBuffer frame;
        frame.sample_rate = parsed.info.sample_rate;
        frame.channels = parsed.info.channels;
        frame.bits_per_sample = parsed.info.bits_per_sample;
        frame.channel_mask = parsed.info.channel_mask;
        frame.planar.assign(frame.channels, std::vector<int32_t>(rec.frame_len, 0));
        if (parsed.section_history) {
            SectionHistory section;
            section.declared = true;
            section.frame_abs = rec.sample_pos;
            section.storage = &storage;
            decode_frame(payload, rec.payload_len, frame, 0,
                         rec.frame_len, &section);
            storage.append_frame(frame, rec.sample_pos);
        } else {
            decode_frame(payload, rec.payload_len, frame, 0, rec.frame_len);
        }
        if (rec.sample_pos + rec.frame_len > start_sample) {
            decoded.push_back(std::move(frame));
            decoded_records.push_back(rec);
        }
    }

    AudioBuffer out;
    out.sample_rate = parsed.info.sample_rate;
    out.channels = parsed.info.channels;
    out.bits_per_sample = parsed.info.bits_per_sample;
    out.channel_mask = parsed.info.channel_mask;
    out.planar.assign(out.channels,
                      std::vector<int32_t>(static_cast<size_t>(sample_count), 0));
    for (size_t i = 0; i < decoded_records.size(); ++i) {
        const RangeRecord& rec = decoded_records[i];
        const uint64_t copy_begin = std::max(start_sample, rec.sample_pos);
        const uint64_t copy_end =
            std::min(end_sample, rec.sample_pos + rec.frame_len);
        for (size_t ch = 0; ch < out.planar.size(); ++ch)
            for (uint64_t n = copy_begin; n < copy_end; ++n)
                out.planar[ch][static_cast<size_t>(n - start_sample)] =
                    decoded[i].planar[ch][static_cast<size_t>(n - rec.sample_pos)];
    }
    return out;
}

struct StreamEncoder::Impl {
    AudioBuffer format;
    EncodeOptions options;
    int effort = 5;
    uint32_t frame_samples = 16384;
    std::vector<std::vector<int32_t>> pending;
    bool header_sent = false;
    bool finished = false;
    uint64_t fed = 0;
    uint64_t emitted_frames = 0;
    uint64_t emitted_samples = 0;

    std::vector<uint8_t> header_bytes() {
        const std::array<uint8_t, 32> zero_digest{};
        return build_header(format.sample_rate, format.channels, format.bits_per_sample,
                            format.channel_mask, 0, frame_samples, zero_digest,
                            options.tags, nullptr, options.picture);
    }
    std::vector<uint8_t> emit_frame(size_t len) {
        AudioBuffer frame = format;
        frame.planar.assign(format.channels, {});
        for (size_t ch = 0; ch < format.channels; ++ch)
            frame.planar[ch].assign(pending[ch].begin(),
                                    pending[ch].begin() + static_cast<std::ptrdiff_t>(len));
        std::vector<ResidualDumpRecord> dump_records;
        const bool dump_residuals = !options.residual_dump_path.empty();
        const std::vector<uint8_t> payload =
            encode_frame(frame, 0, len, effort,
                         dump_residuals ? &dump_records : nullptr, emitted_frames,
                         emitted_samples, options.accelerator.get(), frame_samples);
        AudioBuffer check = format;
        check.planar.assign(format.channels, std::vector<int32_t>(len, 0));
        decode_frame(payload.data(), payload.size(), check, 0, len);
        if (check.planar != frame.planar)
            throw std::runtime_error("flsound: stream encoder verification failed");
        if (dump_residuals)
            write_residual_dump(options.residual_dump_path, "", dump_records, true);
        ++emitted_frames;
        emitted_samples += len;
        std::vector<uint8_t> record;
        put_u32(record, static_cast<uint32_t>(len));
        put_u32(record, static_cast<uint32_t>(payload.size()));
        put_u32(record, crc32c(payload.data(), payload.size()));
        record.insert(record.end(), payload.begin(), payload.end());
        for (auto& channel : pending)
            channel.erase(channel.begin(),
                          channel.begin() + static_cast<std::ptrdiff_t>(len));
        return record;
    }
};

StreamEncoder::StreamEncoder(uint32_t sample_rate, uint8_t channels,
                             uint8_t bits_per_sample, uint32_t channel_mask,
                             const EncodeOptions& options)
    : impl_(std::make_unique<Impl>()) {
    impl_->format.sample_rate = sample_rate;
    impl_->format.channels = channels;
    impl_->format.bits_per_sample = bits_per_sample;
    impl_->format.channel_mask = channel_mask;
    impl_->format.planar.assign(channels, {});
    validate_audio(impl_->format);
    if (options.picture) {
        if (const char* error = validate_picture(options.picture->bytes.data(),
                                                 options.picture->bytes.size(),
                                                 options.picture->mime, nullptr))
            throw std::invalid_argument(error);
    }
    impl_->options = options;
    // Effort 10 streaming uses the e10 auto frame (524288 at
    // 44.1/48 kHz): the epoch trial needs whole-file lookahead.
    impl_->effort = std::max(0, std::min(10, options.effort));
    impl_->frame_samples = options.frame_samples;
    if (impl_->frame_samples == 0)
        impl_->frame_samples = auto_frame_samples(impl_->effort, sample_rate);
    if (impl_->frame_samples > kMaxFrameSamples)
        throw std::invalid_argument("frame_samples too large");
    impl_->pending.assign(channels, {});
    if (!options.residual_dump_path.empty()) {
        // Truncate + header now; leaf records append as frames emit.
        write_residual_dump(
            options.residual_dump_path,
            residual_dump_header(sample_rate, channels, bits_per_sample,
                                 impl_->effort, impl_->frame_samples, 0, false),
            {}, false);
    }
}

StreamEncoder::~StreamEncoder() = default;
uint64_t StreamEncoder::samples_fed() const { return impl_->fed; }

std::vector<uint8_t> StreamEncoder::feed(
    const std::vector<std::vector<int32_t>>& planar, size_t sample_count) {
    if (impl_->finished) throw std::runtime_error("flsound: feed after finish");
    if (planar.size() != impl_->format.channels)
        throw std::invalid_argument("planar channel count mismatch");
    for (const auto& channel : planar)
        if (channel.size() < sample_count)
            throw std::invalid_argument("channel shorter than sample_count");
    const int64_t lo = -(1ll << (impl_->format.bits_per_sample - 1));
    const int64_t hi = (1ll << (impl_->format.bits_per_sample - 1)) - 1;
    for (size_t ch = 0; ch < planar.size(); ++ch)
        for (size_t n = 0; n < sample_count; ++n)
            if (planar[ch][n] < lo || planar[ch][n] > hi)
                throw std::invalid_argument("sample out of range for bit depth");
    std::vector<uint8_t> out;
    if (!impl_->header_sent) {
        out = impl_->header_bytes();
        impl_->header_sent = true;
    }
    for (size_t ch = 0; ch < planar.size(); ++ch)
        impl_->pending[ch].insert(impl_->pending[ch].end(), planar[ch].begin(),
                                  planar[ch].begin() +
                                      static_cast<std::ptrdiff_t>(sample_count));
    impl_->fed += sample_count;
    while (impl_->pending[0].size() >= impl_->frame_samples) {
        const std::vector<uint8_t> record = impl_->emit_frame(impl_->frame_samples);
        out.insert(out.end(), record.begin(), record.end());
    }
    return out;
}

std::vector<uint8_t> StreamEncoder::finish() {
    if (impl_->finished) throw std::runtime_error("flsound: finish called twice");
    impl_->finished = true;
    std::vector<uint8_t> out;
    if (!impl_->header_sent) {
        out = impl_->header_bytes();
        impl_->header_sent = true;
    }
    if (!impl_->pending[0].empty()) {
        const std::vector<uint8_t> record = impl_->emit_frame(impl_->pending[0].size());
        out.insert(out.end(), record.begin(), record.end());
    }
    return out;
}

struct StreamDecoder::Impl {
    std::vector<uint8_t> buffer;
    bool header_done = false;
    ParsedHeader parsed;
    // Retained only for section-history files (bounded by the lag
    // cap); ordinary streams retain nothing.
    SectionHistoryStorage section_storage;
    uint64_t sample_pos = 0;
    uint64_t byte_pos = 0; // Frame-record offset from frames_offset.
    size_t frame_index = 0;
    Sha256 pcm_hash;
    bool finished = false;
};

StreamDecoder::StreamDecoder() : impl_(std::make_unique<Impl>()) {}
StreamDecoder::~StreamDecoder() = default;

bool StreamDecoder::header_ready() const { return impl_->header_done; }
StreamInfo StreamDecoder::info() const { return impl_->parsed.info; }
uint64_t StreamDecoder::samples_decoded() const { return impl_->sample_pos; }

std::vector<AudioBuffer> StreamDecoder::feed(const uint8_t* data, size_t size) {
    if (impl_->finished) throw std::runtime_error("flsound: feed after finish");
    impl_->buffer.insert(impl_->buffer.end(), data, data + size);
    std::vector<AudioBuffer> frames;
    if (!impl_->header_done) {
        if (impl_->buffer.size() < 24) return frames;
        const uint32_t header_len = get_u32(impl_->buffer.data() + 20);
        if (header_len < 24 || header_len > (64u << 20))
            throw std::runtime_error("flsound: invalid header length");
        if (impl_->buffer.size() < header_len) return frames;
        impl_->parsed = parse_header(impl_->buffer);
        require_decodable_tables(impl_->parsed);
        impl_->buffer.erase(impl_->buffer.begin(),
                            impl_->buffer.begin() +
                                static_cast<std::ptrdiff_t>(impl_->parsed.frames_offset));
        impl_->header_done = true;
    }
    while (impl_->buffer.size() >= 12) {
        const uint32_t frame_len = get_u32(impl_->buffer.data());
        const uint32_t payload_len = get_u32(impl_->buffer.data() + 4);
        const uint32_t expected_crc = get_u32(impl_->buffer.data() + 8);
        // Refuse an out-of-bounds payload claim as soon as the
        // 12-byte record header is complete, before buffering any
        // of the claimed payload: buffer growth is bounded by
        // max_frame_payload (plus the caller's current chunk), never
        // by an untrusted length field.
        validate_frame_record(frame_len, payload_len, impl_->parsed.info);
        if (impl_->parsed.info.total_samples > 0 &&
            impl_->sample_pos + frame_len > impl_->parsed.info.total_samples)
            throw std::runtime_error("flsound: frame overruns total samples");
        if (!impl_->parsed.seek_table.empty()) {
            if (impl_->frame_index >= impl_->parsed.seek_table.size())
                throw std::runtime_error(
                    "flsound: seek table does not match frame records");
            const auto& entry =
                impl_->parsed.seek_table[impl_->frame_index];
            if (entry.sample_offset != impl_->sample_pos ||
                entry.frame_len != frame_len ||
                entry.byte_offset != impl_->byte_pos)
                throw std::runtime_error(
                    "flsound: seek table does not match frame records");
        }
        if (impl_->buffer.size() < 12ull + payload_len) break;
        const uint8_t* payload = impl_->buffer.data() + 12;
        if (crc32c(payload, payload_len) != expected_crc)
            throw std::runtime_error("flsound: frame CRC mismatch (file is corrupted)");
        AudioBuffer frame;
        frame.sample_rate = impl_->parsed.info.sample_rate;
        frame.channels = impl_->parsed.info.channels;
        frame.bits_per_sample = impl_->parsed.info.bits_per_sample;
        frame.channel_mask = impl_->parsed.info.channel_mask;
        frame.planar.assign(frame.channels, std::vector<int32_t>(frame_len, 0));
        if (impl_->parsed.section_history) {
            SectionHistory section;
            section.declared = true;
            section.frame_abs = impl_->sample_pos;
            section.storage = &impl_->section_storage;
            decode_frame(payload, payload_len, frame, 0, frame_len,
                         &section);
            impl_->section_storage.append_frame(frame,
                                                impl_->sample_pos);
        } else {
            decode_frame(payload, payload_len, frame, 0, frame_len);
        }
        const std::vector<uint8_t> pcm = canonical_pcm_bytes(frame);
        impl_->pcm_hash.update(pcm.data(), pcm.size());
        impl_->sample_pos += frame_len;
        impl_->byte_pos += 12ull + payload_len;
        ++impl_->frame_index;
        impl_->buffer.erase(impl_->buffer.begin(),
                            impl_->buffer.begin() + 12 + payload_len);
        frames.push_back(std::move(frame));
    }
    return frames;
}

void StreamDecoder::finish() {
    if (!impl_->header_done)
        throw std::runtime_error("flsound: truncated stream (no header)");
    if (!impl_->buffer.empty())
        throw std::runtime_error("flsound: truncated stream (partial frame)");
    if (impl_->parsed.info.total_samples > 0 &&
        impl_->sample_pos != impl_->parsed.info.total_samples)
        throw std::runtime_error("flsound: truncated stream (missing frames)");
    if (!impl_->parsed.seek_table.empty() &&
        impl_->frame_index != impl_->parsed.seek_table.size())
        throw std::runtime_error(
            "flsound: seek table does not match frame records");
    if (impl_->parsed.has_pcm_hash &&
        impl_->pcm_hash.finish() != impl_->parsed.pcm_sha256)
        throw std::runtime_error("flsound: PCM hash mismatch (file is corrupted)");
    impl_->finished = true;
}

StreamInfo probe(const std::vector<uint8_t>& file_bytes) {
    return parse_header(file_bytes).info;
}

std::optional<Picture> read_picture(const std::vector<uint8_t>& file_bytes) {
    return parse_header(file_bytes).picture;
}

} // namespace flitzsound
