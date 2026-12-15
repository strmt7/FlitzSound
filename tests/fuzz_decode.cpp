// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Fuzz target for the decoder/parser surface. With libFuzzer:
//   clang++ -fsanitize=fuzzer,address,undefined tests/fuzz_decode.cpp ...
// Without it, builds a standalone deterministic mutation runner used in
// CI: it encodes a seed file, applies seeded byte mutations/truncations,
// and requires every input to either decode or throw — never crash,
// never read out of bounds (sanitizers enforce this in the CI job).
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

#include "flitzsound/codec.hpp"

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
int main(int argc, char** argv) {
    const int iterations = argc > 1 ? std::atoi(argv[1]) : 2000;
    const uint32_t seed_value =
        argc > 2 ? static_cast<uint32_t>(std::strtoul(argv[2], nullptr, 10))
                 : 12345u;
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
    std::printf("fuzz smoke: %d iterations (seed %u), no crash\n",
                iterations, seed_value);
    return 0;
}
#endif
