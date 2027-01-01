// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Dependency-free test harness. Every test asserts exact behavior; the
// process exits non-zero on the first failure with file/line context.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <random>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "flitzsound/bit_io.hpp"
#include "flitzsound/codec.hpp"
#include "flitzsound/hash.hpp"
#include "flitzsound/range_coder.hpp"
#include "flitzsound/wav.hpp"

namespace {

int g_checks = 0;

// FLITZSOUND_TEST_QUICK=1 (sanitizers CI only): archival effort-8/9/10
// searches over 64k-262k frames are minutes each under ASan/UBSan;
// quick mode shrinks those fixtures (same code paths, same kind
// admission assertions) so sanitizer shards finish in minutes.
// The Release core-linux job always runs the full-size suite.
bool quick() {
    static const bool q = [] {
        const char* e = std::getenv("FLITZSOUND_TEST_QUICK");
        return e != nullptr && std::strcmp(e, "1") == 0;
    }();
    return q;
}

[[noreturn]] void fail(const char* file, int line, const std::string& message) {
    std::fprintf(stderr, "FAIL %s:%d: %s\n", file, line, message.c_str());
    std::exit(1);
}

#define CHECK(cond)                                                                            \
    do {                                                                                       \
        ++g_checks;                                                                            \
        if (!(cond)) fail(__FILE__, __LINE__, #cond);                                          \
    } while (0)

#define CHECK_THROWS(expr)                                                                     \
    do {                                                                                       \
        ++g_checks;                                                                            \
        bool threw = false;                                                                    \
        try {                                                                                  \
            expr;                                                                              \
        } catch (const std::exception&) {                                                      \
            threw = true;                                                                      \
        }                                                                                      \
        if (!threw) fail(__FILE__, __LINE__, "expected throw: " #expr);                        \
    } while (0)

using flitzsound::AudioBuffer;
constexpr double kPi = 3.14159265358979323846;

AudioBuffer make_audio(uint32_t rate, uint8_t channels, uint8_t bits, size_t frames) {
    AudioBuffer audio;
    audio.sample_rate = rate;
    audio.channels = channels;
    audio.bits_per_sample = bits;
    audio.planar.assign(channels, std::vector<int32_t>(frames, 0));
    return audio;
}

int32_t clamp_sample(double v, int bits) {
    const double hi = static_cast<double>((1ll << (bits - 1)) - 1);
    const double lo = -static_cast<double>(1ll << (bits - 1));
    return static_cast<int32_t>(std::llround(std::max(lo, std::min(hi, v))));
}

void round_trip(const AudioBuffer& audio, int effort) {
    flitzsound::EncodeOptions options;
    options.effort = effort;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    const AudioBuffer decoded = flitzsound::decode(encoded);
    CHECK(decoded.planar == audio.planar);
    CHECK(decoded.sample_rate == audio.sample_rate);
    CHECK(decoded.channels == audio.channels);
    CHECK(decoded.bits_per_sample == audio.bits_per_sample);
    const flitzsound::StreamInfo info = flitzsound::probe(encoded);
    CHECK(info.total_samples == audio.frames());
}

void test_hashes() {
    // SHA-256("abc") FIPS 180-4 example.
    const auto digest = flitzsound::sha256(reinterpret_cast<const uint8_t*>("abc"), 3);
    const uint8_t expected[32] = {0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea,
                                  0x41, 0x41, 0x40, 0xde, 0x5d, 0xae, 0x22, 0x23,
                                  0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17, 0x7a, 0x9c,
                                  0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad};
    CHECK(std::equal(digest.begin(), digest.end(), expected));
    // CRC-32C("123456789") check value.
    CHECK(flitzsound::crc32c(reinterpret_cast<const uint8_t*>("123456789"), 9) == 0xE3069283u);
}

void test_bit_io() {
    flitzsound::BitWriter w;
    w.write_bits(0b101, 3);
    w.write_signed(-12345, 16);
    w.write_ue(0);
    w.write_ue(1);
    w.write_ue(1000000);
    w.write_se(0);
    w.write_se(-999);
    w.write_se(999);
    const size_t bits = w.bit_count();
    const std::vector<uint8_t> bytes = w.finish();
    flitzsound::BitReader r(bytes.data(), bytes.size());
    CHECK(r.read_bits(3) == 0b101);
    CHECK(r.read_signed(16) == -12345);
    CHECK(r.read_ue() == 0);
    CHECK(r.read_ue() == 1);
    CHECK(r.read_ue() == 1000000);
    CHECK(r.read_se() == 0);
    CHECK(r.read_se() == -999);
    CHECK(r.read_se() == 999);
    CHECK(r.bit_position() == bits);

    // Regression: 64-bit writes and chunk appends at arbitrary offsets
    // (a 1ull << 64 shift here once corrupted long files).
    flitzsound::BitWriter w2;
    w2.write_bits(0b101, 3);
    w2.write_bits(0xDEADBEEFCAFEBABEull, 64);
    w2.write_bits(0x123456789ABCDEF0ull, 64);
    w2.write_bit(1);
    const std::vector<uint8_t> bytes2 = w2.finish();
    flitzsound::BitReader r2(bytes2.data(), bytes2.size());
    CHECK(r2.read_bits(3) == 0b101);
    CHECK(r2.read_bits(64) == 0xDEADBEEFCAFEBABEull);
    CHECK(r2.read_bits(64) == 0x123456789ABCDEF0ull);
    CHECK(r2.read_bit() == 1);
}

void test_range_coder() {
    std::mt19937 rng(12345);
    for (double p_one : {0.5, 0.9, 0.1, 0.99, 0.01}) {
        std::vector<int> bits;
        std::bernoulli_distribution dist(p_one);
        for (int i = 0; i < 20000; ++i) bits.push_back(dist(rng) ? 1 : 0);
        flitzsound::BinaryRangeEncoder enc;
        flitzsound::AdaptiveProb model;
        for (int bit : bits) {
            enc.encode_bit(bit, model.p1);
            model.update(bit);
        }
        const std::vector<uint8_t> bytes = enc.finish();
        flitzsound::BinaryRangeDecoder dec(bytes.data(), bytes.size());
        flitzsound::AdaptiveProb dec_model;
        for (int bit : bits) {
            const int decoded = dec.decode_bit(dec_model.p1);
            CHECK(decoded == bit);
            dec_model.update(decoded);
        }
        if (p_one == 0.99) CHECK(bytes.size() < bits.size() / 8 / 4); // Actually compresses.
    }
}

AudioBuffer sine_stereo(size_t frames, int bits = 16) {
    AudioBuffer audio = make_audio(44100, 2, static_cast<uint8_t>(bits), frames);
    const double amp = static_cast<double>((1ll << (bits - 1)) - 1) * 0.8;
    for (size_t i = 0; i < frames; ++i) {
        const double t = static_cast<double>(i) / 44100.0;
        audio.planar[0][i] = clamp_sample(amp * std::sin(2 * kPi * 440 * t) +
                                              0.3 * amp * std::sin(2 * kPi * 1320 * t),
                                          bits);
        audio.planar[1][i] = clamp_sample(amp * std::sin(2 * kPi * 440 * t + 0.4) +
                                              0.3 * amp * std::sin(2 * kPi * 1320 * t + 0.4),
                                          bits);
    }
    return audio;
}

// part 0 = whole group (ctest, sanitizers, Windows). Parts 1-6
// partition the group for the full-size core-linux CI matrix:
// measured on run 50507742831, round_trips + epoch alone were
// ~85m of the ~90m serial suite while every other group shard
// finished in <=4.3m, so group-level sharding left them as the
// wall. Union of parts 1-6 is exactly part 0.
void test_round_trips(int part = 0) {
    static const int kQuickEfforts[] = {0, 3};
    static const int kFullEfforts[] = {0, 3, 6};
    for (int effort : std::span<const int>(quick() ? kQuickEfforts : kFullEfforts,
                                           quick() ? 2u : 3u)) {
        // Part 1: lower loop efforts; part 2: highest loop effort.
        const bool highest = effort == (quick() ? 3 : 6);
        if (part == 1 && highest) continue;
        if (part == 2 && !highest) continue;
        if (part > 2) break;
        round_trip(sine_stereo(quick() ? 16384 : 44100), effort);
        round_trip(make_audio(44100, 2, 16, quick() ? 16384 : 100000), effort); // Silence.
        round_trip(make_audio(48000, 1, 16, 1), effort);      // One sample.
        round_trip(make_audio(48000, 1, 16, 0), effort);      // Empty.
        round_trip(sine_stereo(quick() ? 16383 : 99991, 24), effort);           // 24-bit, odd length.
        round_trip(sine_stereo(quick() ? 16384 : 50000, 32), effort);           // 32-bit.
        round_trip(sine_stereo(quick() ? 16384 : 50000, 8), effort);            // 8-bit.
    }
    // Part 3: effort-9 shapes.
    if (part == 0 || part == 3) {
    // Effort 9 is the archival search tier (joint/wave-3 DDS,
    // decorrelation coordinate trials): the same shapes at sizes
    // that still exercise every search layer (all >= 8192 samples
    // where the layers engage) without making the suite an
    // encode benchmark. Full-size e9 behaviour is covered by the
    // crop measurements in docs/CODEC.md.
    round_trip(sine_stereo(quick() ? 8192 : 16384), 9);
    if (!quick()) round_trip(make_audio(44100, 2, 16, quick() ? 8192 : 16384), 9); // Silence.
    round_trip(make_audio(48000, 1, 16, 1), 9);     // One sample.
    round_trip(make_audio(48000, 1, 16, 0), 9);     // Empty.
    if (!quick()) round_trip(sine_stereo(quick() ? 8191 : 16383, 24), 9);          // 24-bit, odd length.
    if (!quick()) round_trip(sine_stereo(quick() ? 8192 : 16384, 32), 9);          // 32-bit.
    if (!quick()) round_trip(sine_stereo(quick() ? 8192 : 16384, 8), 9);           // 8-bit.
    }
    // Part 4: noise / decorrelation / wasted-bits / multichannel.
    if (part == 0 || part == 4) {
    // White noise must round-trip and must not expand catastrophically.
    {
        AudioBuffer audio = make_audio(44100, 2, 16, 44100);
        std::mt19937 rng(777);
        std::uniform_int_distribution<int> dist(-32768, 32767);
        for (auto& channel : audio.planar)
            for (auto& sample : channel) sample = dist(rng);
        flitzsound::EncodeOptions options;
        options.effort = quick() ? 3 : 6;
        const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
        CHECK(flitzsound::decode(encoded).planar == audio.planar);
        CHECK(encoded.size() < audio.frames() * 4 * 1.05);
    }
    // Anti-phase and identical channels (decorrelation edge cases).
    {
        AudioBuffer audio = sine_stereo(44100);
        for (size_t i = 0; i < audio.frames(); ++i) audio.planar[1][i] = -audio.planar[0][i];
        round_trip(audio, quick() ? 3 : 6);
        for (size_t i = 0; i < audio.frames(); ++i) audio.planar[1][i] = audio.planar[0][i];
        round_trip(audio, quick() ? 3 : 6);
    }
    // Wasted bits: 16-bit content padded to 24-bit must round-trip and
    // compress like 16-bit, not like full 24-bit noise.
    {
        AudioBuffer audio = sine_stereo(44100, 24);
        for (auto& channel : audio.planar)
            for (auto& sample : channel) sample = (sample >> 8) << 8;
        flitzsound::EncodeOptions options;
        options.effort = quick() ? 3 : 6;
        const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
        CHECK(flitzsound::decode(encoded).planar == audio.planar);
        CHECK(encoded.size() < audio.frames() * 2); // < 8 bits/sample/channel.
    }
    // Multichannel.
    {
        AudioBuffer audio = make_audio(48000, 6, 24, 48000);
        for (size_t c = 0; c < 6; ++c)
            for (size_t i = 0; i < audio.frames(); ++i)
                audio.planar[c][i] = clamp_sample(
                    1000000.0 * std::sin(2 * kPi * (100 + 50 * c) * static_cast<double>(i) / 48000.0),
                    24);
        round_trip(audio, quick() ? 3 : 6);
    }
    }
    // Parts 5/6: the two music-like effort-9 encodes, one each.
    // Music-like: chord arpeggio + noise bursts + silence gaps.
    {
        AudioBuffer audio = make_audio(44100, 2, 16, quick() ? 8192 : 44100);
        std::mt19937 rng(42);
        std::uniform_int_distribution<int> noise(-2000, 2000);
        const double notes[] = {261.63, 329.63, 392.0, 523.25, 392.0, 329.63};
        for (size_t i = 0; i < audio.frames(); ++i) {
            const size_t note = (i / 11025) % 6;
            const double t = static_cast<double>(i) / 44100.0;
            const double env = std::exp(-3.0 * std::fmod(t, 0.25));
            const double v = 12000 * env * std::sin(2 * kPi * notes[note] * t) +
                             4000 * env * std::sin(2 * kPi * notes[note] * 2 * t) + noise(rng);
            audio.planar[0][i] = clamp_sample(v, 16);
            audio.planar[1][i] = clamp_sample(v * 0.9, 16);
        }
        if ((part == 0 || part == 5) && !quick()) round_trip(audio, 9);
        if (part == 0 || part == 6) {
            flitzsound::EncodeOptions options;
            options.effort = 9;
            const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
            // Tonal material must compress well below PCM size.
            if (!quick()) CHECK(encoded.size() < audio.frames() * 4 * 0.6);
        }
    }
}

void test_tags_and_corruption() {
    AudioBuffer audio = sine_stereo(22050);
    flitzsound::EncodeOptions options;
    options.tags = {{"TITLE", "Test Tone"}, {"ARTIST", "FlitzSound Tests"}};
    std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    const flitzsound::StreamInfo info = flitzsound::probe(encoded);
    CHECK(info.tags.size() == 2);
    CHECK(info.tags[0].first == "TITLE" && info.tags[0].second == "Test Tone");

    // Any single-byte corruption in the frame area must be detected.
    for (size_t pos = encoded.size() - 1; pos > encoded.size() - 200; pos -= 37) {
        std::vector<uint8_t> corrupted = encoded;
        corrupted[pos] ^= 0xFF;
        CHECK_THROWS(flitzsound::decode(corrupted));
    }
    // Truncation and garbage must fail closed.
    CHECK_THROWS(flitzsound::decode(std::vector<uint8_t>(encoded.begin(), encoded.begin() + 30)));
    CHECK_THROWS(flitzsound::decode(std::vector<uint8_t>(100, 0xAB)));
    CHECK_THROWS(flitzsound::probe(std::vector<uint8_t>{1, 2, 3}));
}

void test_decode_range() {
    AudioBuffer audio = sine_stereo(100000, 16);
    flitzsound::EncodeOptions options;
    options.effort = 3;
    options.frame_samples = 16384;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    const AudioBuffer full = flitzsound::decode(encoded);
    for (auto [start, count] : {std::pair<uint64_t, uint64_t>{0, 100000},
                                {0, 1}, {16383, 3}, {50000, 12345},
                                {99999, 1}, {100000, 0}, {0, 0}}) {
        const AudioBuffer range = flitzsound::decode_range(encoded, start, count);
        CHECK(range.frames() == count);
        for (size_t ch = 0; ch < 2; ++ch)
            for (uint64_t n = 0; n < count; ++n)
                CHECK(range.planar[ch][static_cast<size_t>(n)] ==
                      full.planar[ch][static_cast<size_t>(start + n)]);
    }
    CHECK_THROWS(flitzsound::decode_range(encoded, 100000, 1));
    CHECK_THROWS(flitzsound::decode_range(encoded, 99999, 2));
    CHECK_THROWS(flitzsound::decode_range(encoded, UINT64_MAX, 1));
}

void test_stream_decoder() {
    AudioBuffer audio = sine_stereo(100000, 16);
    flitzsound::EncodeOptions options;
    options.effort = 3;
    options.frame_samples = 16384;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    for (size_t chunk : {size_t{1}, size_t{7}, size_t{4096}, encoded.size()}) {
        flitzsound::StreamDecoder decoder;
        std::vector<std::vector<int32_t>> planar(2);
        for (size_t pos = 0; pos < encoded.size(); pos += chunk) {
            const size_t take = std::min(chunk, encoded.size() - pos);
            for (const auto& frame : decoder.feed(encoded.data() + pos, take))
                for (size_t ch = 0; ch < 2; ++ch)
                    planar[ch].insert(planar[ch].end(), frame.planar[ch].begin(),
                                      frame.planar[ch].end());
        }
        decoder.finish();
        CHECK(decoder.header_ready());
        CHECK(decoder.samples_decoded() == 100000);
        CHECK(planar == audio.planar);
    }
    {
        flitzsound::StreamDecoder decoder;
        (void)decoder.feed(encoded.data(), encoded.size() - 10);
        CHECK_THROWS(decoder.finish());
    }
    {
        std::vector<uint8_t> corrupt = encoded;
        corrupt[corrupt.size() - 5] ^= 0xFF;
        flitzsound::StreamDecoder decoder;
        CHECK_THROWS(decoder.feed(corrupt.data(), corrupt.size()));
    }
}

void test_stream_encoder() {
    AudioBuffer audio = sine_stereo(100000, 16);
    flitzsound::EncodeOptions options;
    options.effort = 3;
    options.frame_samples = 16384;
    options.tags = {{"TITLE", "streamed"}};
    flitzsound::StreamEncoder encoder(44100, 2, 16, 0, options);
    std::vector<uint8_t> bytes;
    for (size_t pos = 0; pos < 100000; pos += 7000) {
        const size_t take = std::min<size_t>(7000, 100000 - pos);
        std::vector<std::vector<int32_t>> chunk(2);
        for (size_t ch = 0; ch < 2; ++ch)
            chunk[ch].assign(audio.planar[ch].begin() + static_cast<std::ptrdiff_t>(pos),
                             audio.planar[ch].begin() +
                                 static_cast<std::ptrdiff_t>(pos + take));
        const std::vector<uint8_t> out = encoder.feed(chunk, take);
        bytes.insert(bytes.end(), out.begin(), out.end());
    }
    const std::vector<uint8_t> tail = encoder.finish();
    bytes.insert(bytes.end(), tail.begin(), tail.end());
    CHECK(encoder.samples_fed() == 100000);
    const flitzsound::StreamInfo info = flitzsound::probe(bytes);
    CHECK(info.total_samples == 0); // Unknown length streaming header.
    CHECK(flitzsound::decode(bytes).planar == audio.planar);
    flitzsound::StreamDecoder decoder;
    size_t decoded = 0;
    for (const auto& frame : decoder.feed(bytes.data(), bytes.size()))
        decoded += static_cast<size_t>(frame.frames());
    decoder.finish();
    CHECK(decoded == 100000);
    // Empty stream: header only, decodes to zero samples.
    flitzsound::StreamEncoder empty(44100, 2, 16, 0, options);
    const std::vector<uint8_t> empty_bytes = empty.finish();
    CHECK(flitzsound::decode(empty_bytes).frames() == 0);
}

void test_picture() {
    AudioBuffer audio = sine_stereo(22050);
    const std::vector<uint8_t> png = {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A,
                                      0x0A, 0x00, 0x01, 0x02, 0x03};
    const std::vector<uint8_t> jpeg = {0xFF, 0xD8, 0xFF, 0xE0, 0x00, 0x10};
    const std::vector<uint8_t> webp = {'R', 'I', 'F', 'F', 0x10, 0x00, 0x00, 0x00,
                                       'W', 'E', 'B', 'P', 0x01, 0x02};
    for (const auto& [bytes, mime] :
         {std::pair{png, "image/png"}, std::pair{jpeg, "image/jpeg"},
          std::pair{webp, "image/webp"}}) {
        flitzsound::EncodeOptions options;
        options.effort = 3;
        options.picture = flitzsound::Picture{"", bytes}; // Mime sniffed.
        const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
        const flitzsound::StreamInfo info = flitzsound::probe(encoded);
        CHECK(info.has_picture);
        CHECK(info.picture_mime == mime);
        CHECK(info.picture_size == bytes.size());
        const auto picture = flitzsound::read_picture(encoded);
        CHECK(picture.has_value());
        CHECK(picture->mime == mime);
        CHECK(picture->bytes == bytes);
        CHECK(flitzsound::decode(encoded).planar == audio.planar);
    }
    // No picture: probe says so, read_picture is empty.
    {
        const std::vector<uint8_t> encoded = flitzsound::encode(audio, {});
        CHECK(!flitzsound::probe(encoded).has_picture);
        CHECK(!flitzsound::read_picture(encoded).has_value());
    }
    // Rejected on encode: bad magic, mime/magic mismatch, empty, oversize.
    for (const flitzsound::Picture& bad :
         {flitzsound::Picture{"", {0x47, 0x49, 0x46, 0x38}}, // GIF magic.
          flitzsound::Picture{"image/jpeg", png},
          flitzsound::Picture{"https://example.invalid/cover.png", png},
          flitzsound::Picture{"", {}}}) {
        flitzsound::EncodeOptions options;
        options.picture = bad;
        CHECK_THROWS(flitzsound::encode(audio, options));
    }
    {
        std::vector<uint8_t> oversize = png;
        oversize.resize((2u << 20) + 1, 0);
        flitzsound::EncodeOptions options;
        options.picture = flitzsound::Picture{"image/png", oversize};
        CHECK_THROWS(flitzsound::encode(audio, options));
        // Exactly at the limit is accepted.
        oversize.resize(2u << 20);
        options.picture = flitzsound::Picture{"image/png", oversize};
        const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
        CHECK(flitzsound::probe(encoded).picture_size == (2u << 20));
    }
    // Corrupted picture magic in the header: fail closed everywhere.
    {
        flitzsound::EncodeOptions options;
        options.picture = flitzsound::Picture{"image/png", png};
        std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
        const auto at = std::search(encoded.begin(), encoded.end(), png.begin(),
                                    png.end());
        CHECK(at != encoded.end());
        *at ^= 0xFF;
        CHECK_THROWS(flitzsound::probe(encoded));
        CHECK_THROWS(flitzsound::read_picture(encoded));
        CHECK_THROWS(flitzsound::decode(encoded));
    }
    // Streaming encoder carries the picture in its header too.
    {
        flitzsound::EncodeOptions options;
        options.effort = 3;
        options.picture = flitzsound::Picture{"image/webp", webp};
        flitzsound::StreamEncoder encoder(44100, 2, 16, 0, options);
        std::vector<uint8_t> bytes = encoder.finish();
        CHECK(flitzsound::probe(bytes).has_picture);
        CHECK(flitzsound::read_picture(bytes)->bytes == webp);
        flitzsound::EncodeOptions bad;
        bad.picture = flitzsound::Picture{"", {1, 2, 3}};
        CHECK_THROWS(flitzsound::StreamEncoder(44100, 2, 16, 0, bad));
    }
}

void test_residual_dump() {
    // AI round 0: dump describes chosen leaves, counts cover every
    // sample exactly once per stream, and enabling it must not
    // change the encoded bytes.
    const AudioBuffer audio = sine_stereo(44100);
    flitzsound::EncodeOptions plain;
    plain.effort = 5;
    const std::vector<uint8_t> expected = flitzsound::encode(audio, plain);

    const std::string path = "residual_dump_test.jsonl";
    flitzsound::EncodeOptions options = plain;
    options.residual_dump_path = path;
    CHECK(flitzsound::encode(audio, options) == expected);

    std::ifstream in(path);
    CHECK(in.good());
    std::stringstream buffer;
    buffer << in.rdbuf();
    const std::string dump = buffer.str();
    std::remove(path.c_str());
    CHECK(dump.find("\"type\":\"header\"") != std::string::npos);
    CHECK(dump.find("\"format\":\"flitzsound-residual-dump\"") !=
          std::string::npos);
    CHECK(dump.find("\"total_samples\":44100") != std::string::npos);
    CHECK(dump.find("\"predictor_kind\":") != std::string::npos);
    CHECK(dump.find("\"decorrelation_mode\":") != std::string::npos);
    CHECK(dump.find("\"nlms\":{") != std::string::npos);
    CHECK(dump.find("\"coded_residuals\":[") != std::string::npos);
    long long segment_total = 0;
    const std::string key = "\"segment_len\":";
    for (size_t pos = dump.find(key); pos != std::string::npos;
         pos = dump.find(key, pos + key.size()))
        segment_total += std::stoll(dump.substr(pos + key.size()));
    CHECK(segment_total == 44100LL * 2);
    // Unwritable dump path fails closed instead of silently skipping.
    options.residual_dump_path = "/nonexistent-dir-xyz/dump.jsonl";
    CHECK_THROWS(flitzsound::encode(audio, options));
}

void test_checkpoint() {
    // Frame-boundary checkpoint/resume: interrupted + resumed encode
    // must be byte-identical to uninterrupted, at archival effort
    // (section history reads earlier PCM) with several frames.
    const AudioBuffer audio = sine_stereo(quick() ? 16384 : 44100);
    flitzsound::EncodeOptions plain;
    plain.effort = 8;
    plain.frame_samples = 4096; // Several planned frames.
    const std::vector<uint8_t> expected = flitzsound::encode(audio, plain);
    auto read_text = [](const std::string& path) {
        std::ifstream in(path, std::ios::binary);
        std::stringstream buffer;
        buffer << in.rdbuf();
        return buffer.str();
    };
    auto write_text = [](const std::string& path, const std::string& text) {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out << text;
    };
    // Remove a whole checkpoint test dir, whatever trial prefixes
    // the encode actually produced (enumerating expected prefixes
    // leaks files whenever a new lane/candidate appears).
    auto remove_dir = [](const std::string& path) {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    };
    // Corrupt the first payload byte by XOR, which always changes
    // it; writing a fixed byte is a no-op when the payload already
    // starts with that byte and would make the check vacuous.
    auto corrupt_first_byte = [](const std::string& path) {
        std::fstream file(path, std::ios::binary | std::ios::in |
                                    std::ios::out);
        CHECK(file.good());
        char original = 0;
        file.get(original);
        CHECK(file.good());
        file.clear();
        file.seekp(0);
        file.put(static_cast<char>(
            static_cast<uint8_t>(original) ^ 0x5au));
        CHECK(file.good());
    };
    auto hex_digest = [](const std::array<uint8_t, 32>& digest) {
        static constexpr char kHex[] = "0123456789abcdef";
        std::string out;
        for (uint8_t b : digest) {
            out.push_back(kHex[b >> 4]);
            out.push_back(kHex[b & 15]);
        }
        return out;
    };

    const std::string dir = "checkpoint_test_dir";
    flitzsound::EncodeOptions options = plain;
    options.checkpoint_dir = dir;
    options.checkpoint_frame_limit = 2;
    bool incomplete = false;
    try {
        flitzsound::encode(audio, options);
    } catch (const flitzsound::CheckpointIncomplete&) {
        incomplete = true;
    }
    CHECK(incomplete);
    // Resume in bounded steps until complete.
    std::vector<uint8_t> resumed;
    for (int step = 0; step < 10 && resumed.empty(); ++step) {
        try {
            resumed = flitzsound::encode(audio, options);
        } catch (const flitzsound::CheckpointIncomplete&) {
        }
    }
    CHECK(resumed == expected);
    // Fully checkpointed: a further identical run loads every frame
    // and still returns identical bytes.
    options.checkpoint_frame_limit = 0;
    CHECK(flitzsound::encode(audio, options) == expected);
    // Manifest mismatch (different effort) fails closed.
    flitzsound::EncodeOptions mismatched = options;
    mismatched.effort = 6;
    CHECK_THROWS(flitzsound::encode(audio, mismatched));
    // Manifest v2 (wave 193) binds format version, encoder-search
    // version and the D7/D4 lane flags (try_echo/try_phase4), so a
    // checkpoint can never resume under a different search or
    // lane-flag gate arm and silently mix frame payloads.
    {
        const std::string manifest = read_text(dir + "/manifest.txt");
        CHECK(manifest.rfind("flitzsound-checkpoint-v2\n", 0) == 0);
        CHECK(manifest.find("\nformat_major=") != std::string::npos);
        CHECK(manifest.find("\nformat_minor=") != std::string::npos);
        CHECK(manifest.find("\nencoder_search_version=") !=
              std::string::npos);
        CHECK(manifest.find("\ntry_echo=0\n") != std::string::npos);
        CHECK(manifest.find("\ntry_phase4=0\n") != std::string::npos);
        // Flipping either lane flag (or both) on resume fails
        // closed, even though the lane code has not landed and the
        // flags cannot change output bytes yet: the binding must
        // already be in place before gate runs rely on it.
        flitzsound::EncodeOptions lane = options;
        lane.try_echo = true;
        CHECK_THROWS(flitzsound::encode(audio, lane));
        lane = options;
        lane.try_phase4 = true;
        CHECK_THROWS(flitzsound::encode(audio, lane));
        lane.try_echo = true;
        CHECK_THROWS(flitzsound::encode(audio, lane));
        // A manifest from another format/search version (simulated
        // by editing the bound fields, as a newer encoder would
        // write them) and a pre-v2 manifest all fail closed.
        auto with_field = [](std::string text, const std::string& key,
                             const std::string& value) {
            const size_t begin = text.find(key);
            CHECK(begin != std::string::npos);
            const size_t value_begin = begin + key.size();
            const size_t value_end = text.find('\n', value_begin);
            CHECK(value_end != std::string::npos);
            text.replace(value_begin, value_end - value_begin, value);
            return text;
        };
        write_text(dir + "/manifest.txt",
                   with_field(manifest, "\nencoder_search_version=",
                              "999999"));
        CHECK_THROWS(flitzsound::encode(audio, options));
        write_text(dir + "/manifest.txt",
                   with_field(manifest, "\nformat_minor=", "999999"));
        CHECK_THROWS(flitzsound::encode(audio, options));
        std::string v1_manifest = manifest;
        v1_manifest.replace(0, std::string("flitzsound-checkpoint-v2").size(),
                            "flitzsound-checkpoint-v1");
        write_text(dir + "/manifest.txt", v1_manifest);
        CHECK_THROWS(flitzsound::encode(audio, options));
        // Restoring the exact manifest resumes unchanged: the
        // rejected attempts neither adopted nor corrupted frames.
        write_text(dir + "/manifest.txt", manifest);
        CHECK(flitzsound::encode(audio, options) == expected);
        // Flag-on checkpoint in a fresh dir: the fingerprint
        // differs from the flags-off one for identical audio and
        // options, interrupted + resumed output is byte-identical
        // (no lane code yet), and a flags-off resume into the
        // flag-on dir fails closed.
        const std::string lane_dir = "checkpoint_lane_test_dir";
        remove_dir(lane_dir);
        flitzsound::EncodeOptions lane_options = plain;
        lane_options.try_echo = true;
        lane_options.try_phase4 = true;
        lane_options.checkpoint_dir = lane_dir;
        lane_options.checkpoint_frame_limit = 1;
        bool lane_incomplete = false;
        try {
            flitzsound::encode(audio, lane_options);
        } catch (const flitzsound::CheckpointIncomplete&) {
            lane_incomplete = true;
        }
        CHECK(lane_incomplete);
        const std::string lane_manifest =
            read_text(lane_dir + "/manifest.txt");
        CHECK(lane_manifest != manifest);
        CHECK(lane_manifest.find("\ntry_echo=1\n") != std::string::npos);
        CHECK(lane_manifest.find("\ntry_phase4=1\n") !=
              std::string::npos);
        flitzsound::EncodeOptions lane_off = lane_options;
        lane_off.try_echo = false;
        lane_off.try_phase4 = false;
        lane_off.checkpoint_frame_limit = 0;
        CHECK_THROWS(flitzsound::encode(audio, lane_off));
        lane_options.checkpoint_frame_limit = 0;
        CHECK(flitzsound::encode(audio, lane_options) == expected);
        CHECK_THROWS(flitzsound::encode(audio, lane_off));
        CHECK(flitzsound::encode(audio, lane_options) == expected);
        remove_dir(lane_dir);
    }
    // Corrupt one frame payload: hash mismatch discards and
    // re-encodes that frame, output still byte-identical.
    corrupt_first_byte(dir + "/frame-000001.bin");
    CHECK(flitzsound::encode(audio, options) == expected);
    // Wave-145 hardening: the frame meta hash binds manifest
    // fingerprint + frame index + used_section flag. Flipping the
    // flag must fail the hash and re-encode, not change the header
    // must-understand bit. Output equality alone would not prove
    // re-encode (the header bit is the OR over all frames, so a
    // flip masked by another frame's bit yields identical output
    // even if adopted); the discriminating check is that the
    // original meta is restored verbatim, which only re-encode +
    // re-store does -- adoption would leave the flipped meta.
    {
        const std::string original_meta =
            read_text(dir + "/frame-000001.meta");
        std::string meta = original_meta;
        const size_t pos = meta.find_last_of("01");
        CHECK(pos != std::string::npos);
        meta[pos] = meta[pos] == '0' ? '1' : '0';
        CHECK(meta != original_meta);
        write_text(dir + "/frame-000001.meta", meta);
        CHECK(flitzsound::encode(audio, options) == expected);
        CHECK(read_text(dir + "/frame-000001.meta") == original_meta);
    }
    // A self-consistent frame bin+meta transplanted from another
    // encode (same options, different audio) must not be adopted.
    {
        AudioBuffer other = audio;
        for (auto& channel : other.planar)
            for (int32_t& sample : channel) sample /= 2;
        flitzsound::EncodeOptions other_options = plain;
        other_options.checkpoint_dir = "checkpoint_other_test_dir";
        (void)flitzsound::encode(other, other_options);
        // As with the flag flip, output equality alone is not the
        // discriminating check: capture this encode's frame 1 first
        // and require bin+meta restored verbatim (re-encode +
        // re-store), where adoption would leave the transplanted
        // pair in place.
        const std::string original_bin =
            read_text(dir + "/frame-000001.bin");
        const std::string original_meta =
            read_text(dir + "/frame-000001.meta");
        for (const char* ext : {"bin", "meta"})
            write_text(dir + "/frame-000001." + ext,
                       read_text(other_options.checkpoint_dir +
                                 "/frame-000001." + ext));
        CHECK(read_text(dir + "/frame-000001.meta") != original_meta);
        CHECK(flitzsound::encode(audio, options) == expected);
        CHECK(read_text(dir + "/frame-000001.bin") == original_bin);
        CHECK(read_text(dir + "/frame-000001.meta") == original_meta);
        remove_dir(other_options.checkpoint_dir);
    }
    // Manifest deleted but frames remain: wave-145 metas bind the
    // fingerprint, but adoption still requires a pre-existing
    // matching manifest (wave-120 gate retained as defence in
    // depth), so they must not be adopted; they are ignored,
    // re-encoded, output identical.
    std::remove((dir + "/manifest.txt").c_str());
    CHECK(flitzsound::encode(audio, options) == expected);
    // Incompatible combinations fail closed.
    flitzsound::EncodeOptions bad = options;
    bad.residual_dump_path = "checkpoint_test_dump.jsonl";
    CHECK_THROWS(flitzsound::encode(audio, bad));
    // Trial-level checkpoint (effort <= 8): one 16384-sample stereo
    // frame runs 3 decorrelation-mode trials + the swapped-order
    // trial; stepping with trial-limit 1 must be byte-identical to
    // uninterrupted, with no frame payload durable after one trial.
    {
        const AudioBuffer one = sine_stereo(16384);
        flitzsound::EncodeOptions plain_one;
        plain_one.effort = 8;
        plain_one.frame_samples = 16384;
        const std::vector<uint8_t> expected_one =
            flitzsound::encode(one, plain_one);
        const std::string tdir = "checkpoint_trial_test_dir";
        auto clean_trial_dir = [&] { remove_dir(tdir); };
        auto step_once = [&](flitzsound::EncodeOptions& opts,
                             std::vector<uint8_t>& out) {
            try {
                out = flitzsound::encode(one, opts);
                return true;
            } catch (const flitzsound::CheckpointIncomplete&) {
                return false;
            }
        };
        clean_trial_dir();
        flitzsound::EncodeOptions topts = plain_one;
        topts.checkpoint_dir = tdir;
        topts.checkpoint_trial_limit = 1;
        std::vector<uint8_t> stepped;
        int calls = 0;
        while (!step_once(topts, stepped) && calls < 32) {
            ++calls;
            if (calls == 1) {
                // Sub-frame proof: one trial durable, no frame yet.
                std::FILE* trial = std::fopen(
                    (tdir + "/frame-000000.plain.trial-00.meta").c_str(),
                    "rb");
                CHECK(trial != nullptr);
                if (trial) std::fclose(trial);
                std::FILE* frame = std::fopen(
                    (tdir + "/frame-000000.bin").c_str(), "rb");
                CHECK(frame == nullptr);
                if (frame) std::fclose(frame);
            }
        }
        ++calls;
        CHECK(stepped == expected_one);
        CHECK(calls >= 4); // 3 mode trials + swap, one per call.
        const int total_calls = calls;
        // Corrupt a trial payload: hash mismatch recomputes it.
        clean_trial_dir();
        stepped.clear();
        CHECK(!step_once(topts, stepped));
        CHECK(!step_once(topts, stepped));
        corrupt_first_byte(tdir + "/frame-000000.plain.trial-00.bin");
        topts.checkpoint_trial_limit = 0;
        CHECK(flitzsound::encode(one, topts) == expected_one);
        // Descriptor mismatch (swap two valid trial files): neither
        // descriptor matches the trial about to run, both recompute.
        clean_trial_dir();
        topts.checkpoint_trial_limit = 1;
        stepped.clear();
        CHECK(!step_once(topts, stepped));
        CHECK(!step_once(topts, stepped));
        for (const char* ext : {"bin", "meta"}) {
            const std::string a =
                tdir + "/frame-000000.plain.trial-00." + ext;
            const std::string b =
                tdir + "/frame-000000.plain.trial-01." + ext;
            const std::string tmp = tdir + "/swap-tmp." + ext;
            CHECK(std::rename(a.c_str(), tmp.c_str()) == 0);
            CHECK(std::rename(b.c_str(), a.c_str()) == 0);
            CHECK(std::rename(tmp.c_str(), b.c_str()) == 0);
        }
        topts.checkpoint_trial_limit = 0;
        CHECK(flitzsound::encode(one, topts) == expected_one);
        // Wave-145 hardening: a hash-valid empty mode-trial payload
        // (crafted under the v2 trial binding) must be recomputed,
        // never adopted as a size-0 incumbent suppressing real
        // trials. Only the DP trial may persist an empty marker.
        clean_trial_dir();
        topts.checkpoint_trial_limit = 1;
        stepped.clear();
        CHECK(!step_once(topts, stepped));
        {
            const std::string manifest = read_text(tdir + "/manifest.txt");
            const std::string meta =
                read_text(tdir + "/frame-000000.plain.trial-00.meta");
            const std::string descriptor = meta.substr(0, meta.find('\n'));
            const std::string binding = hex_digest(flitzsound::sha256(
                reinterpret_cast<const uint8_t*>(manifest.data()),
                manifest.size()));
            const std::string domain =
                "flitzsound-trial-v2\n" + binding +
                "\nframe=0\nprefix=plain\nordinal=0\ndescriptor=" +
                descriptor + "\nused_section=0\n";
            const std::string hash = hex_digest(flitzsound::sha256(
                reinterpret_cast<const uint8_t*>(domain.data()),
                domain.size()));
            write_text(tdir + "/frame-000000.plain.trial-00.bin", "");
            write_text(tdir + "/frame-000000.plain.trial-00.meta",
                       descriptor + "\n0 " + hash + " 0\n");
        }
        topts.checkpoint_trial_limit = 0;
        CHECK(flitzsound::encode(one, topts) == expected_one);
        // Manifest deleted: trials must not be adopted, so stepping
        // takes the full trial count again, not total_calls - 1.
        clean_trial_dir();
        topts.checkpoint_trial_limit = 1;
        stepped.clear();
        CHECK(!step_once(topts, stepped));
        std::remove((tdir + "/manifest.txt").c_str());
        calls = 0;
        while (!step_once(topts, stepped) && calls < 32) ++calls;
        ++calls;
        CHECK(stepped == expected_one);
        CHECK(calls == total_calls);
        clean_trial_dir();
        // Effort 9 stays frame-boundary: trial limit ignored, no
        // trial files, output identical to uninterrupted.
        const AudioBuffer nine = sine_stereo(4096);
        flitzsound::EncodeOptions plain_nine;
        plain_nine.effort = 9;
        plain_nine.frame_samples = 4096;
        const std::vector<uint8_t> expected_nine =
            flitzsound::encode(nine, plain_nine);
        flitzsound::EncodeOptions nopts = plain_nine;
        nopts.checkpoint_dir = tdir;
        nopts.checkpoint_trial_limit = 1;
        CHECK(flitzsound::encode(nine, nopts) == expected_nine);
        std::FILE* trial = std::fopen(
            (tdir + "/frame-000000.plain.trial-00.meta").c_str(), "rb");
        CHECK(trial == nullptr);
        if (trial) std::fclose(trial);
        clean_trial_dir();
    }
    // Sparse-lane inner trials (wave-145 coverage): repeat-by-2
    // material guarantees a lane-3 decimation candidate; its inner
    // mode trials persist under sparse0-lane3 and must step/resume
    // byte-identically, and a corrupt sparse trial recomputes.
    {
        const AudioBuffer base = sine_stereo(8192);
        AudioBuffer audio = make_audio(44100, 2, 16, 16384);
        for (int c = 0; c < 2; ++c)
            for (size_t i = 0; i < 16384; ++i)
                audio.planar[c][i] = base.planar[c][i / 2];
        flitzsound::EncodeOptions plain_sparse;
        plain_sparse.effort = 5;
        plain_sparse.frame_samples = 16384;
        const std::vector<uint8_t> expected_sparse =
            flitzsound::encode(audio, plain_sparse);
        const std::string sdir = "checkpoint_sparse_test_dir";
        auto clean_sparse_dir = [&] { remove_dir(sdir); };
        clean_sparse_dir();
        flitzsound::EncodeOptions sopts = plain_sparse;
        sopts.checkpoint_dir = sdir;
        sopts.checkpoint_trial_limit = 1;
        std::vector<uint8_t> stepped;
        for (int step = 0; step < 32 && stepped.empty(); ++step) {
            try {
                stepped = flitzsound::encode(audio, sopts);
            } catch (const flitzsound::CheckpointIncomplete&) {
            }
        }
        CHECK(stepped == expected_sparse);
        std::FILE* sparse_trial = std::fopen(
            (sdir + "/frame-000000.sparse0-lane3.trial-00.meta").c_str(),
            "rb");
        CHECK(sparse_trial != nullptr);
        if (sparse_trial) std::fclose(sparse_trial);
        // Force frame re-encode (adopting trials) with a corrupt
        // sparse trial: it recomputes, output identical.
        std::remove((sdir + "/frame-000000.bin").c_str());
        std::remove((sdir + "/frame-000000.meta").c_str());
        corrupt_first_byte(
            sdir + "/frame-000000.sparse0-lane3.trial-00.bin");
        sopts.checkpoint_trial_limit = 0;
        CHECK(flitzsound::encode(audio, sopts) == expected_sparse);
        clean_sparse_dir();
    }
    // C8 DP trial (wave-145 coverage; full suite only, the DP gate
    // needs a >=131072-sample effort-8 frame): stepping must persist
    // a dp trial and resume byte-identically; a corrupt DP trial
    // recomputes. Mono silence keeps the archival frame cheap.
    if (!quick()) {
        const AudioBuffer audio = make_audio(44100, 1, 16, 131072);
        flitzsound::EncodeOptions plain_dp;
        plain_dp.effort = 8;
        plain_dp.frame_samples = 131072;
        const std::vector<uint8_t> expected_dp =
            flitzsound::encode(audio, plain_dp);
        const std::string ddir = "checkpoint_dp_test_dir";
        auto clean_dp_dir = [&] { remove_dir(ddir); };
        clean_dp_dir();
        flitzsound::EncodeOptions dopts = plain_dp;
        dopts.checkpoint_dir = ddir;
        dopts.checkpoint_trial_limit = 1;
        std::vector<uint8_t> stepped;
        for (int step = 0; step < 64 && stepped.empty(); ++step) {
            try {
                stepped = flitzsound::encode(audio, dopts);
            } catch (const flitzsound::CheckpointIncomplete&) {
            }
        }
        CHECK(stepped == expected_dp);
        int dp_ordinal = -1;
        for (int i = 0; i < 16 && dp_ordinal < 0; ++i) {
            char path[192];
            std::snprintf(path, sizeof(path),
                          "%s/frame-000000.plain.trial-%02d.meta",
                          ddir.c_str(), i);
            if (read_text(path).rfind("dp mode=", 0) == 0) dp_ordinal = i;
        }
        CHECK(dp_ordinal >= 0);
        std::remove((ddir + "/frame-000000.bin").c_str());
        std::remove((ddir + "/frame-000000.meta").c_str());
        {
            char path[192];
            std::snprintf(path, sizeof(path),
                          "%s/frame-000000.plain.trial-%02d.bin",
                          ddir.c_str(), dp_ordinal);
            corrupt_first_byte(path);
        }
        dopts.checkpoint_trial_limit = 0;
        CHECK(flitzsound::encode(audio, dopts) == expected_dp);
        clean_dp_dir();
    }
    // Clean up scratch (best effort; test dir is disposable).
    remove_dir(dir);
}

void test_format_strictness() {
    // Silent and heavily padded 32-bit stereo: decorrelated streams
    // are 33/34 bits wide, so the wasted-bits count would exceed the
    // u5 field without the encoder cap at 31.
    for (int pattern = 0; pattern < 2; ++pattern) {
        AudioBuffer audio = make_audio(48000, 2, 32, 48000);
        if (pattern == 1)
            for (size_t i = 0; i < audio.frames(); ++i) {
                audio.planar[0][i] = static_cast<int32_t>((i % 3) - 1) << 30;
                audio.planar[1][i] = static_cast<int32_t>((i % 5) - 2) << 29;
            }
        flitzsound::EncodeOptions options;
        options.effort = 6;
        const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
        CHECK(flitzsound::decode(encoded).planar == audio.planar);
    }

    AudioBuffer audio = sine_stereo(22050);
    flitzsound::EncodeOptions options;
    options.tags = {{"TITLE", "Strict"}};
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);

    // Trailing bytes after the final frame record are refused.
    std::vector<uint8_t> trailing = encoded;
    trailing.push_back(0);
    CHECK_THROWS(flitzsound::decode(trailing));

    // A tag without '=' is not NAME=value and is refused.
    std::vector<uint8_t> bad_tag = encoded;
    const std::string needle = "TITLE=Strict";
    const auto at = std::search(bad_tag.begin(), bad_tag.end(), needle.begin(),
                                needle.end());
    CHECK(at != bad_tag.end());
    at[5] = 'X';
    CHECK_THROWS(flitzsound::probe(bad_tag));

    // Duplicate StreamInfo block is refused.
    const uint32_t header_len = static_cast<uint32_t>(encoded[20]) |
                                (static_cast<uint32_t>(encoded[21]) << 8) |
                                (static_cast<uint32_t>(encoded[22]) << 16) |
                                (static_cast<uint32_t>(encoded[23]) << 24);
    const uint32_t block_len = static_cast<uint32_t>(encoded[28]) |
                               (static_cast<uint32_t>(encoded[29]) << 8) |
                               (static_cast<uint32_t>(encoded[30]) << 16) |
                               (static_cast<uint32_t>(encoded[31]) << 24);
    std::vector<uint8_t> duplicate = encoded;
    duplicate.insert(duplicate.begin() + 24 + 8 + block_len,
                     encoded.begin() + 24, encoded.begin() + 24 + 8 + block_len);
    const uint32_t new_header_len = header_len + 8 + block_len;
    for (int i = 0; i < 4; ++i)
        duplicate[20 + i] = static_cast<uint8_t>(new_header_len >> (8 * i));
    CHECK_THROWS(flitzsound::probe(duplicate));
}


// Format hardening (2026-12-18): seek-table contiguity and exact
// agreement with the record chain, frame payload cap, decode_range
// allocation backed by decoded frames (never by the untrusted
// header total), and total_samples == 0 semantics.
// Table-version binding + pinned leniencies (v0.1 preview blockers,
// docs/FORMAT.md "Table version"): learned-table changes must never
// silently break existing files.
void test_table_version() {
    AudioBuffer audio = sine_stereo(4096);
    flitzsound::EncodeOptions options;
    options.effort = 3;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    CHECK(flitzsound::probe(encoded).table_version == 1);
    CHECK(flitzsound::decode(encoded).planar == audio.planar);
    auto get_u32 = [](const std::vector<uint8_t>& b, size_t at) {
        return static_cast<uint32_t>(b[at]) |
               (static_cast<uint32_t>(b[at + 1]) << 8) |
               (static_cast<uint32_t>(b[at + 2]) << 16) |
               (static_cast<uint32_t>(b[at + 3]) << 24);
    };
    const uint32_t header_len = get_u32(encoded, 20);
    // Locate the TableVersion block (critical type 0x80000006).
    size_t table_at = 0;
    for (size_t pos = 24; pos + 8 <= header_len;) {
        const uint32_t type = get_u32(encoded, pos);
        const uint32_t len = get_u32(encoded, pos + 4);
        if (type == 0x80000006u) table_at = pos;
        pos += 8 + len;
    }
    CHECK(table_at != 0);
    CHECK(get_u32(encoded, table_at + 4) == 36);

    // Newer minor version: refused everywhere, including probe.
    std::vector<uint8_t> newer_minor = encoded;
    newer_minor[10] = 2; // minor u16 at offset 10
    newer_minor[11] = 0;
    CHECK_THROWS(flitzsound::probe(newer_minor));
    CHECK_THROWS(flitzsound::decode(newer_minor));

    // Table hash mismatch: probe works, every decode surface refuses.
    std::vector<uint8_t> wrong_tables = encoded;
    wrong_tables[table_at + 8 + 4] ^= 0xFF; // first hash byte
    CHECK(flitzsound::probe(wrong_tables).table_version == 1);
    CHECK_THROWS(flitzsound::decode(wrong_tables));
    CHECK_THROWS(flitzsound::decode_range(wrong_tables, 0, 16));
    {
        flitzsound::StreamDecoder stream;
        CHECK_THROWS(stream.feed(wrong_tables.data(), wrong_tables.size()));
    }

    // Table version bump without matching tables: also refused.
    std::vector<uint8_t> future_tables = encoded;
    future_tables[table_at + 8] = 2; // table_version u32
    CHECK(flitzsound::probe(future_tables).table_version == 2);
    CHECK_THROWS(flitzsound::decode(future_tables));

    // Legacy file with the block removed: probe works (version 0),
    // decoding refuses instead of guessing the tables.
    std::vector<uint8_t> legacy = encoded;
    legacy.erase(legacy.begin() + static_cast<std::ptrdiff_t>(table_at),
                 legacy.begin() + static_cast<std::ptrdiff_t>(table_at + 44));
    const uint32_t legacy_header_len = header_len - 44;
    for (int i = 0; i < 4; ++i)
        legacy[20 + i] = static_cast<uint8_t>(legacy_header_len >> (8 * i));
    CHECK(flitzsound::probe(legacy).table_version == 0);
    CHECK_THROWS(flitzsound::decode(legacy));

    // Duplicate TableVersion block: refused at parse.
    std::vector<uint8_t> duplicate = encoded;
    duplicate.insert(duplicate.begin() +
                         static_cast<std::ptrdiff_t>(table_at + 44),
                     encoded.begin() + static_cast<std::ptrdiff_t>(table_at),
                     encoded.begin() +
                         static_cast<std::ptrdiff_t>(table_at + 44));
    const uint32_t dup_header_len = header_len + 44;
    for (int i = 0; i < 4; ++i)
        duplicate[20 + i] = static_cast<uint8_t>(dup_header_len >> (8 * i));
    CHECK_THROWS(flitzsound::probe(duplicate));

    // May-ignore bits are ignored by definition.
    std::vector<uint8_t> may_ignore = encoded;
    may_ignore[16] = 0xFF;
    may_ignore[17] = 0xFF;
    CHECK(flitzsound::decode(may_ignore).planar == audio.planar);

    // Invalid UTF-8 tag: refused on encode and on decode/probe.
    flitzsound::EncodeOptions bad_tag_options;
    bad_tag_options.effort = 3;
    bad_tag_options.tags = {{"TITLE", std::string("\xC3\x28", 2)}};
    CHECK_THROWS(flitzsound::encode(audio, bad_tag_options));
    flitzsound::EncodeOptions tag_options;
    tag_options.effort = 3;
    tag_options.tags = {{"TITLE", "Ok"}};
    std::vector<uint8_t> bad_utf8 = flitzsound::encode(audio, tag_options);
    const std::string needle = "TITLE=Ok";
    const auto at = std::search(bad_utf8.begin(), bad_utf8.end(),
                                needle.begin(), needle.end());
    CHECK(at != bad_utf8.end());
    at[6] = static_cast<char>(0xFF);
    CHECK_THROWS(flitzsound::probe(bad_utf8));

    // Channel mask naming the wrong number of positions: refused on
    // encode; a consistent mask round-trips.
    AudioBuffer masked = audio;
    masked.channel_mask = 0x1; // one position, two channels
    CHECK_THROWS(flitzsound::encode(masked, options));
    masked.channel_mask = 0x3; // front left + front right
    const std::vector<uint8_t> masked_encoded =
        flitzsound::encode(masked, options);
    CHECK(flitzsound::probe(masked_encoded).channel_mask == 0x3);
    CHECK(flitzsound::decode(masked_encoded).planar == audio.planar);
}

void test_format_hardening() {
    auto get32 = [](const std::vector<uint8_t>& b, size_t at) {
        return static_cast<uint32_t>(b[at]) |
               (static_cast<uint32_t>(b[at + 1]) << 8) |
               (static_cast<uint32_t>(b[at + 2]) << 16) |
               (static_cast<uint32_t>(b[at + 3]) << 24);
    };
    auto put32 = [](std::vector<uint8_t>& b, size_t at, uint32_t v) {
        for (int i = 0; i < 4; ++i)
            b[at + i] = static_cast<uint8_t>(v >> (8 * i));
    };
    auto put64 = [](std::vector<uint8_t>& b, size_t at, uint64_t v) {
        for (int i = 0; i < 8; ++i)
            b[at + i] = static_cast<uint8_t>(v >> (8 * i));
    };
    // Payload offset of the first metadata block of `type`, or npos.
    auto block_payload = [&](const std::vector<uint8_t>& b, uint32_t type) {
        const uint32_t header_len = get32(b, 20);
        size_t pos = 24;
        while (pos + 8 <= header_len) {
            const uint32_t block_type = get32(b, pos);
            const uint32_t block_len = get32(b, pos + 4);
            if (block_type == type) return pos + 8;
            pos += 8 + block_len;
        }
        return std::string::npos;
    };

    AudioBuffer audio = sine_stereo(20000, 16);
    flitzsound::EncodeOptions options;
    options.effort = 3;
    options.frame_samples = 4096;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    const size_t seek_at = block_payload(encoded, 0x00000003);
    CHECK(seek_at != std::string::npos);
    CHECK(get32(encoded, seek_at) == 5); // 4x4096 + 3616.
    const size_t entry = seek_at + 4;    // Entry i at entry + 20*i:
                                         // sample u64, byte u64, len u32.
    const uint32_t header_len = get32(encoded, 20);

    // Seek contiguity: gaps, nonzero start and short coverage are
    // refused at header parse (probe), before any audio is located.
    {
        std::vector<uint8_t> bad = encoded;
        put64(bad, entry + 20, 4097); // Entry 1 sample gap.
        CHECK_THROWS(flitzsound::probe(bad));
        bad = encoded;
        put64(bad, entry, 1); // First entry not at sample 0.
        CHECK_THROWS(flitzsound::probe(bad));
        bad = encoded;
        put64(bad, entry + 8, 12); // First entry not at byte 0.
        CHECK_THROWS(flitzsound::probe(bad));
        bad = encoded;
        put32(bad, entry + 20 * 4 + 16, 3615); // Last entry short of total.
        CHECK_THROWS(flitzsound::probe(bad));
        bad = encoded;
        put64(bad, entry + 20 + 8, 12); // Byte offsets collapse.
        CHECK_THROWS(flitzsound::probe(bad));
    }
    // A byte offset that stays plausible in the header but does not
    // match the record chain is refused by every decode surface:
    // the table must never steer a range to wrong audio.
    {
        std::vector<uint8_t> bad = encoded;
        put64(bad, entry + 20 * 4 + 8,
              [&] {
                  uint64_t v = 0;
                  for (int i = 0; i < 8; ++i)
                      v |= static_cast<uint64_t>(
                               bad[entry + 20 * 4 + 8 + i])
                           << (8 * i);
                  return v + 1;
              }());
        (void)flitzsound::probe(bad); // Header alone cannot tell.
        CHECK_THROWS(flitzsound::decode(bad));
        CHECK_THROWS(flitzsound::decode_range(bad, 0, 16));
        CHECK_THROWS(flitzsound::decode_range(bad, 19000, 100));
        flitzsound::StreamDecoder decoder;
        CHECK_THROWS(decoder.feed(bad.data(), bad.size()));
    }
    // Unknown total (0) with a seek table: the table is still
    // verified against the records, including at stream finish.
    {
        std::vector<uint8_t> unknown = encoded;
        const size_t info_at = block_payload(unknown, 0x80000001);
        put64(unknown, info_at + 10, 0);            // total = unknown.
        std::fill(unknown.begin() + static_cast<std::ptrdiff_t>(info_at + 22),
                  unknown.begin() + static_cast<std::ptrdiff_t>(info_at + 54),
                  0);                               // No PCM hash.
        CHECK(flitzsound::decode(unknown).planar == audio.planar);
        // Extra frame record beyond the table: refused everywhere.
        std::vector<uint8_t> extra = unknown;
        extra.insert(extra.end(), unknown.begin() + header_len,
                     unknown.begin() + header_len + 64);
        // (The appended bytes need not be a whole record: the seek
        // count check fires on the record header / at finish.)
        CHECK_THROWS(flitzsound::decode(extra));
        flitzsound::StreamDecoder decoder;
        bool threw = false;
        try {
            (void)decoder.feed(extra.data(), extra.size());
            decoder.finish();
        } catch (const std::exception&) {
            threw = true;
        }
        CHECK(threw);
    }

    // Frame payload cap: an out-of-bounds payload_len claim is
    // refused from the 12-byte record header alone, so a streaming
    // decoder never buffers toward an untrusted length.
    for (uint32_t claim : {0u, 0xFFFFFFFFu, (1u << 28)}) {
        std::vector<uint8_t> bad = encoded;
        put32(bad, header_len + 4, claim);
        CHECK_THROWS(flitzsound::decode(bad));
        CHECK_THROWS(flitzsound::decode_range(bad, 0, 16));
        flitzsound::StreamDecoder decoder;
        // Header + record header only: must throw now, not wait for
        // `claim` payload bytes to arrive.
        CHECK_THROWS(decoder.feed(bad.data(), header_len + 12));
    }
    // The reference encoder stays inside the cap even on full-scale
    // noise at the widest channel/bit combinations.
    for (auto [channels, bits] :
         {std::pair{1, 8}, std::pair{2, 16}, std::pair{8, 32}}) {
        AudioBuffer noise = make_audio(44100, channels, bits, 4096);
        std::mt19937 rng(4242);
        const int64_t lo = -(1ll << (bits - 1));
        const uint64_t span = 1ull << bits;
        for (auto& channel : noise.planar)
            for (auto& sample : channel)
                sample = static_cast<int32_t>(
                    lo + static_cast<int64_t>(rng() % span));
        flitzsound::EncodeOptions noise_options;
        noise_options.effort = 6;
        noise_options.frame_samples = 4096;
        const std::vector<uint8_t> file =
            flitzsound::encode(noise, noise_options);
        const uint32_t hlen = get32(file, 20);
        const uint32_t frame_len = get32(file, hlen);
        const uint32_t payload_len = get32(file, hlen + 4);
        const uint64_t cap = static_cast<uint64_t>(channels) * frame_len *
                                 ((bits + 8) / 8) +
                             (64u << 10);
        CHECK(payload_len <= cap);
        CHECK(flitzsound::decode(file).planar == noise.planar);
    }

    // decode_range must not allocate from the untrusted header
    // total: a huge claimed total with no frames behind it fails
    // as truncated/corrupt, never as an allocation failure.
    {
        flitzsound::StreamEncoder encoder(44100, 2, 16, 0, options);
        std::vector<uint8_t> bytes = encoder.finish(); // Header only.
        const size_t info_at = block_payload(bytes, 0x80000001);
        put64(bytes, info_at + 10, 1ull << 40); // Lie: 1T samples.
        bool corrupt = false;
        try {
            (void)flitzsound::decode_range(bytes, 0, 1ull << 40);
        } catch (const std::runtime_error&) {
            corrupt = true;
        } catch (const std::exception&) {
        }
        CHECK(corrupt);
        // Many tiny records claiming coverage of a huge range: the
        // overlapping frames must CRC-verify and decode before the
        // output buffer exists, so this also fails closed cheaply.
        std::vector<uint8_t> many = bytes;
        put64(many, info_at + 10, 100ull << 20);
        for (int i = 0; i < 100; ++i) {
            const size_t at = many.size();
            many.resize(at + 13, 0);
            put32(many, at, 1u << 20); // frame_len
            put32(many, at + 4, 1);    // payload_len
            put32(many, at + 8, 0);    // crc (wrong)
        }
        corrupt = false;
        try {
            (void)flitzsound::decode_range(many, 0, 100ull << 20);
        } catch (const std::runtime_error&) {
            corrupt = true;
        } catch (const std::exception&) {
        }
        CHECK(corrupt);
    }

    // total_samples == 0 semantics: unknown length or empty,
    // indistinguishable. Full/streaming decode reads to end of
    // input; decode_range accepts only the empty range at 0.
    {
        flitzsound::StreamEncoder encoder(44100, 2, 16, 0, options);
        std::vector<uint8_t> bytes = encoder.feed(audio.planar, 20000);
        const std::vector<uint8_t> tail = encoder.finish();
        bytes.insert(bytes.end(), tail.begin(), tail.end());
        CHECK(flitzsound::probe(bytes).total_samples == 0);
        CHECK(flitzsound::decode(bytes).planar == audio.planar);
        CHECK(flitzsound::decode_range(bytes, 0, 0).frames() == 0);
        CHECK_THROWS(flitzsound::decode_range(bytes, 0, 1));
        CHECK_THROWS(flitzsound::decode_range(bytes, 1, 0));
        // Empty audio encodes to the same total == 0 header shape.
        const AudioBuffer empty = make_audio(44100, 2, 16, 0);
        const std::vector<uint8_t> empty_file =
            flitzsound::encode(empty, options);
        CHECK(flitzsound::probe(empty_file).total_samples == 0);
        CHECK(flitzsound::decode(empty_file).frames() == 0);
        CHECK(flitzsound::decode_range(empty_file, 0, 0).frames() == 0);
        CHECK_THROWS(flitzsound::decode_range(empty_file, 0, 1));
        flitzsound::StreamDecoder decoder;
        (void)decoder.feed(empty_file.data(), empty_file.size());
        decoder.finish();
        CHECK(decoder.samples_decoded() == 0);
    }
}

// CRC-valid crafted frames: payloads that pass the frame CRC-32C and
// reach deep decode paths with adversarial residual sequences. The
// cascade pump (constant huge Rice residuals into NLMS-256 + sign-sign
// -256) overflowed int64 prediction accumulation before the
// past-clamp/saturating-accumulator fix; it must now fail closed with
// an exception, never UB (sanitizers enforce this in CI).
void test_crafted_frames() {
    AudioBuffer audio = sine_stereo(8192);
    flitzsound::EncodeOptions options;
    options.frame_samples = 8192;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    const uint32_t header_len = static_cast<uint32_t>(encoded[20]) |
                                (static_cast<uint32_t>(encoded[21]) << 8) |
                                (static_cast<uint32_t>(encoded[22]) << 16) |
                                (static_cast<uint32_t>(encoded[23]) << 24);

    auto splice = [&](const std::vector<uint8_t>& payload, uint32_t samples) {
        std::vector<uint8_t> out(encoded.begin(),
                                 encoded.begin() + header_len);
        auto put32 = [&](uint32_t v) {
            for (int i = 0; i < 4; ++i)
                out.push_back(static_cast<uint8_t>(v >> (8 * i)));
        };
        put32(samples);
        put32(static_cast<uint32_t>(payload.size()));
        put32(flitzsound::crc32c(payload.data(), payload.size()));
        out.insert(out.end(), payload.begin(), payload.end());
        return out;
    };
    // nlms_mode: 0 classic stages, 1 fine-mu escape on both stages
    // (order 256, fine mu codes 1 = 384 and 13 = 10240), 2 refused
    // order code 7, 3 nested escape (inner order code 6).
    auto pump_payload = [](int64_t value, int ss_order_code = 5,
                           int ss_step_code = 7, int nlms_mode = 0) {
        flitzsound::BitWriter w;
        w.write_bits(0, 3);  // independent channels
        w.write_bits(0, 5);  // wasted bits
        w.write_bit(0);      // leaf
        w.write_bits(3, 3);  // LPC
        w.write_bits(1, 6);  // order 1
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
            w.write_bits(5, 3);  // order 256
            w.write_bits(7, 3);  // mu 16384
        }
        w.write_bit(1);      // second stage on
        if (nlms_mode == 1) {
            w.write_bits(6, 3);
            w.write_bits(5, 3);
            w.write_bits(13, 4); // fine mu 10240
        } else {
            w.write_bits(5, 3);
            w.write_bits(7, 3);
        }
        w.write_bit(1);      // sign-sign on
        w.write_bits(static_cast<uint64_t>(ss_order_code), 3);
        w.write_bits(static_cast<uint64_t>(ss_step_code), 3);
        w.write_bits(0, 2);  // Rice
        w.write_bits(31, 5); // k = 31
        const uint64_t mapped = value >= 0
                                    ? static_cast<uint64_t>(value) * 2
                                    : static_cast<uint64_t>(-value) * 2 - 1;
        for (int i = 0; i < 1023; ++i) {
            for (uint64_t q = 0; q < (mapped >> 31); ++q) w.write_bit(0);
            w.write_bit(1);
            w.write_bits(mapped & ((1ull << 31) - 1), 31);
        }
        return w.finish();
    };
    for (int64_t value : {1ll << 36, -(1ll << 36), 1ll << 40}) {
        const std::vector<uint8_t> crafted = splice(pump_payload(value), 1024);
        CHECK_THROWS(flitzsound::decode(crafted));
        CHECK_THROWS(flitzsound::decode_range(crafted, 0, 64));
        flitzsound::StreamDecoder decoder;
        CHECK_THROWS(decoder.feed(crafted.data(), crafted.size()));
    }
    // Archival long sign-sign pumps: dense 1024 (order code 7, step
    // code 0) and combiner 1024 (step code 5) must stay bounded and
    // fail closed on the same adversarial residuals; step code 7
    // with a long order code is refused at parse time.
    for (auto [order_code, step_code] :
         {std::pair{7, 0}, std::pair{6, 1}, std::pair{7, 5},
          std::pair{6, 4}, std::pair{7, 7}, std::pair{6, 7}}) {
        const std::vector<uint8_t> crafted =
            splice(pump_payload(1ll << 40, order_code, step_code), 1024);
        CHECK_THROWS(flitzsound::decode(crafted));
    }
    // Fine-mu escape pumps (both NLMS stages) must parse and stay
    // bounded on the same adversarial residuals; refused order
    // code 7 and a nested escape are refused at parse time.
    for (int nlms_mode : {1, 2, 3}) {
        const std::vector<uint8_t> crafted =
            splice(pump_payload(1ll << 40, 5, 7, nlms_mode), 1024);
        CHECK_THROWS(flitzsound::decode(crafted));
    }
    // Random CRC-valid payloads must decode or throw, never crash.
    std::mt19937 rng(777);
    for (int i = 0; i < 200; ++i) {
        std::vector<uint8_t> payload(rng() % 2048);
        for (auto& b : payload) b = static_cast<uint8_t>(rng() % 256);
        if (payload.empty()) payload.push_back(0);
        try {
            (void)flitzsound::decode(splice(payload, 8192));
        } catch (const std::exception&) {
        }
        ++g_checks;
    }
}

void test_auto_frame() {
    // Auto frame policy (docs/CODEC.md "Long frames"): effort tiers at
    // 44.1 kHz, explicit frame_samples overrides, streaming encoder agrees.
    AudioBuffer audio = sine_stereo(5000, 16);
    const struct {
        int effort;
        uint32_t frame;
    } cases[] = {{0, 16384}, {4, 16384}, {5, 65536}, {6, 131072},
                 {7, 131072}, {8, 262144}, {9, 262144},
                 // Effort 10 nominal is the archival epoch size.
                 {10, 1048576}};
    for (const auto& c : cases) {
        flitzsound::EncodeOptions options;
        options.effort = c.effort;
        const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
        CHECK(flitzsound::probe(encoded).frame_samples == c.frame);
        CHECK(flitzsound::decode(encoded).planar == audio.planar);
    }
    flitzsound::EncodeOptions options;
    options.effort = 8;
    options.frame_samples = 8192;
    CHECK(flitzsound::probe(flitzsound::encode(audio, options)).frame_samples ==
          8192);
    flitzsound::EncodeOptions stream_options;
    stream_options.effort = 6;
    flitzsound::StreamEncoder encoder(44100, 2, 16, 0, stream_options);
    std::vector<uint8_t> bytes = encoder.feed(audio.planar, audio.frames());
    const std::vector<uint8_t> tail = encoder.finish();
    bytes.insert(bytes.end(), tail.begin(), tail.end());
    CHECK(flitzsound::probe(bytes).frame_samples == 131072);
}

void test_long_frame_gate_depth() {
    // Segment portfolio gates are length-based via a negative gate
    // depth offset inside long frames (docs/CODEC.md "Long-frame
    // gate depth"); the residual dump must still report actual tree
    // depth (root = 0, never negative), and the file must round-trip.
    const AudioBuffer audio = sine_stereo(quick() ? 40960 : 131072 + 8192);
    flitzsound::EncodeOptions options;
    options.effort = 6; // Auto frame 131072 at 44.1 kHz.
    const std::string path = "long_frame_dump_test.jsonl";
    options.residual_dump_path = path;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    CHECK(flitzsound::probe(encoded).frame_samples == 131072);
    CHECK(flitzsound::decode(encoded).planar == audio.planar);
    std::ifstream in(path);
    CHECK(in.good());
    std::stringstream buffer;
    buffer << in.rdbuf();
    const std::string dump = buffer.str();
    std::remove(path.c_str());
    CHECK(dump.find("\"depth\":-") == std::string::npos);
    long long segment_total = 0;
    const std::string key = "\"segment_len\":";
    for (size_t pos = dump.find(key); pos != std::string::npos;
         pos = dump.find(key, pos + key.size()))
        segment_total += std::stoll(dump.substr(pos + key.size()));
    CHECK(segment_total == static_cast<long long>(audio.frames()) * 2);
}

// part 0 = whole group; parts 1-4 partition it for core-linux
// CI (see test_round_trips). Part 1 keeps the effort-10 encode
// together with the effort-9 size comparison that needs it;
// part 4 is the short-file corner alone (see below).
void test_epoch_trial(int part = 0) {
    // Effort 10 archival epoch trial (docs/CODEC.md "Effort 10"):
    // exact frame-partition trials per epoch, nominal header frame =
    // epoch size, records may vary, never larger than effort 9 auto,
    // decode_range across partition boundaries, residual dump
    // describes only the winning partition, explicit frame_samples
    // disables the trial, streaming uses the e10 auto frame.
    AudioBuffer audio = sine_stereo(quick() ? 4096 : 20000);
    {
        std::mt19937 rng(7);
        std::uniform_int_distribution<int> noise(-2000, 2000);
        for (size_t i = 0; i < audio.frames(); ++i)
            for (int c = 0; c < 2; ++c)
                audio.planar[c][i] = clamp_sample(
                    audio.planar[c][i] * 0.8 + noise(rng), 16);
    }
    if (part == 0 || part == 1) {
    flitzsound::EncodeOptions options;
    options.effort = 10;
    const std::string path = "epoch_trial_dump_test.jsonl";
    options.residual_dump_path = path;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    CHECK(flitzsound::probe(encoded).frame_samples == 1048576);
    CHECK(flitzsound::decode(encoded).planar == audio.planar);
    const AudioBuffer range = flitzsound::decode_range(encoded, quick() ? 3000 : 15000, quick() ? 1000 : 4000);
    for (int c = 0; c < 2; ++c)
        for (size_t i = 0; i < (quick() ? 1000u : 4000u); ++i)
            CHECK(range.planar[c][i] == audio.planar[c][(quick() ? 3000 : 15000) + i]);
    flitzsound::EncodeOptions e9;
    e9.effort = 9;
    CHECK(encoded.size() <= flitzsound::encode(audio, e9).size());
    std::ifstream in(path);
    CHECK(in.good());
    std::stringstream buffer;
    buffer << in.rdbuf();
    const std::string dump = buffer.str();
    std::remove(path.c_str());
    CHECK(dump.find("\"depth\":-") == std::string::npos);
    long long segment_total = 0;
    const std::string key = "\"segment_len\":";
    for (size_t pos = dump.find(key); pos != std::string::npos;
         pos = dump.find(key, pos + key.size()))
        segment_total += std::stoll(dump.substr(pos + key.size()));
    CHECK(segment_total == static_cast<long long>(audio.frames()) * 2);
    }
    if (part == 0 || part == 2) {
    flitzsound::EncodeOptions explicit_options;
    explicit_options.effort = 10;
    explicit_options.frame_samples = 16384;
    const std::vector<uint8_t> explicit_encoded =
        flitzsound::encode(audio, explicit_options);
    CHECK(flitzsound::probe(explicit_encoded).frame_samples == 16384);
    CHECK(flitzsound::decode(explicit_encoded).planar == audio.planar);
    }
    if (part == 0 || part == 3) {
    flitzsound::EncodeOptions stream_options;
    stream_options.effort = 10;
    flitzsound::StreamEncoder encoder(44100, 2, 16, 0, stream_options);
    std::vector<uint8_t> bytes = encoder.feed(audio.planar, audio.frames());
    const std::vector<uint8_t> tail = encoder.finish();
    bytes.insert(bytes.end(), tail.begin(), tail.end());
    CHECK(flitzsound::probe(bytes).frame_samples == 524288);
    CHECK(flitzsound::decode(bytes).planar == audio.planar);
    }
    if (part == 0 || part == 4) {
    // Short-file corner: total <= the e9 auto frame, so a
    // standalone e9 encode is a single frame and builds no section
    // graph, while the e10 trial plans several candidate partitions
    // and does. The e9 candidate inside the trial must still bound
    // the result exactly (it is encoded without the graph, matching
    // standalone e9; other partitions keep the graph and can only
    // win on exact charged bytes). At 11025 Hz the e9 auto frame is
    // 65536, so a 65536-sample repeated-section file sits exactly
    // on the corner with a non-empty, attractive section graph.
    // The length cannot shrink: the section graph needs at least
    // two 32768-sample blocks, so 65536 is the smallest fixture
    // that exercises the corner at all. It is mono, and its own
    // CI shard (epoch:4), because the original stereo fixture in
    // epoch:2 timed out the 50-minute core-linux test step (run
    // 50524195688, first run after 6b97dd9): stereo e9/e10 exact-
    // encodes up to ~9 decorrelation modes x 2 streams per frame
    // across 5 trial partitions plus the standalone e9, while the
    // corner logic (planned-frame count, graph asymmetry, bound)
    // is channel-agnostic and mono exact-encodes one mode x 1
    // stream. The stereo e10<=e9 bound stays covered by part 1.
    // Full-size only: archival searches are minutes under the
    // sanitizer quick mode.
    if (!quick()) {
        AudioBuffer repeated = make_audio(11025, 1, 16, 65536);
        const double amp = 32767.0 * 0.8;
        for (size_t i = 0; i < repeated.frames(); ++i) {
            const double t = static_cast<double>(i) / 44100.0;
            repeated.planar[0][i] = clamp_sample(
                amp * std::sin(2 * kPi * 440 * t) +
                    0.3 * amp * std::sin(2 * kPi * 1320 * t),
                16);
        }
        std::mt19937 rng(11);
        std::uniform_int_distribution<int> noise(-3000, 3000);
        for (size_t i = 0; i < 32768; ++i)
            repeated.planar[0][i] = clamp_sample(
                repeated.planar[0][i] * 0.8 + noise(rng), 16);
        for (size_t i = 32768; i < repeated.frames(); ++i)
            repeated.planar[0][i] = repeated.planar[0][i - 32768];
        flitzsound::EncodeOptions rep9;
        rep9.effort = 9;
        flitzsound::EncodeOptions rep10;
        rep10.effort = 10;
        const std::string rep_dump_path = "epoch_corner_dump_test.jsonl";
        rep10.residual_dump_path = rep_dump_path;
        const std::vector<uint8_t> rep_e9 =
            flitzsound::encode(repeated, rep9);
        const std::vector<uint8_t> rep_e10 =
            flitzsound::encode(repeated, rep10);
        // Exactly on the corner: e9 auto frame = total, e10 epoch
        // nominal = 4x that, and standalone e9 built no section
        // graph (flag clear). The dump proves the repeated section
        // really was priced and chosen as a kind-7 leaf at lag
        // 32768 in the winning partition, so the graph asymmetry
        // is exercised, not just planned. (The section-history
        // flag itself need not set: a winning single-frame
        // partition references the repeat within its own frame.)
        CHECK(flitzsound::probe(rep_e9).frame_samples == 65536);
        CHECK(!flitzsound::probe(rep_e9).section_history);
        CHECK(flitzsound::probe(rep_e10).frame_samples == 262144);
        {
            std::ifstream in(rep_dump_path);
            CHECK(in.good());
            std::stringstream buffer;
            buffer << in.rdbuf();
            const std::string dump = buffer.str();
            std::remove(rep_dump_path.c_str());
            CHECK(dump.find("\"predictor_kind\":7") != std::string::npos);
            CHECK(dump.find("\"pitch_lag\":32768") != std::string::npos);
        }
        CHECK(rep_e10.size() <= rep_e9.size());
        CHECK(flitzsound::decode(rep_e10).planar == repeated.planar);
    }
    }
}

// Sparse-PCM pre-transform lane (docs/FORMAT.md): grid512,
// companding index and decimation frames must round-trip bit-exact,
// be admitted (mode 5) on their target material, never appear on
// clean material, and refuse crafted invalid wrappers.
int first_frame_mode(const std::vector<uint8_t>& encoded) {
    const uint32_t header_len = static_cast<uint32_t>(encoded[20]) |
                                (static_cast<uint32_t>(encoded[21]) << 8) |
                                (static_cast<uint32_t>(encoded[22]) << 16) |
                                (static_cast<uint32_t>(encoded[23]) << 24);
    // Frame record: samples u32, payload_len u32, crc u32, payload.
    return encoded[header_len + 12] >> 5;
}

void test_sparse_pcm() {
    const size_t frames = quick() ? 4096 : 65536;
    // Grid: smooth signal + noise, block-quantized with w varying
    // per 512-block (lossyWAV-style). Must admit mode 5 and shrink
    // well below the clean encode of the same signal.
    AudioBuffer grid = sine_stereo(frames);
    {
        std::mt19937 rng(99);
        std::uniform_int_distribution<int> noise(-3000, 3000);
        for (size_t i = 0; i < frames; ++i)
            for (int c = 0; c < 2; ++c)
                grid.planar[c][i] = clamp_sample(
                    grid.planar[c][i] * 0.7 + noise(rng), 16);
        for (size_t b = 0; b < frames / 512; ++b) {
            const int w = static_cast<int>(b % 7); // 0..6 varying.
            if (w == 0) continue;
            for (size_t i = b * 512; i < (b + 1) * 512; ++i)
                for (int c = 0; c < 2; ++c)
                    grid.planar[c][i] =
                        (grid.planar[c][i] >> w) << w;
        }
    }
    flitzsound::EncodeOptions options;
    options.effort = quick() ? 3 : 5;
    const std::vector<uint8_t> grid_encoded = flitzsound::encode(grid, options);
    CHECK(flitzsound::decode(grid_encoded).planar == grid.planar);
    if (!quick()) CHECK(first_frame_mode(grid_encoded) == 5);
    if (!quick()) CHECK(grid_encoded.size() < frames * 7 / 2); // < 14 bits/sample/channel.

    // Companding: every sample a G.711 level (index-smooth signal).
    for (int law = 0; law < 2; ++law) {
        std::vector<int32_t> levels;
        for (int code = 0; code < 256; ++code) {
            int v;
            if (law == 0) {
                const int u = ~code & 0xFF;
                const int magnitude =
                    ((((u & 0x0F) << 3) + 0x84) << ((u >> 4) & 7)) - 0x84;
                v = (u & 0x80) ? -magnitude : magnitude;
            } else {
                const int u = code ^ 0x55;
                const int exp = (u >> 4) & 7;
                const int mant = u & 0x0F;
                v = exp == 0 ? (mant << 4) + 8
                    : exp == 1 ? (mant << 4) + 0x108
                               : ((mant << 4) + 0x108) << (exp - 1);
                if (u & 0x80) v = -v;
            }
            levels.push_back(v);
        }
        std::sort(levels.begin(), levels.end());
        levels.erase(std::unique(levels.begin(), levels.end()), levels.end());
        AudioBuffer audio = make_audio(8000, 2, 16, frames);
        const int center = static_cast<int>(levels.size()) / 2;
        for (size_t i = 0; i < frames; ++i) {
            const double t = static_cast<double>(i) / 8000.0;
            const int idx = center + static_cast<int>(std::llround(
                100.0 * std::sin(2 * kPi * 440 * t)));
            audio.planar[0][i] = levels[static_cast<size_t>(idx)];
            audio.planar[1][i] = levels[static_cast<size_t>(
                center + static_cast<int>(std::llround(
                    90.0 * std::sin(2 * kPi * 440 * t + 0.3))))];
        }
        const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
        CHECK(flitzsound::decode(encoded).planar == audio.planar);
        if (!quick()) CHECK(first_frame_mode(encoded) == 5);
    }

    // Decimation: repeat2 / repeat4 / zero-stuffed / interp upsampling.
    const AudioBuffer base = sine_stereo(frames / 4);
    for (int mode = 0; mode < 4; ++mode) {
        AudioBuffer audio = make_audio(88200, 2, 16, frames);
        for (size_t i = 0; i < frames; ++i)
            for (int c = 0; c < 2; ++c) {
                int32_t v = 0;
                if (mode == 0) v = base.planar[c][i / 2 % (frames / 4)];
                if (mode == 1) v = base.planar[c][i / 4];
                if (mode == 2) v = (i % 2 == 0) ? base.planar[c][i / 2 % (frames / 4)] : 0;
                audio.planar[c][i] = v;
            }
        if (mode == 3) {
            for (int c = 0; c < 2; ++c) {
                for (size_t j = 0; j < frames / 2; ++j)
                    audio.planar[c][2 * j] = base.planar[c][j % (frames / 4)];
                for (size_t j = 0; j + 1 < frames / 2; ++j)
                    audio.planar[c][2 * j + 1] = static_cast<int32_t>(
                        (static_cast<int64_t>(audio.planar[c][2 * j]) +
                         audio.planar[c][2 * j + 2]) >> 1);
                // Frame-final odd is stored explicitly: arbitrary
                // value, as in globally interpolated material.
                audio.planar[c][frames - 1] = c == 0 ? 12345 : -23456;
            }
        }
        const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
        CHECK(flitzsound::decode(encoded).planar == audio.planar);
        if (!quick()) CHECK(first_frame_mode(encoded) == 5);
    }

    // Scaled companding: G.711 levels stored in a 24-bit
    // container (lanes 4/5) must round-trip and admit mode 5.
    {
        std::vector<int32_t> levels;
        for (int code = 0; code < 256; ++code) {
            const int u = ~code & 0xFF;
            const int magnitude =
                ((((u & 0x0F) << 3) + 0x84) << ((u >> 4) & 7)) - 0x84;
            levels.push_back((u & 0x80) ? -magnitude : magnitude);
        }
        std::sort(levels.begin(), levels.end());
        levels.erase(std::unique(levels.begin(), levels.end()),
                     levels.end());
        AudioBuffer audio = make_audio(8000, 2, 24, frames);
        const int center = static_cast<int>(levels.size()) / 2;
        for (size_t i = 0; i < frames; ++i) {
            const double t = static_cast<double>(i) / 8000.0;
            const int idx = center + static_cast<int>(std::llround(
                100.0 * std::sin(2 * kPi * 440 * t)));
            audio.planar[0][i] = levels[static_cast<size_t>(idx)] << 8;
            audio.planar[1][i] = levels[static_cast<size_t>(
                center + static_cast<int>(std::llround(
                    90.0 * std::sin(2 * kPi * 440 * t + 0.3))))] << 8;
        }
        const std::vector<uint8_t> encoded =
            flitzsound::encode(audio, options);
        CHECK(flitzsound::decode(encoded).planar == audio.planar);
        if (!quick()) CHECK(first_frame_mode(encoded) == 5);
    }

    // Grid256 (lane 6, effort 9): material quantized on a
    // 256-sample block period must round-trip and admit mode 5.
    // Quick (sanitizer) mode skips this archival-effort subcase;
    // the Release suite always runs it.
    if (!quick()) {
        AudioBuffer audio = sine_stereo(8192);
        std::mt19937 rng(31);
        std::uniform_int_distribution<int> noise(-3000, 3000);
        for (size_t i = 0; i < 8192; ++i)
            for (int c = 0; c < 2; ++c)
                audio.planar[c][i] = clamp_sample(
                    audio.planar[c][i] * 0.7 + noise(rng), 16);
        for (size_t b = 0; b < 8192 / 256; ++b) {
            const int w = static_cast<int>(b % 7);
            if (w == 0) continue;
            for (size_t i = b * 256; i < (b + 1) * 256; ++i)
                for (int c = 0; c < 2; ++c)
                    audio.planar[c][i] =
                        (audio.planar[c][i] >> w) << w;
        }
        flitzsound::EncodeOptions opt9;
        opt9.effort = 9;
        const std::vector<uint8_t> encoded =
            flitzsound::encode(audio, opt9);
        CHECK(flitzsound::decode(encoded).planar == audio.planar);
        if (!quick()) CHECK(first_frame_mode(encoded) == 5);
    }

    // Clean control: dense PCM must stay plain (mode 0-4), so its
    // bytes are exactly the pre-lane format's.
    {
        AudioBuffer clean = sine_stereo(frames);
        std::mt19937 rng(7);
        std::uniform_int_distribution<int> noise(-2000, 2000);
        for (size_t i = 0; i < frames; ++i)
            for (int c = 0; c < 2; ++c)
                clean.planar[c][i] = clamp_sample(
                    clean.planar[c][i] * 0.7 + noise(rng), 16);
        const std::vector<uint8_t> encoded = flitzsound::encode(clean, options);
        CHECK(flitzsound::decode(encoded).planar == clean.planar);
        if (!quick()) CHECK(first_frame_mode(encoded) < 5);
    }

    // Crafted invalid wrappers must fail closed.
    {
        const AudioBuffer audio = sine_stereo(8192);
        flitzsound::EncodeOptions opt;
        opt.frame_samples = 8192;
        const std::vector<uint8_t> encoded = flitzsound::encode(audio, opt);
        const uint32_t header_len = static_cast<uint32_t>(encoded[20]) |
                                    (static_cast<uint32_t>(encoded[21]) << 8) |
                                    (static_cast<uint32_t>(encoded[22]) << 16) |
                                    (static_cast<uint32_t>(encoded[23]) << 24);
        auto splice = [&](const std::vector<uint8_t>& payload) {
            std::vector<uint8_t> out(encoded.begin(),
                                     encoded.begin() + header_len);
            auto put32 = [&](uint32_t v) {
                for (int i = 0; i < 4; ++i)
                    out.push_back(static_cast<uint8_t>(v >> (8 * i)));
            };
            put32(8192);
            put32(static_cast<uint32_t>(payload.size()));
            put32(flitzsound::crc32c(payload.data(), payload.size()));
            out.insert(out.end(), payload.begin(), payload.end());
            return out;
        };
        auto payload_of = [](auto fill) {
            flitzsound::BitWriter w;
            fill(w);
            return w.finish();
        };
        // Mode 6, invalid lane, truncated grid parameters, nested
        // mode 5, empty inner payload.
        CHECK_THROWS(flitzsound::decode(splice(payload_of(
            [](flitzsound::BitWriter& w) { w.write_bits(6, 3); }))));
        CHECK_THROWS(flitzsound::decode(splice(payload_of(
            [](flitzsound::BitWriter& w) {
                w.write_bits(5, 3); w.write_bits(7, 3);
            }))));
        CHECK_THROWS(flitzsound::decode(splice(payload_of(
            [](flitzsound::BitWriter& w) {
                w.write_bits(5, 3); w.write_bits(0, 3);
            }))));
        CHECK_THROWS(flitzsound::decode(splice(payload_of(
            [](flitzsound::BitWriter& w) {
                w.write_bits(5, 3); w.write_bits(3, 3); w.write_bits(0, 2);
                w.align_to_byte();
                w.write_bytes({0xA0}); // Inner mode 5: nested wrapper.
            }))));
        CHECK_THROWS(flitzsound::decode(splice(payload_of(
            [](flitzsound::BitWriter& w) {
                w.write_bits(5, 3); w.write_bits(1, 3);
            }))));
        // Scaled companding lane in a 16-bit stream.
        CHECK_THROWS(flitzsound::decode(splice(payload_of(
            [](flitzsound::BitWriter& w) {
                w.write_bits(5, 3); w.write_bits(4, 3);
            }))));
    }
}


// MDL synth program lane (kind 6, docs/FORMAT.md): a sustained
// multi-partial pad with slow amplitude envelopes plus noise must
// round-trip bit-exact at archival effort and actually emit kind-6
// leaves (exact admission by coded size, parameters charged).
void test_synth_program() {
    const size_t frames = quick() ? 16384 : 32768;
    AudioBuffer audio = make_audio(44100, 2, 16, frames);
    std::mt19937 rng(7);
    std::uniform_int_distribution<int> noise(-30, 30);
    const double freqs[2][6] = {{110.0, 220.7, 331.3, 442.9, 554.1, 661.7},
                                {130.8, 261.9, 392.4, 523.5, 654.3, 785.9}};
    for (size_t i = 0; i < frames; ++i) {
        const double t = static_cast<double>(i) / 44100.0;
        for (int c = 0; c < 2; ++c) {
            double v = 0.0;
            for (int k = 0; k < 6; ++k) {
                const double env = 0.55 + 0.45 * std::sin(
                    2 * kPi * (0.13 + 0.07 * k) * t + 1.3 * k + c);
                v += env * (9000.0 / (k + 1)) *
                     std::sin(2 * kPi * freqs[c][k] * t + 0.7 * k);
            }
            audio.planar[c][i] = clamp_sample(v + noise(rng), 16);
        }
    }
    flitzsound::EncodeOptions options;
    options.effort = 8;
    options.frame_samples = static_cast<uint32_t>(frames);
    const std::string path = "synth_program_dump_test.jsonl";
    options.residual_dump_path = path;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    CHECK(flitzsound::decode(encoded).planar == audio.planar);
    std::ifstream in(path);
    CHECK(in.good());
    std::stringstream buffer;
    buffer << in.rdbuf();
    const std::string dump = buffer.str();
    std::remove(path.c_str());
    if (!quick()) CHECK(dump.find("\"predictor_kind\":6") != std::string::npos);
}

void test_bar_template() {
    // Kind 7 bar template (docs/BEAT_GRID.md): a 44100-sample bar
    // repeated with per-repeat gain inside one 262144-sample frame
    // must be found by the lag search, admitted by exact size at
    // effort 8, and round-trip bit-exactly. The residual dump proves
    // a kind-7 leaf was actually chosen, not merely offered.
    const size_t bar = quick() ? 16384 : 44100;
    const size_t frames = quick() ? 65536 : 262144;
    AudioBuffer audio = make_audio(44100, 1, 16, frames);
    std::mt19937 rng(7);
    std::uniform_int_distribution<int> noise(-3000, 3000);
    std::vector<double> pattern(bar);
    for (size_t i = 0; i < bar; ++i) {
        const double t = static_cast<double>(i) / 44100.0;
        const double env = std::exp(-2.0 * std::fmod(t, 0.25));
        pattern[i] = 9000 * env * std::sin(2 * kPi * 220.0 * t) +
                     5000 * env * std::sin(2 * kPi * 554.37 * t) +
                     noise(rng);
    }
    const double gains[] = {1.0, 0.92, 1.05, 0.97, 1.0, 0.9};
    for (size_t i = 0; i < frames; ++i)
        audio.planar[0][i] =
            clamp_sample(pattern[i % bar] * gains[(i / bar) % 6], 16);
    flitzsound::EncodeOptions options;
    options.effort = 8;
    options.frame_samples = static_cast<uint32_t>(frames);
    const std::string path = "bar_template_dump_test.jsonl";
    options.residual_dump_path = path;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    CHECK(flitzsound::decode(encoded).planar == audio.planar);
    std::ifstream in(path);
    CHECK(in.good());
    std::stringstream buffer;
    buffer << in.rdbuf();
    const std::string dump = buffer.str();
    std::remove(path.c_str());
    if (!quick()) CHECK(dump.find("\"predictor_kind\":7") != std::string::npos);
    // Repeated bars must compress far below the PCM size.
    if (!quick()) CHECK(encoded.size() < frames * 2 * 0.45);
}

void test_section_template() {
    // B12 section template (docs/FORMAT.md "Section history"): a
    // 65536-sample section repeated two frames later (lag 131072,
    // beyond the 65536-sample frame) with a gain change and an added
    // layer must be found by the section graph, admitted by exact
    // size at effort 8, set the must-understand flag, and round-trip
    // through full, range and streaming decode. The residual dump
    // proves a kind-7 leaf at the section lag was chosen.
    const size_t section = quick() ? 16384 : 65536;
    const size_t frames = 4 * section;
    AudioBuffer audio = make_audio(44100, 1, 16, frames);
    auto fill = [&](size_t start, double f1, double f2, int seed,
                    double gain) {
        std::mt19937 rng(static_cast<unsigned>(seed));
        std::uniform_int_distribution<int> noise(-2500, 2500);
        for (size_t i = 0; i < section; ++i) {
            const double t = static_cast<double>(i) / 44100.0;
            const double env = 0.6 + 0.4 * std::sin(2 * kPi * 0.7 * t);
            const double v =
                gain * env *
                    (9000 * std::sin(2 * kPi * f1 * t) +
                     5000 * std::sin(2 * kPi * f2 * t + 0.7)) +
                noise(rng);
            audio.planar[0][start + i] = clamp_sample(v, 16);
        }
    };
    fill(0, 196.0, 392.7, 11, 1.0);            // Intro.
    fill(section, 220.0, 554.37, 7, 1.0);      // Section.
    fill(2 * section, 164.8, 329.9, 23, 1.0);  // Bridge.
    // Section repeat: same waveform at 0.95 gain plus a quiet added
    // layer (the edit), so the correction residual is small but
    // nonzero and the gain is not exactly 1.
    for (size_t i = 0; i < section; ++i) {
        const double t = static_cast<double>(i) / 44100.0;
        const double added = 700 * std::sin(2 * kPi * 880.0 * t);
        audio.planar[0][3 * section + i] = clamp_sample(
            audio.planar[0][section + i] * 0.95 + added, 16);
    }
    flitzsound::EncodeOptions options;
    options.effort = 8;
    options.frame_samples = static_cast<uint32_t>(section);
    const std::string path = "section_template_dump_test.jsonl";
    options.residual_dump_path = path;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    if (!quick()) CHECK(flitzsound::probe(encoded).section_history);
    CHECK(flitzsound::decode(encoded).planar == audio.planar);
    // Range decode into the repeated section (decode-forward).
    const AudioBuffer range =
        flitzsound::decode_range(encoded, 3 * section + 1000, 5000);
    for (size_t i = 0; i < 5000; ++i)
        CHECK(range.planar[0][i] ==
              audio.planar[0][3 * section + 1000 + i]);
    // Streaming decode in odd-sized chunks.
    {
        flitzsound::StreamDecoder decoder;
        std::vector<int32_t> streamed;
        for (size_t pos = 0; pos < encoded.size(); pos += 997) {
            const size_t chunk =
                std::min<size_t>(997, encoded.size() - pos);
            for (const AudioBuffer& frame :
                 decoder.feed(encoded.data() + pos, chunk))
                streamed.insert(streamed.end(), frame.planar[0].begin(),
                                frame.planar[0].end());
        }
        decoder.finish();
        CHECK(streamed == audio.planar[0]);
    }
    std::ifstream in(path);
    CHECK(in.good());
    std::stringstream buffer;
    buffer << in.rdbuf();
    const std::string dump = buffer.str();
    std::remove(path.c_str());
    if (!quick()) CHECK(dump.find("\"predictor_kind\":7") != std::string::npos);
    if (!quick()) CHECK(dump.find(quick() ? "\"pitch_lag\":32768" : "\"pitch_lag\":131072") != std::string::npos);
    // Clearing the flag must fail closed (the section leaf's
    // frame-relative warm-up reading cannot reproduce the PCM, and
    // the hash catches it); setting an unknown flag bit is refused
    // at the header.
    if (!quick()) {
        std::vector<uint8_t> bad = encoded;
        bad[12] = 0;
        CHECK_THROWS(flitzsound::decode(bad));
        bad = encoded;
        bad[12] = 2;
        CHECK_THROWS(flitzsound::decode(bad));
        CHECK_THROWS(flitzsound::probe(bad));
    }
    // Effort 7 never sets the flag (section search is archival).
    options.effort = 7;
    options.residual_dump_path.clear();
    const std::vector<uint8_t> plain = flitzsound::encode(audio, options);
    CHECK(!flitzsound::probe(plain).section_history);
    CHECK(flitzsound::decode(plain).planar == audio.planar);
    // The section file must be materially smaller than effort 7's
    // frame-local coding of the repeat (exact admission already
    // guarantees it beats the effort-8 stack without the leaf).
    if (!quick()) CHECK(encoded.size() < plain.size());
}

void test_section_measure() {
    // measure_section_history must reproduce the exact complete-file
    // sizes of encode() with and without section history, and the
    // candidate-frames-only delta must equal the full delta (frames
    // without a gated candidate encode byte-identically either way).
    // Stereo, so the cross-residual memo path is exercised; the last
    // section is a near-repeat of the first, so the section lane
    // must actually win somewhere (non-trivial delta).
    const size_t section = quick() ? 32768 : 65536;
    const size_t sections = quick() ? 2 : 3;
    const size_t frames = sections * section;
    AudioBuffer audio = make_audio(44100, 2, 16, frames);
    auto fill = [&](size_t start, double f1, double f2, int seed) {
        std::mt19937 rng(static_cast<unsigned>(seed));
        std::uniform_int_distribution<int> noise(-2500, 2500);
        for (size_t i = 0; i < section; ++i) {
            const double t = static_cast<double>(i) / 44100.0;
            const double env = 0.6 + 0.4 * std::sin(2 * kPi * 0.7 * t);
            audio.planar[0][start + i] = clamp_sample(
                env * (9000 * std::sin(2 * kPi * f1 * t) +
                       5000 * std::sin(2 * kPi * f2 * t + 0.7)) +
                    noise(rng),
                16);
            audio.planar[1][start + i] = clamp_sample(
                env * (7000 * std::sin(2 * kPi * f1 * t + 0.3) +
                       6000 * std::sin(2 * kPi * f2 * 0.5 * t)) +
                    noise(rng),
                16);
        }
    };
    fill(0, 220.0, 554.37, 7);
    if (sections == 3) fill(section, 164.8, 329.9, 23);
    for (size_t c = 0; c < 2; ++c)
        for (size_t i = 0; i < section; ++i) {
            const double t = static_cast<double>(i) / 44100.0;
            audio.planar[c][(sections - 1) * section + i] =
                clamp_sample(audio.planar[c][i] * 0.95 +
                                 700 * std::sin(2 * kPi * 880.0 * t),
                             16);
        }
    flitzsound::EncodeOptions options;
    options.effort = 8;
    options.frame_samples = static_cast<uint32_t>(section);
    // Quick mode skips both complete-file encodes (the wave-6
    // swap/inherit trials on top of mode-3 mlp trials at effort 8
    // pushed this shard past the sanitizer step timeout on
    // 2026-12-20, and the measure instrument now replicates the
    // full file search, lanes included); the measure delta below
    // still proves the section lane wins, and full mode keeps the
    // exact complete-file size equality.
    std::vector<uint8_t> with_section;
    std::vector<uint8_t> without_section;
    if (!quick()) {
        with_section = flitzsound::encode(audio, options);
        options.section_history = false;
        without_section = flitzsound::encode(audio, options);
        CHECK(with_section.size() < without_section.size());
        CHECK(flitzsound::probe(with_section).section_history);
    }

    flitzsound::SectionHistoryMeasureOptions measure_options;
    measure_options.effort = 8;
    measure_options.frame_samples = static_cast<uint32_t>(section);
    measure_options.candidate_frames_only = true;
    measure_options.threads = 4;
    const auto candidate_only =
        flitzsound::measure_section_history(audio, measure_options);
    int64_t delta = 0;
    bool any_used = false;
    bool any_candidate = false;
    for (const auto& frame : candidate_only.frames) {
        if (!frame.encoded) {
            CHECK(!frame.has_gated_candidate);
            continue;
        }
        any_candidate = true;
        delta += static_cast<int64_t>(frame.payload_bytes_with_section) -
                 static_cast<int64_t>(
                     frame.payload_bytes_without_section);
        any_used = any_used || frame.used_section_history;
    }
    CHECK(any_candidate);
    if (quick()) {
        CHECK(delta < 0);
    } else {
        CHECK(delta == static_cast<int64_t>(with_section.size()) -
                           static_cast<int64_t>(without_section.size()));
    }
    CHECK(any_used);

    // Graph-only: candidate accounting without encoding.
    measure_options.graph_only = true;
    const auto graph =
        flitzsound::measure_section_history(audio, measure_options);
    CHECK(graph.gated_blocks > 0);
    CHECK(graph.total_blocks == frames / 32768);
    for (const auto& frame : graph.frames) CHECK(!frame.encoded);
    measure_options.graph_only = false;

    if (!quick()) {
        measure_options.candidate_frames_only = false;
        const auto full =
            flitzsound::measure_section_history(audio, measure_options);
        uint64_t total_with = full.header_bytes;
        uint64_t total_without = full.header_bytes;
        for (const auto& frame : full.frames) {
            CHECK(frame.encoded);
            if (!frame.has_gated_candidate)
                CHECK(frame.payload_bytes_with_section ==
                      frame.payload_bytes_without_section);
            total_with += 12 + frame.payload_bytes_with_section;
            total_without += 12 + frame.payload_bytes_without_section;
        }
        CHECK(total_with == with_section.size());
        CHECK(total_without == without_section.size());
    }
}

void test_wav() {
    for (int bits : {8, 16, 24, 32}) {
        AudioBuffer audio = sine_stereo(12345, bits);
        const std::vector<uint8_t> wav = flitzsound::write_wav(audio);
        const AudioBuffer back = flitzsound::read_wav(wav);
        CHECK(back.planar == audio.planar);
        CHECK(back.bits_per_sample == bits);
    }
    CHECK_THROWS(flitzsound::read_wav(std::vector<uint8_t>(100, 0)));
}

void test_gain_trend() {
    // Gain-trend refits (docs/CODEC.md "Gain-trend coefficient
    // refits"): a tonal signal with a strong amplitude trend (decay
    // then crescendo) exercises the exponentially weighted refit
    // candidates at effort >= 6. Encoder-only lane -- the stream is
    // ordinary coefficients -- so the contract is bit-exact
    // round-trip plus sane compression.
    AudioBuffer audio =
        make_audio(44100, 2, 16, quick() ? 32768 : 65536);
    for (size_t i = 0; i < audio.frames(); ++i) {
        const double t = static_cast<double>(i) / 44100.0;
        const double frac =
            static_cast<double>(i) / static_cast<double>(audio.frames());
        const double env = frac < 0.5 ? std::exp(-4.0 * frac)
                                      : std::exp(-2.0 + 4.0 * (frac - 0.5));
        const double v = 12000.0 * env *
                         (std::sin(2 * kPi * 440 * t) +
                          0.5 * std::sin(2 * kPi * 1108 * t + 0.3));
        audio.planar[0][i] = clamp_sample(v, 16);
        audio.planar[1][i] = clamp_sample(0.8 * v, 16);
    }
    for (int effort : {6, 8}) {
        flitzsound::EncodeOptions options;
        options.effort = effort;
        const std::vector<uint8_t> encoded =
            flitzsound::encode(audio, options);
        CHECK(flitzsound::decode(encoded).planar == audio.planar);
        CHECK(encoded.size() < audio.frames()); // < 4 bits/sample/ch.
    }
    // Regression (CI sanitizers round_trips, 2026-12-19): this
    // 8192-frame two-tone stereo music fixture at effort 9 lets
    // DDS step a kind-5 cross-channel incumbent below order 7,
    // and the gain-trend refit then read reference history from
    // before joint_ols_double's prefix window
    // (heap-buffer-overflow). Same size in quick mode -- 8192 is
    // the smallest segment the gain-trend lane engages on, and
    // the exact shape that crashed. Bit-exact round-trip is the
    // contract; ASan/UBSan in CI is the detector.
    round_trip(sine_stereo(8192), 9);
}


void test_mode3() {
    // Method-3 mode 3 (probability bundle at effort >= 5, mlp48
    // at effort >= 8; docs/FORMAT.md "Method 3 mode 3"): exact
    // per-leaf admission against every other method, so the
    // contract is bit-exact round-trip on stereo (cross
    // information present), mono and multichannel (absent), plus
    // corruption refusal. Which submode wins a leaf is an
    // encoder measurement, not asserted here; conformance
    // vectors pin both submodes against tools/pydecoder.py.
    const size_t frames = quick() ? 8192 : 16384;
    AudioBuffer audio = make_audio(44100, 2, 16, frames);
    std::mt19937 rng(20261219);
    std::uniform_int_distribution<int> noise(-1500, 1500);
    for (size_t i = 0; i < frames; ++i) {
        const double t = static_cast<double>(i) / 44100.0;
        const double env = 0.6 + 0.4 * std::sin(2 * kPi * 0.7 * t);
        const double v = env * (9000.0 * std::sin(2 * kPi * 330 * t) +
                                4000.0 * std::sin(2 * kPi * 990 * t + 0.2));
        audio.planar[0][i] = clamp_sample(v + noise(rng), 16);
        audio.planar[1][i] = clamp_sample(0.85 * v + noise(rng), 16);
    }
    for (int effort : {5, 8}) {
        flitzsound::EncodeOptions options;
        options.effort = effort;
        const std::vector<uint8_t> encoded =
            flitzsound::encode(audio, options);
        CHECK(flitzsound::decode(encoded).planar == audio.planar);
        CHECK(encoded.size() < audio.frames() * 4);
        std::vector<uint8_t> corrupted = encoded;
        corrupted[corrupted.size() / 2] ^= 0xFF;
        CHECK_THROWS(flitzsound::decode(corrupted));
    }
    AudioBuffer mono = make_audio(48000, 1, 24, frames);
    for (size_t i = 0; i < frames; ++i) {
        const double t = static_cast<double>(i) / 48000.0;
        mono.planar[0][i] = clamp_sample(
            2000000.0 * std::sin(2 * kPi * 440 * t) + noise(rng) * 64, 24);
    }
    round_trip(mono, 5);
    round_trip(mono, 8);
    AudioBuffer multi = make_audio(48000, 4, 16, frames);
    for (size_t c = 0; c < 4; ++c)
        for (size_t i = 0; i < frames; ++i)
            multi.planar[c][i] = clamp_sample(
                8000.0 * std::sin(2 * kPi * (220 + 110 * c) *
                                  static_cast<double>(i) / 48000.0) +
                    noise(rng),
                16);
    round_trip(multi, 5);
    round_trip(multi, 8);
}

void test_bundled_c45_c8() {
    // Bundled C4/C5 entropy lane (method 3 max-plane-63 escape,
    // effort >= 5) and C8 DP segmentation frame (mode 6,
    // effort >= 8): exact-admission lanes, so the contract is
    // bit-exact round-trip, the dump proves a bundled leaf was
    // actually chosen on impulse-rich correlated stereo, and
    // crafted invalid bundled/mode-6 forms fail closed.
    const size_t frames = quick() ? 32768 : 65536;
    AudioBuffer audio = make_audio(44100, 2, 16, frames);
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> noise(-900, 900);
    for (size_t i = 0; i < frames; ++i) {
        const double t = static_cast<double>(i) / 44100.0;
        double v = 7000.0 * std::sin(2 * kPi * 330 * t) +
                   3500.0 * std::sin(2 * kPi * 1244 * t + 0.4) +
                   noise(rng);
        if (i % 997 == 0) v += (i / 997) % 2 ? 14000.0 : -14000.0;
        audio.planar[0][i] = clamp_sample(v, 16);
        audio.planar[1][i] = clamp_sample(0.72 * v + noise(rng) * 0.3, 16);
    }
    flitzsound::EncodeOptions options;
    options.effort = 5;
    const std::string path = "bundled_dump_test.jsonl";
    options.residual_dump_path = path;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    CHECK(flitzsound::decode(encoded).planar == audio.planar);
    {
        std::ifstream in(path);
        CHECK(in.good());
        std::stringstream buffer;
        buffer << in.rdbuf();
        const std::string dump = buffer.str();
        std::remove(path.c_str());
        if (!quick())
            CHECK(dump.find("\"entropy_mode\":4") != std::string::npos);
    }
    // Crafted invalid forms, spliced onto a valid header.
    AudioBuffer small = sine_stereo(8192);
    flitzsound::EncodeOptions small_options;
    small_options.frame_samples = 8192;
    const std::vector<uint8_t> base =
        flitzsound::encode(small, small_options);
    const uint32_t header_len = static_cast<uint32_t>(base[20]) |
                                (static_cast<uint32_t>(base[21]) << 8) |
                                (static_cast<uint32_t>(base[22]) << 16) |
                                (static_cast<uint32_t>(base[23]) << 24);
    auto splice = [&](const std::vector<uint8_t>& payload, uint32_t samples) {
        std::vector<uint8_t> out(base.begin(), base.begin() + header_len);
        auto put32 = [&](uint32_t v) {
            for (int i = 0; i < 4; ++i)
                out.push_back(static_cast<uint8_t>(v >> (8 * i)));
        };
        put32(samples);
        put32(static_cast<uint32_t>(payload.size()));
        put32(flitzsound::crc32c(payload.data(), payload.size()));
        out.insert(out.end(), payload.begin(), payload.end());
        return out;
    };
    auto leaf_with_entropy = [&](auto&& write_entropy) {
        flitzsound::BitWriter w;
        w.write_bits(0, 3); // independent channels
        w.write_bits(0, 5); // wasted bits
        w.write_bit(0);     // leaf
        w.write_bits(3, 3); // LPC
        w.write_bits(1, 6); // order 1
        w.write_bits(12, 5);
        w.write_se(0);
        w.write_bit(0); // no NLMS
        write_entropy(w);
        return w.finish();
    };
    // Bundled escape with neither C4 nor C5: refused.
    CHECK_THROWS(flitzsound::decode(splice(
        leaf_with_entropy([](flitzsound::BitWriter& w) {
            w.write_bits(3, 2);
            w.write_bits(63, 6); // bundled escape
            w.write_bits(0, 6);  // actual max plane
            w.write_bit(0);
            w.write_bit(0);
            w.write_bit(0);
            w.write_ue(0);
        }),
        1024)));
    // Bundled escape has_c5 in stream 0 (no retained partner): refused.
    CHECK_THROWS(flitzsound::decode(splice(
        leaf_with_entropy([](flitzsound::BitWriter& w) {
            w.write_bits(3, 2);
            w.write_bits(63, 6); // bundled escape
            w.write_bits(0, 6);  // actual max plane
            w.write_bit(1);
            w.write_bit(0);
            w.write_bit(0);
            w.write_bits(128, 8);
            w.write_ue(0);
        }),
        1024)));
    // Bundled escape C4 outlier position outside the residual count: refused.
    CHECK_THROWS(flitzsound::decode(splice(
        leaf_with_entropy([](flitzsound::BitWriter& w) {
            w.write_bits(3, 2);
            w.write_bits(63, 6); // bundled escape
            w.write_bits(0, 6);  // actual max plane
            w.write_bit(0);
            w.write_bit(1);
            w.write_bit(0);
            w.write_ue(10);   // threshold
            w.write_ue(1);    // one outlier
            w.write_bits(0, 5); // gap k
            for (int i = 0; i < 5000; ++i) w.write_bit(0);
            w.write_bit(1);   // gap 5000 > count
        }),
        1024)));
    // Mode 6 intervals overrunning the frame: refused.
    {
        flitzsound::BitWriter w;
        w.write_bits(6, 3);
        w.write_bits(0, 3); // inner independent
        w.write_bits(0, 5); // wasted
        w.write_ue(0);      // one interval
        w.write_ue(2047);   // length 2048 > 1024 samples
        CHECK_THROWS(flitzsound::decode(splice(w.finish(), 1024)));
    }
    // Mode 6 intervals not tiling the frame: refused.
    {
        flitzsound::BitWriter w;
        w.write_bits(6, 3);
        w.write_bits(0, 3);
        w.write_bits(0, 5);
        w.write_ue(0);
        w.write_ue(511); // length 512 of 1024
        w.write_bit(0);
        w.write_bits(0, 3); // constant leaf
        w.write_signed(0, 16);
        w.write_bits(0, 5);
        w.write_ue(0);
        w.write_ue(511);
        w.write_bit(0);
        w.write_bits(0, 3);
        w.write_signed(0, 16);
        CHECK_THROWS(flitzsound::decode(splice(w.finish(), 1024)));
    }
    // C8 DP trial at effort 8 on a nonstationary frame at the DP
    // gate size: bit-exact round-trip (mode 6 admitted only when
    // strictly smaller; the crop measurement in docs/CODEC.md is
    // where the win is proven, this pins the code path).
    if (!quick()) {
        AudioBuffer dp_audio = make_audio(44100, 1, 16, 131072);
        std::mt19937 dp_rng(7);
        std::uniform_int_distribution<int> dp_noise(-2500, 2500);
        for (size_t i = 0; i < dp_audio.frames(); ++i) {
            const double t = static_cast<double>(i) / 44100.0;
            const double freq = i < 40960 ? 220.0
                                : i < 90112 ? 554.37
                                            : 164.8;
            const double env = 0.6 + 0.4 * std::sin(2 * kPi * 0.7 * t);
            dp_audio.planar[0][i] = clamp_sample(
                env * (9000 * std::sin(2 * kPi * freq * t) +
                       5000 * std::sin(2 * kPi * freq * 2.01 * t + 0.7)) +
                    dp_noise(dp_rng),
                16);
        }
        flitzsound::EncodeOptions dp_options;
        dp_options.effort = 8;
        dp_options.frame_samples = 131072;
        const std::vector<uint8_t> dp_encoded =
            flitzsound::encode(dp_audio, dp_options);
        CHECK(flitzsound::decode(dp_encoded).planar == dp_audio.planar);
    }
}

void test_swap_inherit() {
    // Wave-6 C5 swap-order frame (mode 7) and C12 coefficient
    // inheritance (kind 3 order-0 escape, form 0): exact-admission
    // lanes; contract is bit-exact round-trip plus crafted valid
    // forms decoding as specified and invalid forms failing closed.
    const size_t frames = quick() ? 32768 : 65536;
    AudioBuffer audio = make_audio(44100, 2, 16, frames);
    std::mt19937 rng(1234);
    std::uniform_int_distribution<int> noise(-1500, 1500);
    for (size_t i = 0; i < frames; ++i) {
        const double t = static_cast<double>(i) / 44100.0;
        const double clean = 9000.0 * std::sin(2 * kPi * 440 * t) +
                             4000.0 * std::sin(2 * kPi * 1320 * t + 0.3);
        // Right channel cleaner than left: swap order may win.
        audio.planar[1][i] = clamp_sample(clean, 16);
        audio.planar[0][i] = clamp_sample(0.85 * clean + noise(rng), 16);
    }
    flitzsound::EncodeOptions options;
    options.effort = 5;
    const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
    CHECK(flitzsound::decode(encoded).planar == audio.planar);

    // Crafted payloads are spliced onto a header whose PCM hash
    // matches the payload's expected output, so valid forms pass
    // the container hash check and invalid forms fail in the frame
    // decoder itself.
    flitzsound::EncodeOptions small_options;
    small_options.frame_samples = 1024;
    auto splice = [&](const AudioBuffer& expected,
                      const std::vector<uint8_t>& payload,
                      uint32_t samples) {
        const std::vector<uint8_t> base =
            flitzsound::encode(expected, small_options);
        const uint32_t header_len = static_cast<uint32_t>(base[20]) |
                                    (static_cast<uint32_t>(base[21]) << 8) |
                                    (static_cast<uint32_t>(base[22]) << 16) |
                                    (static_cast<uint32_t>(base[23]) << 24);
        std::vector<uint8_t> out(base.begin(), base.begin() + header_len);
        auto put32 = [&](uint32_t v) {
            for (int i = 0; i < 4; ++i)
                out.push_back(static_cast<uint8_t>(v >> (8 * i)));
        };
        put32(samples);
        put32(static_cast<uint32_t>(payload.size()));
        put32(flitzsound::crc32c(payload.data(), payload.size()));
        out.insert(out.end(), payload.begin(), payload.end());
        return out;
    };
    // Valid mode 7: stream 1 (constant 7) decodes first, then
    // stream 0 (constant 9).
    {
        flitzsound::BitWriter w;
        w.write_bits(7, 3); // swapped frame
        w.write_bits(0, 3); // inner independent
        w.write_bits(0, 5); // wasted, stream 1
        w.write_bit(0);
        w.write_bits(0, 3); // constant
        w.write_signed(7, 16);
        w.write_bits(0, 5); // wasted, stream 0
        w.write_bit(0);
        w.write_bits(0, 3);
        w.write_signed(9, 16);
        AudioBuffer expected = make_audio(44100, 2, 16, 1024);
        for (size_t i = 0; i < 1024; ++i) {
            expected.planar[0][i] = 9;
            expected.planar[1][i] = 7;
        }
        const AudioBuffer decoded =
            flitzsound::decode(splice(expected, w.finish(), 1024));
        CHECK(decoded.planar == expected.planar);
        CHECK(decoded.planar[1][0] == 7);
        CHECK(decoded.planar[0][1023] == 9);
        CHECK(decoded.planar[1][1023] == 7);
    }
    // Mode 7 with invalid inner modes: refused.
    for (uint64_t inner : {5ull, 6ull, 7ull}) {
        flitzsound::BitWriter w;
        w.write_bits(7, 3);
        w.write_bits(inner, 3);
        CHECK_THROWS(flitzsound::decode(
            splice(sine_stereo(1024), w.finish(), 1024)));
    }
    // Valid inheritance: split stream 0; left leaf LPC order 1
    // coeff 0, right leaf inherits it. Stream 1 constant 0.
    {
        flitzsound::BitWriter w;
        w.write_bits(0, 3); // independent
        w.write_bits(0, 5); // wasted stream 0
        w.write_bit(1);     // split 1024 -> 512 + 512
        w.write_bit(0);     // left leaf
        w.write_bits(3, 3); // LPC
        w.write_bits(1, 6); // order 1
        w.write_bits(12, 5);
        w.write_se(0);
        w.write_bit(0); // no NLMS
        w.write_signed(100, 16); // warm-up
        w.write_bits(0, 2);      // Rice
        w.write_bits(0, 5);      // k = 0
        for (int i = 0; i < 511; ++i) w.write_bit(1); // residual 0
        w.write_bit(0);          // right leaf
        w.write_bits(3, 3);      // LPC
        w.write_bits(0, 6);      // order-0 escape
        w.write_bits(0, 2);      // form 0: inherit
        w.write_bit(0);          // no NLMS
        w.write_bits(0, 2);      // Rice
        w.write_bits(0, 5);
        for (int i = 0; i < 512; ++i) w.write_bit(1);
        w.write_bits(0, 5); // wasted stream 1
        w.write_bit(0);
        w.write_bits(0, 3); // constant
        w.write_signed(0, 16);
        AudioBuffer expected = make_audio(44100, 2, 16, 1024);
        expected.planar[0][0] = 100;
        const AudioBuffer decoded =
            flitzsound::decode(splice(expected, w.finish(), 1024));
        CHECK(decoded.planar == expected.planar);
        CHECK(decoded.planar[0][0] == 100);
        CHECK(decoded.planar[0][1] == 0);
        CHECK(decoded.planar[0][1023] == 0);
        CHECK(decoded.planar[1][0] == 0);
    }
    // Inheritance with no predecessor, and reserved forms: refused.
    for (uint64_t form : {0ull, 1ull, 2ull, 3ull}) {
        flitzsound::BitWriter w;
        w.write_bits(0, 3);
        w.write_bits(0, 5);
        w.write_bit(0);
        w.write_bits(3, 3);
        w.write_bits(0, 6);
        w.write_bits(form, 2);
        CHECK_THROWS(flitzsound::decode(
            splice(sine_stereo(1024), w.finish(), 1024)));
    }
}

} // namespace

