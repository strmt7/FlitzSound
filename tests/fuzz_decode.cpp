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
    return 0;
}

#ifndef FS_FUZZ_LIBFUZZER
int main(int argc, char** argv) {
    const int iterations = argc > 1 ? std::atoi(argv[1]) : 2000;
    // Seed: a real encoded file with tags, two channels, several frames.
    flitzsound::AudioBuffer audio;
    audio.sample_rate = 44100;
    audio.channels = 2;
    audio.bits_per_sample = 16;
    audio.planar.assign(2, std::vector<int32_t>(50000));
    std::mt19937 rng(12345);
    for (size_t n = 0; n < 50000; ++n) {
        audio.planar[0][n] = static_cast<int32_t>(rng() % 20001) - 10000;
        audio.planar[1][n] = audio.planar[0][n] / 2;
    }
    flitzsound::EncodeOptions options;
    options.effort = 3;
    options.frame_samples = 8192;
    options.tags = {{"TITLE", "fuzz seed"}, {"ARTIST", "FlitzSound"}};
    const std::vector<uint8_t> seed = flitzsound::encode(audio, options);

    for (int i = 0; i < iterations; ++i) {
        std::vector<uint8_t> mutated = seed;
        const int mutations = 1 + static_cast<int>(rng() % 8);
        for (int m = 0; m < mutations; ++m) {
            switch (rng() % 3) {
                case 0:
                    mutated[rng() % mutated.size()] =
                        static_cast<uint8_t>(rng() % 256);
                    break;
                case 1:
                    mutated.resize(rng() % (mutated.size() + 1));
                    if (mutated.empty()) mutated.push_back(0);
                    break;
                default: {
                    const size_t pos = rng() % mutated.size();
                    mutated.insert(mutated.begin() + static_cast<std::ptrdiff_t>(pos),
                                   static_cast<uint8_t>(rng() % 256));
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
    std::printf("fuzz smoke: %d iterations, no crash\n", iterations);
    return 0;
}
#endif
