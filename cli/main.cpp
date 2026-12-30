// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// flitzsound CLI: encode WAV -> .fls, decode back, inspect, verify.
// Encoding always verifies by decoding the produced file and comparing PCM
// bit-exactly before writing output (the Flitz family readback rule); the
// output file is written only after verification succeeds, atomically
// (temp file in the same directory + fsync + rename), and an existing
// output is never overwritten without --force.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <io.h>
#include <process.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

#include "flitzsound/codec.hpp"
#include "flitzsound/flitzsound_c.h"
#include "flitzsound/learned_table_id.hpp"
#include "flitzsound/wav.hpp"
// Software version: generated from the repo-root VERSION file by CMake
// (release patch 0001, docs/VERSIONING.md). The fallback keeps builds
// without the generated header compiling; release builds must never
// report it -- the release workflow smoke-tests --version vs VERSION.
#if __has_include("flitzsound/version.hpp")
#include "flitzsound/version.hpp"
#else
#define FLITZSOUND_VERSION "0.0.0-dev"
#endif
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

long process_id() {
#ifdef _WIN32
    return static_cast<long>(_getpid());
#else
    return static_cast<long>(::getpid());
#endif
}

// Refuse, before any expensive work, to clobber an existing output
// or to use the input file as the output.
void check_output_path(const std::string& input, const std::string& output,
                       bool force) {
    std::error_code ec;
    const std::filesystem::path in_abs =
        std::filesystem::weakly_canonical(
            std::filesystem::absolute(input, ec), ec);
    const std::filesystem::path out_abs =
        std::filesystem::weakly_canonical(
            std::filesystem::absolute(output, ec), ec);
    if (!ec && in_abs == out_abs)
        throw std::runtime_error("output path is the input file: " + output);
    if (!force && std::filesystem::exists(output, ec))
        throw std::runtime_error(
            "output file exists (use --force to overwrite): " + output);
}