int main(int argc, char** argv) {
    // Optional shard filter: run only the named groups (used by the
    // sanitizers CI matrix so ASan/UBSan coverage of the full suite
    // runs in parallel instead of timing out serially at -O0).
    // No arguments = full suite (ctest default, unchanged).
    const struct { const char* name; void (*fn)(); } groups[] = {
        {"hashes", test_hashes}, {"bit_io", test_bit_io},
        {"range_coder", test_range_coder}, {"round_trips", [] { test_round_trips(0); }},
        {"tags", test_tags_and_corruption}, {"decode_range", test_decode_range},
        {"stream_decoder", test_stream_decoder},
        {"stream_encoder", test_stream_encoder}, {"auto_frame", test_auto_frame},
        {"long_frame", test_long_frame_gate_depth},
        {"epoch", [] { test_epoch_trial(0); }}, {"picture", test_picture},
        {"residual_dump", test_residual_dump},
        {"checkpoint", test_checkpoint},
        {"strictness", test_format_strictness},
        {"table_version", test_table_version},
        {"hardening", test_format_hardening},
        {"crafted", test_crafted_frames}, {"sparse", test_sparse_pcm},
        {"synth", test_synth_program}, {"bar", test_bar_template},
        {"section", test_section_template},
        {"section_measure", test_section_measure},
        {"gain_trend", test_gain_trend},
        {"mode3", test_mode3},
        {"bundled", test_bundled_c45_c8},
        {"swap_inherit", test_swap_inherit},
        {"wav", test_wav},
        // Sub-shards of the two heavy groups (core-linux CI only;
        // never run by the default no-argument suite, which runs
        // the whole groups above exactly once).
        {"round_trips:1", [] { test_round_trips(1); }},
        {"round_trips:2", [] { test_round_trips(2); }},
        {"round_trips:3", [] { test_round_trips(3); }},
        {"round_trips:4", [] { test_round_trips(4); }},
        {"round_trips:5", [] { test_round_trips(5); }},
        {"round_trips:6", [] { test_round_trips(6); }},
        {"epoch:1", [] { test_epoch_trial(1); }},
        {"epoch:2", [] { test_epoch_trial(2); }},
        {"epoch:3", [] { test_epoch_trial(3); }},
        {"epoch:4", [] { test_epoch_trial(4); }},
    };
    if (argc == 2 && std::strcmp(argv[1], "--list-groups") == 0) {
        for (const auto& g : groups) std::puts(g.name);
        return 0;
    }
    // Validate the entire requested shard before executing any test.
    for (int i = 1; i < argc; ++i) {
        bool known = false;
        for (const auto& g : groups)
            if (std::strcmp(argv[i], g.name) == 0) known = true;
        for (int j = 1; j < i; ++j)
            if (std::strcmp(argv[i], argv[j]) == 0) known = false;
        if (!known) {
            std::fprintf(stderr, "unknown/duplicate test group: %s\n", argv[i]);
            return 2;
        }
    }
    int ran = 0;
    for (const auto& g : groups) {
        bool wanted = argc < 2 && std::strchr(g.name, ':') == nullptr;
        for (int i = 1; i < argc; ++i)
            if (std::strcmp(argv[i], g.name) == 0) wanted = true;
        if (!wanted) continue;
        std::printf("[shard] %s\n", g.name);
        std::fflush(stdout);
        g.fn();
        ++ran;
    }
    if (ran == 0) { std::fprintf(stderr, "no matching test group\n"); return 2; }
    std::printf("all %d checks passed (%d groups)\n", g_checks, ran);
    return 0;
}
