// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// flitzsound CLI: encode WAV -> .fls, decode back, inspect, verify.
// Encoding always verifies by decoding the produced file and comparing PCM
// bit-exactly before writing output (the Flitz family readback rule); the
// output file is written only after verification succeeds.
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "flitzsound/codec.hpp"
#include "flitzsound/wav.hpp"
#ifdef FLITZSOUND_HAVE_GPU
#include "flitzsound/gpu_encoder.hpp"
#include "flitzsound/gpu_search.hpp"
#endif

namespace {

std::vector<uint8_t> read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open " + path);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(in),
                                std::istreambuf_iterator<char>());
}

void write_file(const std::string& path, const std::vector<uint8_t>& data) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("cannot write " + path);
    out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    if (!out) throw std::runtime_error("write failed for " + path);
}

void usage() {
    std::cerr
        << "FlitzSound - completely lossless sound compression\n"
        << "Usage:\n"
        << "  flitzsound encode [--effort 0..10] [--frame-samples N] [--tag NAME=value]... [--picture <cover.jpg|png|webp>] [--dump-residuals <dump.jsonl>] [--gpu] [--no-section-history] [--try-echo] [--try-phase4] [--checkpoint-dir <dir> [--checkpoint-limit-frames N] [--checkpoint-limit-trials N]] <in.wav> <out.fls>\n"
        << "    --try-echo / --try-phase4: D7/D4 exact-trial lane gates\n"
        << "    (docs/D7D4_CHECKLIST.md); lane code not landed yet, so output\n"
        << "    is unchanged today, but the flags bind into any checkpoint\n"
        << "    manifest so gate arms never share checkpoint payloads;\n"
        << "    --checkpoint-dir: persist per-frame payloads under <dir> and resume\n"
        << "    missing frames on a later identical run (byte-identical output);\n"
        << "    --checkpoint-limit-frames N encodes at most N new frames, then\n"
        << "    exits 3 with the checkpoint durable for resume;\n"
        << "    --checkpoint-limit-trials N (effort <= 8) encodes at most N new\n"
        << "    exact-admission trials, then exits 3 likewise.\n"
        << "  flitzsound gpu-info   (report GPU encoder-search device, if any)\n"
        << "  flitzsound section-measure [--effort 8|9] [--candidate-only] [--trust-noncandidate] [--graph-only] [--threads N] [--frames i,j,...] <in.wav>   (exact per-frame section-history A/B, JSON lines)\n"
        << "  flitzsound decode <in.fls> <out.wav>\n"
        << "  flitzsound info <in.fls>\n"
        << "  flitzsound test <in.fls>   (decode + CRC + PCM hash verification)\n";
}

} // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 2) {
            usage();
            return 2;
        }
        const std::string command = argv[1];
        if (command == "encode") {
            flitzsound::EncodeOptions options;
            bool use_gpu = false;
            std::vector<std::string> positional;
            for (int i = 2; i < argc; ++i) {
                const std::string arg = argv[i];
                if (arg == "--effort" && i + 1 < argc) {
                    options.effort = std::stoi(argv[++i]);
                } else if (arg == "--frame-samples" && i + 1 < argc) {
                    options.frame_samples =
                        static_cast<uint32_t>(std::stoul(argv[++i]));
                } else if (arg == "--picture" && i + 1 < argc) {
                    // Mime is sniffed from magic bytes by the core;
                    // the file name/extension is never trusted.
                    flitzsound::Picture picture;
                    picture.bytes = read_file(argv[++i]);
                    options.picture = std::move(picture);
                } else if (arg == "--dump-residuals" && i + 1 < argc) {
                    // AI round 0 training dump (docs/NEURAL.md);
                    // encoder-side only, never changes the .fls bytes.
                    options.residual_dump_path = argv[++i];
                } else if (arg == "--checkpoint-dir" && i + 1 < argc) {
                    options.checkpoint_dir = argv[++i];
                } else if (arg == "--checkpoint-limit-frames" && i + 1 < argc) {
                    options.checkpoint_frame_limit =
                        static_cast<uint32_t>(std::stoul(argv[++i]));
                } else if (arg == "--checkpoint-limit-trials" && i + 1 < argc) {
                    options.checkpoint_trial_limit =
                        static_cast<uint32_t>(std::stoul(argv[++i]));
                } else if (arg == "--no-section-history") {
                    options.section_history = false;
                } else if (arg == "--try-echo") {
                    options.try_echo = true;
                } else if (arg == "--try-phase4") {
                    options.try_phase4 = true;
                } else if (arg == "--gpu") {
                    use_gpu = true;
                } else if (arg == "--tag" && i + 1 < argc) {
                    const std::string tag = argv[++i];
                    const size_t eq = tag.find('=');
                    if (eq == std::string::npos) throw std::runtime_error("--tag needs NAME=value");
                    options.tags.emplace_back(tag.substr(0, eq), tag.substr(eq + 1));
                } else {
                    positional.push_back(arg);
                }
            }
            if (positional.size() != 2) {
                usage();
                return 2;
            }
            if (use_gpu) {
#ifdef FLITZSOUND_HAVE_GPU
                options.accelerator = flitzsound::gpu::make_gpu_accelerator();
                if (options.accelerator)
                    std::fprintf(stderr, "gpu search: %s\n",
                                 options.accelerator->device_name().c_str());
                else
                    std::fprintf(stderr,
                                 "gpu search: no Vulkan device, CPU path\n");
#else
                std::fprintf(stderr,
                             "gpu search: not built (FLITZSOUND_BUILD_GPU=OFF), "
                             "CPU path\n");
#endif
            }
            const std::vector<uint8_t> wav_bytes = read_file(positional[0]);
            const flitzsound::AudioBuffer audio = flitzsound::read_wav(wav_bytes);
            const std::vector<uint8_t> encoded = flitzsound::encode(audio, options);
            write_file(positional[1], encoded);
            const double pcm_bytes = static_cast<double>(audio.frames()) * audio.channels *
                                     (audio.bits_per_sample / 8);
            std::printf("%s: %zu bytes (%.2f%% of PCM, effort %d, verified lossless)\n",
                        positional[1].c_str(), encoded.size(),
                        pcm_bytes > 0 ? 100.0 * static_cast<double>(encoded.size()) / pcm_bytes : 0.0,
                        options.effort);
            return 0;
        }
        if (command == "section-measure") {
            flitzsound::SectionHistoryMeasureOptions options;
            std::vector<std::string> positional;
            for (int i = 2; i < argc; ++i) {
                const std::string arg = argv[i];
                if (arg == "--effort" && i + 1 < argc) {
                    options.effort = std::stoi(argv[++i]);
                } else if (arg == "--candidate-only") {
                    options.candidate_frames_only = true;
                } else if (arg == "--trust-noncandidate") {
                    options.trust_noncandidate_identity = true;
                } else if (arg == "--graph-only") {
                    options.graph_only = true;
                } else if (arg == "--threads" && i + 1 < argc) {
                    options.threads =
                        static_cast<unsigned>(std::stoul(argv[++i]));
                } else if (arg == "--frames" && i + 1 < argc) {
                    const std::string list = argv[++i];
                    size_t pos = 0;
                    while (pos < list.size()) {
                        const size_t comma = list.find(',', pos);
                        options.frame_indices.push_back(static_cast<size_t>(
                            std::stoul(list.substr(pos, comma - pos))));
                        if (comma == std::string::npos) break;
                        pos = comma + 1;
                    }
                } else {
                    positional.push_back(arg);
                }
            }
            if (positional.size() != 1) {
                usage();
                return 2;
            }
            const flitzsound::AudioBuffer audio =
                flitzsound::read_wav(read_file(positional[0]));
            std::mutex print_mutex;
            options.on_frame = [&](size_t index,
                                   const flitzsound::SectionHistoryFrameMeasure& f) {
                std::lock_guard<std::mutex> lock(print_mutex);
                std::printf("{\"frame\":%zu,\"offset\":%llu,\"len\":%u,"
                            "\"candidate\":%s,\"used_section\":%s,"
                            "\"with\":%llu,\"without\":%llu,\"secs\":%.1f}\n",
                            index,
                            static_cast<unsigned long long>(f.offset), f.len,
                            f.has_gated_candidate ? "true" : "false",
                            f.used_section_history ? "true" : "false",
                            static_cast<unsigned long long>(
                                f.payload_bytes_with_section),
                            static_cast<unsigned long long>(
                                f.payload_bytes_without_section),
                            f.encode_seconds);
                std::fflush(stdout);
            };
            const flitzsound::SectionHistoryMeasure measure =
                flitzsound::measure_section_history(audio, options);
            uint64_t candidate_frames = 0, encoded_frames = 0;
            uint64_t with_sum = 0, without_sum = 0;
            bool any_used = false;
            for (const auto& f : measure.frames) {
                if (f.has_gated_candidate) ++candidate_frames;
                if (f.encoded) {
                    ++encoded_frames;
                    with_sum += f.payload_bytes_with_section;
                    without_sum += f.payload_bytes_without_section;
                    any_used = any_used || f.used_section_history;
                }
            }
            std::printf("{\"summary\":true,\"frames\":%zu,"
                        "\"candidate_frames\":%llu,\"encoded_frames\":%llu,"
                        "\"frame_samples\":%u,\"header_bytes\":%llu,"
                        "\"encoded_with\":%llu,\"encoded_without\":%llu,"
                        "\"delta\":%lld,\"any_used_section\":%s,"
                        "\"gated_blocks\":%llu,\"total_blocks\":%llu}\n",
                        measure.frames.size(),
                        static_cast<unsigned long long>(candidate_frames),
                        static_cast<unsigned long long>(encoded_frames),
                        measure.frame_samples,
                        static_cast<unsigned long long>(measure.header_bytes),
                        static_cast<unsigned long long>(with_sum),
                        static_cast<unsigned long long>(without_sum),
                        static_cast<long long>(with_sum) -
                            static_cast<long long>(without_sum),
                        any_used ? "true" : "false",
                        static_cast<unsigned long long>(
                            measure.gated_blocks),
                        static_cast<unsigned long long>(
                            measure.total_blocks));
            return 0;
        }
        if (command == "gpu-info" && argc == 2) {
#ifdef FLITZSOUND_HAVE_GPU
            if (flitzsound::gpu::available())
                std::printf("gpu encoder search: %s (Vulkan)\n",
                            flitzsound::gpu::device_name().c_str());
            else
                std::printf("gpu encoder search: no Vulkan device; CPU path\n");
#else
            std::printf("gpu encoder search: not built "
                        "(FLITZSOUND_BUILD_GPU=OFF); CPU path\n");
#endif
            return 0;
        }
        if (command == "decode" && argc == 4) {
            const flitzsound::AudioBuffer audio = flitzsound::decode(read_file(argv[2]));
            write_file(argv[3], flitzsound::write_wav(audio));
            std::printf("%s: %llu samples/channel, %u Hz, %u channels, %u bits\n", argv[3],
                        static_cast<unsigned long long>(audio.frames()), audio.sample_rate,
                        audio.channels, audio.bits_per_sample);
            return 0;
        }
        if (command == "info" && argc == 3) {
            const std::vector<uint8_t> bytes = read_file(argv[2]);
            const flitzsound::StreamInfo info = flitzsound::probe(bytes);
            std::printf("format %u.%u, %u Hz, %u channels, %u bits, %llu samples/channel, "
                        "frame %u samples, %zu file bytes\n",
                        info.format_major, info.format_minor, info.sample_rate, info.channels,
                        info.bits_per_sample,
                        static_cast<unsigned long long>(info.total_samples), info.frame_samples,
                        bytes.size());
            if (info.section_history)
                std::printf("  section history: yes (frames reference "
                            "earlier PCM)\n");
            for (const auto& [name, value] : info.tags)
                std::printf("  %s=%s\n", name.c_str(), value.c_str());
            if (info.has_picture)
                std::printf("  picture: %s, %u bytes\n", info.picture_mime.c_str(),
                            info.picture_size);
            return 0;
        }
        if (command == "test" && argc == 3) {
            const flitzsound::AudioBuffer audio = flitzsound::decode(read_file(argv[2]));
            std::printf("%s: OK (%llu samples/channel verified, CRC + PCM hash)\n", argv[2],
                        static_cast<unsigned long long>(audio.frames()));
            return 0;
        }
        usage();
        return 2;
    } catch (const flitzsound::CheckpointIncomplete& e) {
        std::fprintf(stderr, "flitzsound: %s\n", e.what());
        return 3; // Durable checkpoint; rerun identical command to resume.
    } catch (const std::exception& e) {
        std::fprintf(stderr, "flitzsound: %s\n", e.what());
        return 1;
    }
}