// Atomic output: write to a temp file in the destination directory,
// flush + fsync, then rename over the destination. A failure at any
// point removes the temp file and leaves a pre-existing destination
// byte-identical; a crash never leaves a truncated destination.
void write_file_atomic(const std::string& path,
                       const std::vector<uint8_t>& data, bool force) {
    std::error_code ec;
    if (!force && std::filesystem::exists(path, ec))
        throw std::runtime_error(
            "output file exists (use --force to overwrite): " + path);
    std::filesystem::path dest(path);
    std::filesystem::path dir = dest.parent_path();
    if (dir.empty()) dir = ".";
    std::filesystem::path temp;
    for (int attempt = 0;; ++attempt) {
        temp = dir / (dest.filename().string() + ".tmp-" +
                      std::to_string(process_id()) +
                      (attempt ? "-" + std::to_string(attempt) : ""));
        if (!std::filesystem::exists(temp, ec)) break;
        if (attempt > 100)
            throw std::runtime_error("cannot create temp file near " + path);
    }
    const std::string temp_str = temp.string();
    auto fail = [&](const std::string& what) {
        std::error_code remove_ec;
        std::filesystem::remove(temp, remove_ec);
        throw std::runtime_error(what + " " + path);
    };
    std::FILE* out = std::fopen(temp_str.c_str(), "wb");
    if (!out) fail("cannot write");
    if (!data.empty() &&
        std::fwrite(data.data(), 1, data.size(), out) != data.size()) {
        std::fclose(out);
        fail("write failed for");
    }
    if (std::fflush(out) != 0) {
        std::fclose(out);
        fail("write failed for");
    }
#ifdef _WIN32
    if (_commit(_fileno(out)) != 0) {
        std::fclose(out);
        fail("write failed for");
    }
#else
    if (::fsync(::fileno(out)) != 0) {
        std::fclose(out);
        fail("write failed for");
    }
#endif
    if (std::fclose(out) != 0) fail("write failed for");
#ifdef _WIN32
    if (!MoveFileExA(temp_str.c_str(), path.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        fail("cannot rename temp file over");
#else
    std::filesystem::rename(temp, dest, ec);
    if (ec) fail("cannot rename temp file over");
    // Best-effort directory fsync so the rename itself is durable.
    const int dir_fd = ::open(dir.string().c_str(), O_RDONLY);
    if (dir_fd >= 0) {
        (void)::fsync(dir_fd);
        ::close(dir_fd);
    }
#endif
}

void usage(std::ostream& out = std::cerr) {
    out
        << "FlitzSound - completely lossless sound compression (preview)\n"
        << "Usage:\n"
        << "  flitzsound encode [--profile fast|balanced|archival] [--effort 0..10]\n"
        << "                    [--frame-samples N] [--tag NAME=value]...\n"
        << "                    [--picture <cover.jpg|png|webp>] [--gpu [--allow-cpu-fallback]]\n"
        << "                    [--no-section-history] [--force] <in.wav> <out.fls>\n"
        << "    Profiles: fast = effort 3, balanced = effort 5 (default),\n"
        << "    archival = effort 8 (slow; may take minutes per track and\n"
        << "    may use section history, so frames are not independently\n"
        << "    seekable). --effort overrides the profile scale directly\n"
        << "    (9-10 are expert archival-plus). Encoding verifies by\n"
        << "    decoding before writing; output is written atomically\n"
        << "    and never overwrites an existing file without --force.\n"
        << "    --gpu asks for GPU encoder search; if no GPU path is\n"
        << "    available the encode refuses unless --allow-cpu-fallback\n"
        << "    is given (it never silently falls back to CPU).\n"
        << "  flitzsound decode [--force] <in.fls> <out.wav>\n"
        << "  flitzsound info <in.fls>\n"
        << "  flitzsound test <in.fls>   (decode + CRC + PCM hash verification)\n"
        << "  flitzsound gpu-info   (report GPU encoder-search device, if any)\n"
        << "  flitzsound --version   (software, format, C ABI and learned-table versions)\n"
        << "  flitzsound --help\n"
        << "Experimental/research options (accepted, not part of the\n"
        << "preview interface, may change or disappear):\n"
        << "  encode: --dump-residuals <dump.jsonl>, --checkpoint-dir <dir>\n"
        << "          [--checkpoint-limit-frames N] [--checkpoint-limit-trials N],\n"
        << "          --try-echo, --try-phase4 (D7/D4 gate flags; lane code\n"
        << "          not landed, output bytes unchanged today)\n"
        << "  flitzsound section-measure [...] <in.wav>\n";
}

[[noreturn]] void bad_option(const std::string& command,
                             const std::string& arg) {
    std::fprintf(stderr, "flitzsound: unknown option for %s: %s\n",
                 command.c_str(), arg.c_str());
    usage();
    std::exit(2);
}

std::string need_value(int argc, char** argv, int& i,
                       const std::string& command) {
    if (i + 1 >= argc) {
        std::fprintf(stderr, "flitzsound: %s needs a value\n", argv[i]);
        usage();
        std::exit(2);
    }
    (void)command;
    return argv[++i];
}

long parse_int_strict(const std::string& text, const std::string& option,
                      long lo, long hi) {
    size_t used = 0;
    long value = 0;
    try {
        value = std::stol(text, &used);
    } catch (const std::exception&) {
        throw std::runtime_error(option + " needs an integer, got: " + text);
    }
    if (used != text.size() || value < lo || value > hi)
        throw std::runtime_error(option + " must be an integer in " +
                                 std::to_string(lo) + ".." +
                                 std::to_string(hi) + ", got: " + text);
    return value;
}

void experimental_warning(const std::string& what) {
    std::fprintf(stderr,
                 "flitzsound: warning: %s is experimental/research, not "
                 "part of the preview interface\n",
                 what.c_str());
}

} // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 2) {
            usage();
            return 2;
        }
        const std::string command = argv[1];
        if (command == "--version" || command == "-V" ||
            command == "version") {
            std::printf("flitzsound %s (preview; format %u.%u, C ABI %u, "
                        "learned tables v%u)\n",
                        FLITZSOUND_VERSION, FS_FORMAT_MAJOR,
                        FS_FORMAT_MINOR, fs_abi_version(),
                        flitzsound::detail::kLearnedTableVersion);
            return 0;
        }
        if (command == "--help" || command == "-h" || command == "help") {
            usage(std::cout);
            return 0;
        }
        if (command == "encode") {
            flitzsound::EncodeOptions options; // effort 5 = Balanced
            std::string profile = "balanced";
            bool profile_given = false;
            bool effort_given = false;
            bool use_gpu = false;
            bool allow_cpu_fallback = false;
            bool force = false;
            bool warned_research = false;
            std::vector<std::string> positional;
            bool options_done = false;
            for (int i = 2; i < argc; ++i) {
                const std::string arg = argv[i];
                if (!options_done && arg == "--") {
                    options_done = true;
                } else if (!options_done && arg == "--profile") {
                    const std::string value =
                        need_value(argc, argv, i, command);
                    if (value == "fast") options.effort = 3;
                    else if (value == "balanced") options.effort = 5;
                    else if (value == "archival") options.effort = 8;
                    else
                        throw std::runtime_error(
                            "--profile must be fast, balanced or "
                            "archival, got: " +
                            value);
                    profile = value;
                    profile_given = true;
                } else if (!options_done && arg == "--effort") {
                    options.effort = static_cast<int>(parse_int_strict(
                        need_value(argc, argv, i, command), "--effort", 0,
                        10));
                    effort_given = true;
                } else if (!options_done && arg == "--frame-samples") {
                    options.frame_samples = static_cast<uint32_t>(
                        parse_int_strict(
                            need_value(argc, argv, i, command),
                            "--frame-samples", 1, 1 << 20));
                } else if (!options_done && arg == "--picture") {
                    // Mime is sniffed from magic bytes by the core;
                    // the file name/extension is never trusted.
                    flitzsound::Picture picture;
                    picture.bytes =
                        read_file(need_value(argc, argv, i, command));
                    options.picture = std::move(picture);
                } else if (!options_done && arg == "--dump-residuals") {
                    if (!warned_research) {
                        experimental_warning("--dump-residuals");
                        warned_research = true;
                    }
                    options.residual_dump_path =
                        need_value(argc, argv, i, command);
                } else if (!options_done && arg == "--checkpoint-dir") {
                    if (!warned_research) {
                        experimental_warning("--checkpoint-dir");
                        warned_research = true;
                    }
                    options.checkpoint_dir =
                        need_value(argc, argv, i, command);
                } else if (!options_done &&
                           arg == "--checkpoint-limit-frames") {
                    options.checkpoint_frame_limit = static_cast<uint32_t>(
                        parse_int_strict(
                            need_value(argc, argv, i, command),
                            "--checkpoint-limit-frames", 0, 1 << 30));
                } else if (!options_done &&
                           arg == "--checkpoint-limit-trials") {
                    options.checkpoint_trial_limit = static_cast<uint32_t>(
                        parse_int_strict(
                            need_value(argc, argv, i, command),
                            "--checkpoint-limit-trials", 0, 1 << 30));
                } else if (!options_done && arg == "--no-section-history") {
                    options.section_history = false;
                } else if (!options_done &&
                           (arg == "--try-echo" || arg == "--try-phase4")) {
                    // Dead research flags: lane code has not landed,
                    // so output bytes are unchanged; the flags only
                    // bind into any checkpoint manifest so gate arms
                    // never share checkpoint payloads. Say so loudly
                    // instead of letting users believe a lane ran.
                    std::fprintf(stderr,
                                 "flitzsound: warning: %s is an "
                                 "experimental D7/D4 gate flag; the lane "
                                 "is not implemented and output bytes "
                                 "are unchanged\n",
                                 arg.c_str());
                    if (arg == "--try-echo") options.try_echo = true;
                    else options.try_phase4 = true;
                } else if (!options_done && arg == "--gpu") {
                    use_gpu = true;
                } else if (!options_done && arg == "--allow-cpu-fallback") {
                    allow_cpu_fallback = true;
                } else if (!options_done && arg == "--force") {
                    force = true;
                } else if (!options_done && arg == "--tag") {
                    const std::string tag =
                        need_value(argc, argv, i, command);
                    const size_t eq = tag.find('=');
                    if (eq == std::string::npos || eq == 0)
                        throw std::runtime_error("--tag needs NAME=value");
                    options.tags.emplace_back(tag.substr(0, eq),
                                              tag.substr(eq + 1));
                } else if (!options_done && !arg.empty() && arg[0] == '-') {
                    bad_option(command, arg);
                } else {
                    positional.push_back(arg);
                }
            }
            if (profile_given && effort_given)
                throw std::runtime_error(
                    "give either --profile or --effort, not both");
            if (effort_given) profile = "custom";
            if (positional.size() != 2) {
                usage();
                return 2;
            }
            check_output_path(positional[0], positional[1], force);
            std::string gpu_note = "CPU encode";
            if (use_gpu) {
                bool gpu_active = false;
#ifdef FLITZSOUND_HAVE_GPU
                options.accelerator =
                    flitzsound::gpu::make_gpu_accelerator();
                if (options.accelerator) {
                    gpu_active = true;
                    gpu_note = "GPU search: " +
                               options.accelerator->device_name();
                    std::fprintf(stderr, "gpu search: %s\n",
                                 options.accelerator->device_name().c_str());
                }
#endif
                if (!gpu_active) {
                    const char* why =
#ifdef FLITZSOUND_HAVE_GPU
                        "no Vulkan device found";
#else
                        "this build has no GPU support "
                        "(FLITZSOUND_BUILD_GPU=OFF)";
#endif
                    if (!allow_cpu_fallback)
                        throw std::runtime_error(
                            std::string("--gpu requested but ") + why +
                            "; refusing to silently fall back to CPU "
                            "(rerun without --gpu, or add "
                            "--allow-cpu-fallback)");
                    std::fprintf(stderr,
                                 "flitzsound: warning: --gpu requested "
                                 "but %s; encoding on CPU because "
                                 "--allow-cpu-fallback was given\n",
                                 why);
                    gpu_note = "CPU encode (GPU unavailable, fallback "
                               "allowed)";
                }
            }
            if (options.effort >= 8)
                std::fprintf(stderr,
                             "flitzsound: archival effort %d: encoding "
                             "may take minutes per track%s\n",
                             options.effort,
                             options.section_history
                                 ? " and may use section history "
                                   "(frames not independently seekable; "
                                   "--no-section-history keeps them so)"
                                 : "");
            const std::vector<uint8_t> wav_bytes = read_file(positional[0]);
            const flitzsound::AudioBuffer audio =
                flitzsound::read_wav(wav_bytes);
            const std::vector<uint8_t> encoded =
                flitzsound::encode(audio, options);
            write_file_atomic(positional[1], encoded, force);
            const double pcm_bytes = static_cast<double>(audio.frames()) *
                                     audio.channels *
                                     (audio.bits_per_sample / 8);
            std::printf("%s: %zu bytes (%.2f%% of PCM, profile %s, "
                        "effort %d, %s, verified lossless)\n",
                        positional[1].c_str(), encoded.size(),
                        pcm_bytes > 0
                            ? 100.0 * static_cast<double>(encoded.size()) /
                                  pcm_bytes
                            : 0.0,
                        profile.c_str(), options.effort, gpu_note.c_str());
            return 0;
        }
        if (command == "section-measure") {
            experimental_warning("section-measure");
            flitzsound::SectionHistoryMeasureOptions options;
            std::vector<std::string> positional;
            bool options_done = false;
            for (int i = 2; i < argc; ++i) {
                const std::string arg = argv[i];
                if (!options_done && arg == "--") {
                    options_done = true;
                } else if (!options_done && arg == "--effort") {
                    options.effort = static_cast<int>(parse_int_strict(
                        need_value(argc, argv, i, command), "--effort", 8,
                        9));
                } else if (!options_done && arg == "--candidate-only") {
                    options.candidate_frames_only = true;
                } else if (!options_done && arg == "--trust-noncandidate") {
                    options.trust_noncandidate_identity = true;
                } else if (!options_done && arg == "--graph-only") {
                    options.graph_only = true;
                } else if (!options_done && arg == "--threads") {
                    options.threads = static_cast<unsigned>(
                        parse_int_strict(
                            need_value(argc, argv, i, command),
                            "--threads", 1, 256));
                } else if (!options_done && arg == "--frames") {
                    const std::string list =
                        need_value(argc, argv, i, command);
                    size_t pos = 0;
                    while (pos < list.size()) {
                        const size_t comma = list.find(',', pos);
                        options.frame_indices.push_back(
                            static_cast<size_t>(parse_int_strict(
                                list.substr(pos, comma - pos), "--frames",
                                0, 1 << 30)));
                        if (comma == std::string::npos) break;
                        pos = comma + 1;
                    }
                } else if (!options_done && !arg.empty() && arg[0] == '-') {
                    bad_option(command, arg);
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
            options.on_frame =
                [&](size_t index,
                    const flitzsound::SectionHistoryFrameMeasure& f) {
                    std::lock_guard<std::mutex> lock(print_mutex);
                    std::printf(
                        "{\"frame\":%zu,\"offset\":%llu,\"len\":%u,"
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
            std::printf(
                "{\"summary\":true,\"frames\":%zu,"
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
                static_cast<unsigned long long>(measure.gated_blocks),
                static_cast<unsigned long long>(measure.total_blocks));
            return 0;
        }
        if (command == "gpu-info") {
            if (argc != 2) bad_option(command, argv[2]);
#ifdef FLITZSOUND_HAVE_GPU
            if (flitzsound::gpu::available())
                std::printf("gpu encoder search: %s (Vulkan)\n",
                            flitzsound::gpu::device_name().c_str());
            else
                std::printf(
                    "gpu encoder search: no Vulkan device; CPU path\n");
#else
            std::printf("gpu encoder search: not built "
                        "(FLITZSOUND_BUILD_GPU=OFF); CPU path\n");
#endif
            return 0;
        }
        if (command == "decode") {
            bool force = false;
            std::vector<std::string> positional;
            bool options_done = false;
            for (int i = 2; i < argc; ++i) {
                const std::string arg = argv[i];
                if (!options_done && arg == "--") options_done = true;
                else if (!options_done && arg == "--force") force = true;
                else if (!options_done && !arg.empty() && arg[0] == '-')
                    bad_option(command, arg);
                else positional.push_back(arg);
            }
            if (positional.size() != 2) {
                usage();
                return 2;
            }
            check_output_path(positional[0], positional[1], force);
            const flitzsound::AudioBuffer audio =
                flitzsound::decode(read_file(positional[0]));
            write_file_atomic(positional[1], flitzsound::write_wav(audio),
                              force);
            std::printf(
                "%s: %llu samples/channel, %u Hz, %u channels, %u bits\n",
                positional[1].c_str(),
                static_cast<unsigned long long>(audio.frames()),
                audio.sample_rate, audio.channels, audio.bits_per_sample);
            return 0;
        }
        if (command == "info" || command == "test") {
            if (argc != 3) {
                if (argc > 3 && argv[2][0] == '-')
                    bad_option(command, argv[2]);
                usage();
                return 2;
            }
            if (command == "info") {
                const std::vector<uint8_t> bytes = read_file(argv[2]);
                const flitzsound::StreamInfo info =
                    flitzsound::probe(bytes);
                std::printf(
                    "format %u.%u, learned tables v%u, %u Hz, %u "
                    "channels, %u bits, %llu samples/channel, "
                    "frame %u samples, %zu file bytes\n",
                    info.format_major, info.format_minor,
                    info.table_version, info.sample_rate, info.channels,
                    info.bits_per_sample,
                    static_cast<unsigned long long>(info.total_samples),
                    info.frame_samples, bytes.size());
                if (info.table_version == 0)
                    std::printf("  warning: no learned-table version "
                                "block (pre-preview file); this decoder "
                                "will refuse to decode it\n");
                if (info.section_history)
                    std::printf("  section history: yes (frames "
                                "reference earlier PCM)\n");
                for (const auto& [name, value] : info.tags)
                    std::printf("  %s=%s\n", name.c_str(), value.c_str());
                if (info.has_picture)
                    std::printf("  picture: %s, %u bytes\n",
                                info.picture_mime.c_str(),
                                info.picture_size);
                return 0;
            }
            const flitzsound::AudioBuffer audio =
                flitzsound::decode(read_file(argv[2]));
            std::printf(
                "%s: OK (%llu samples/channel verified, CRC + PCM "
                "hash)\n",
                argv[2],
                static_cast<unsigned long long>(audio.frames()));
            return 0;
        }
        std::fprintf(stderr, "flitzsound: unknown command: %s\n",
                     command.c_str());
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
