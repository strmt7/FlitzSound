// GPU candidate-energy correctness: Vulkan result must rank the same
// winner as the CPU reference and agree within float tolerance.
// Software Vulkan (Lavapipe) in CI is a correctness check only.
#include <atomic>
#include <cmath>
#include <cstring>
#include <limits>
#include <cstdio>
#include <random>

#include "flitzsound/codec.hpp"
#include "flitzsound/gpu_encoder.hpp"
#include "flitzsound/gpu_search.hpp"
#include "../gpu/src/gpu_numeric.hpp"

int main(int argc, char** argv) {
    using namespace flitzsound::gpu;
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
    using RC = detail::ResultCategory;
    using OWN = detail::Ownership;
    if (detail::submission_ownership(RC::success) != OWN::pending ||
        detail::submission_ownership(RC::out_of_memory) != OWN::retire_refused ||
        detail::submission_ownership(RC::device_lost) != OWN::retain_unknown ||
        detail::submission_ownership(RC::other) != OWN::retain_unknown ||
        detail::wait_ownership(RC::success) != OWN::retire_complete ||
        detail::wait_ownership(RC::device_lost) != OWN::retire_refused ||
        detail::wait_ownership(RC::out_of_memory) != OWN::retain_unknown ||
        detail::wait_ownership(RC::other) != OWN::retain_unknown) {
        std::printf("FAIL: submission/fence ownership states\n");
        return 1;
    }
    const bool require_software = argc == 2 && std::strcmp(argv[1], "--require-software-vulkan") == 0;
    if (argc != 1 && !require_software) return 2;
    const int64_t extremes[]{INT64_MIN, INT64_MAX, -1, 0, 1};
    const auto scaled = detail::scale_to_int32(extremes, 5);
    if (detail::magnitude(INT64_MIN) != (UINT64_C(1) << 63) ||
        detail::magnitude(INT64_MAX) != static_cast<uint64_t>(INT64_MAX) ||
        scaled != std::vector<int32_t>{-1073741824, 1073741823, -1, 0, 0} ||
        !detail::scale_to_int32(nullptr, 1).empty() ||
        !detail::scale_to_int32(extremes, detail::kMaxSamples + 1).empty() ||
        detail::candidate_shape(detail::kMaxSamples, detail::kMaxCandidates, 32)) {
        std::printf("FAIL: signed minimum or bounded numeric admission\n");
        return 1;
    }
    const std::vector<int32_t> samples{INT32_MIN, INT32_MAX, -1, 0, 1, 7};
    const std::vector<Candidate> short_coeffs{{{0.25f}}};
    const std::vector<Candidate> padded_coeffs{{{0.25f, 0.0f}}};
    const auto short_energy = candidate_energy_cpu(samples, short_coeffs, 2);
    if (short_energy.size() != 1 ||
        short_energy != candidate_energy_cpu(samples, padded_coeffs, 2) ||
        !candidate_energy_cpu(samples, short_coeffs, 0).empty() ||
        !candidate_energy_cpu(samples, short_coeffs, 7).empty() ||
        !candidate_energy_cpu(samples, {{{std::numeric_limits<float>::quiet_NaN()}}}, 2).empty() ||
        !candidate_energy_cpu(samples, {{{std::numeric_limits<float>::infinity()}}}, 2).empty() ||
        !candidate_energy_cpu(samples, {{{-std::numeric_limits<float>::max()}}}, 2).empty() ||
        !candidate_energy(samples, {{{std::numeric_limits<float>::quiet_NaN()}}}, 2).empty() ||
        !autocorrelation_cpu({}, 0).empty() || !autocorrelation({}, 0).empty()) {
        std::printf("FAIL: candidate shape, coefficient and padding admission\n");
        return 1;
    }
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    if (!detail::candidate_energy_valid({4, 276}, 6, 2, 2) ||
        detail::candidate_energy_valid({3, 276}, 6, 2, 2) ||
        detail::candidate_energy_valid({4, 277}, 6, 2, 2) ||
        detail::candidate_energy_valid({4}, 6, 2, 2) ||
        !detail::correlation_sums_valid({2.0f, -1.0f, 0.0f}, 2, 2) ||
        !detail::correlation_sums_valid({0.0f, -0.0f, 0.0f}, 2, 2) ||
        detail::correlation_sums_valid({nan, 0.0f, 0.0f}, 2, 2) ||
        detail::correlation_sums_valid({2.0f, nan, 0.0f}, 2, 2) ||
        detail::correlation_sums_valid({2.0f, inf, 0.0f}, 2, 2) ||
        detail::correlation_sums_valid({-1.0f, 0.0f, 0.0f}, 2, 2) ||
        detail::correlation_sums_valid({2.01f, 0.0f, 0.0f}, 2, 2) ||
        detail::correlation_sums_valid({2.0f, -1.01f, 0.0f}, 2, 2) ||
        detail::correlation_sums_valid({2.0f, -1.0f, 0.01f}, 2, 2) ||
        detail::correlation_sums_valid({2.0f}, 2, 2)) {
        std::printf("FAIL: impossible GPU output admission\n");
        return 1;
    }
    const bool have_device = available();
    if (require_software && (!have_device || !device_is_cpu() ||
                             device_name().find("llvmpipe") == std::string::npos)) {
        std::printf("FAIL: required software Vulkan device absent\n");
        return 1;
    }
    if (have_device) std::printf("device: %s\n", device_name().c_str());
    std::mt19937 rng(42);
    std::vector<int32_t> stream(16384);
    double phase = 0;
    for (auto& s : stream) {
        phase += 0.11;
        s = static_cast<int32_t>(12000 * std::sin(phase) +
                                 static_cast<int>(rng() % 400) - 200);
    }
    const uint32_t order = 8;
    std::vector<Candidate> candidates;
    for (int c = 0; c < 16; ++c) {
        Candidate cand;
        cand.coeffs.assign(order, 0.0f);
        cand.coeffs[0] = 1.9f - 0.05f * c;
        cand.coeffs[1] = -0.95f + 0.03f * c;
        candidates.push_back(cand);
    }
    // Autocorrelation CPU reference sanity (runs without a device):
    // r[0] is the energy, |r[lag]| <= r[0], max_lag > 32 rejected.
    const std::vector<double> ac_cpu = autocorrelation_cpu(stream);
    if (ac_cpu.size() != 33 || ac_cpu[0] <= 0 ||
        !autocorrelation_cpu(stream, 33).empty()) {
        std::printf("FAIL: autocorrelation_cpu shape\n");
        return 1;
    }
    for (double v : ac_cpu) {
        if (!std::isfinite(v) || std::fabs(v) > ac_cpu[0] * 1.0001) {
            std::printf("FAIL: |r[lag]| > r[0]\n");
            return 1;
        }
    }
    // Encoder integration: a counting accelerator backed by the CPU
    // references must be consulted during encode, and the result must
    // decode bit-exactly. (Size is reported, not asserted: widening
    // the portfolio is exact-size selected but not a size guarantee.)
    {
        struct CountingAccelerator final : flitzsound::SearchAccelerator {
            mutable int autocorr_calls = 0;
            mutable int energy_calls = 0;
            bool available() const override { return true; }
            std::vector<double> autocorrelation(const int64_t* stream,
                                                size_t count,
                                                uint32_t max_lag) const override {
                ++autocorr_calls;
                std::vector<int32_t> in(count);
                for (size_t i = 0; i < count; ++i)
                    in[i] = static_cast<int32_t>(stream[i]);
                return autocorrelation_cpu(in, max_lag);
            }
            std::vector<uint32_t> candidate_energy(
                const int64_t* stream, size_t count,
                const std::vector<std::vector<float>>& candidates,
                uint32_t order) const override {
                ++energy_calls;
                std::vector<int32_t> in(count);
                for (size_t i = 0; i < count; ++i)
                    in[i] = static_cast<int32_t>(stream[i]);
                std::vector<Candidate> gpu_candidates;
                for (const auto& coeffs : candidates) {
                    Candidate c;
                    c.coeffs.assign(order, 0.0f);
                    for (uint32_t i = 0; i < order && i < coeffs.size(); ++i)
                        c.coeffs[i] = coeffs[i];
                    gpu_candidates.push_back(c);
                }
                return candidate_energy_cpu(in, gpu_candidates, order);
            }
        };
        flitzsound::AudioBuffer audio;
        audio.sample_rate = 44100;
        audio.channels = 2;
        audio.bits_per_sample = 16;
        audio.planar.assign(2, std::vector<int32_t>(44100));
        double ph = 0;
        for (size_t i = 0; i < 44100; ++i) {
            ph += 0.09;
            audio.planar[0][i] = static_cast<int32_t>(10000 * std::sin(ph));
            audio.planar[1][i] =
                static_cast<int32_t>(9000 * std::sin(ph + 0.3));
        }
        flitzsound::EncodeOptions cpu_options;
        cpu_options.effort = 5;
        const std::vector<uint8_t> cpu_file =
            flitzsound::encode(audio, cpu_options);
        auto accelerator = std::make_shared<CountingAccelerator>();
        flitzsound::EncodeOptions gpu_options = cpu_options;
        gpu_options.accelerator = accelerator;
        const std::vector<uint8_t> gpu_file =
            flitzsound::encode(audio, gpu_options);
        if (accelerator->autocorr_calls == 0 ||
            accelerator->energy_calls == 0) {
            std::printf("FAIL: accelerator not consulted (autocorr=%d "
                        "energy=%d)\n",
                        accelerator->autocorr_calls,
                        accelerator->energy_calls);
            return 1;
        }
        const flitzsound::AudioBuffer decoded = flitzsound::decode(gpu_file);
        if (decoded.planar != audio.planar) {
            std::printf("FAIL: accelerated encode not lossless\n");
            return 1;
        }
        // No accelerator must be byte-identical to a repeated CPU encode.
        if (flitzsound::encode(audio, cpu_options) != cpu_file) {
            std::printf("FAIL: CPU encode not deterministic\n");
            return 1;
        }
        std::printf("accelerator encode OK (autocorr=%d energy=%d calls, "
                    "cpu=%zu gpu=%zu bytes)\n",
                    accelerator->autocorr_calls, accelerator->energy_calls,
                    cpu_file.size(), gpu_file.size());
    }
    if (!have_device) {
        if (make_gpu_accelerator() != nullptr) {
            std::printf("FAIL: accelerator without device\n");
            return 1;
        }
        std::printf("no Vulkan device; GPU dispatch skipped, CPU reference OK\n");
        return 0;
    }
    if (candidate_energy(samples, short_coeffs, 2) !=
        candidate_energy(samples, padded_coeffs, 2) ||
        candidate_energy(samples, padded_coeffs, 2).size() != 1) {
        std::printf("FAIL: GPU padded candidate mismatch\n");
        return 1;
    }
    const std::vector<double> ac_gpu = autocorrelation(stream);
    if (ac_gpu.size() != ac_cpu.size()) {
        std::printf("FAIL: gpu returned %zu autocorrelations\n", ac_gpu.size());
        return 1;
    }
    for (size_t lag = 0; lag < ac_cpu.size(); ++lag) {
        const double err = std::fabs(ac_gpu[lag] - ac_cpu[lag]);
        if (!std::isfinite(ac_gpu[lag]) || !std::isfinite(err) ||
            err > 0.002 * ac_cpu[0]) {
            std::printf("FAIL: lag %zu gpu=%.1f cpu=%.1f\n", lag, ac_gpu[lag],
                        ac_cpu[lag]);
            return 1;
        }
    }
    std::printf("gpu autocorrelation OK (r0=%.1f r1/r0=%.4f)\n", ac_gpu[0],
                ac_gpu[1] / ac_gpu[0]);
    const std::vector<uint32_t> gpu = candidate_energy(stream, candidates, order);
    const std::vector<uint32_t> cpu = candidate_energy_cpu(stream, candidates, order);
    if (gpu.size() != candidates.size()) {
        std::printf("FAIL: gpu returned %zu energies\n", gpu.size());
        return 1;
    }
    size_t gpu_best = 0, cpu_best = 0;
    for (size_t i = 0; i < gpu.size(); ++i) {
        const double rel =
            std::fabs(static_cast<double>(gpu[i]) - cpu[i]) / std::max(1u, cpu[i]);
        if (rel > 0.02) {
            std::printf("FAIL: candidate %zu gpu=%u cpu=%u rel=%.4f\n", i, gpu[i],
                        cpu[i], rel);
            return 1;
        }
        if (gpu[i] < gpu[gpu_best]) gpu_best = i;
        if (cpu[i] < cpu[cpu_best]) cpu_best = i;
    }
    if (gpu_best != cpu_best) {
        std::printf("FAIL: winner gpu=%zu cpu=%zu\n", gpu_best, cpu_best);
        return 1;
    }
    std::printf("gpu candidate energy OK (winner %zu, energy %u)\n", gpu_best,
                gpu[gpu_best]);
    // Actual Vulkan-backed accelerator, not the CPU substitute above.
    // Inventory no external media: independent integer impulses and steps.
    struct CountingVulkan final : flitzsound::SearchAccelerator {
        std::shared_ptr<const flitzsound::SearchAccelerator> impl;
        mutable std::atomic<unsigned> autocorr_ok{0};
        mutable std::atomic<unsigned> energy_ok{0};
        bool available() const override { return impl->available(); }
        std::string device_name() const override { return impl->device_name(); }
        std::vector<double> autocorrelation(const int64_t* s, size_t n,
                                            uint32_t lag) const override {
            auto out = impl->autocorrelation(s, n, lag);
            if (out.size() == lag + 1) ++autocorr_ok;
            return out;
        }
        std::vector<uint32_t> candidate_energy(const int64_t* s, size_t n,
            const std::vector<std::vector<float>>& c, uint32_t order) const override {
            auto out = impl->candidate_energy(s, n, c, order);
            if (!out.empty() && out.size() == c.size()) ++energy_ok;
            return out;
        }
    };
    auto accelerated = std::make_shared<CountingVulkan>();
    accelerated->impl = make_gpu_accelerator();
    if (!accelerated->impl) return 1;
    flitzsound::AudioBuffer signal;
    signal.sample_rate = 44100;
    signal.channels = 2;
    signal.bits_per_sample = 16;
    signal.planar.assign(2, std::vector<int32_t>(8192));
    for (size_t i = 0; i < 8192; ++i) {
        signal.planar[0][i] = i % 23 == 0 ? 24000 : static_cast<int32_t>((i / 9) % 512) - 256;
        signal.planar[1][i] = i % 17 == 0 ? -24000 : signal.planar[0][i] / 2;
    }
    flitzsound::EncodeOptions vk_options;
    vk_options.effort = 5;
    vk_options.accelerator = accelerated;
    const auto frame = flitzsound::encode(signal, vk_options);
    if (!accelerated->autocorr_ok.load() || !accelerated->energy_ok.load() ||
        flitzsound::decode(frame).planar != signal.planar) {
        std::printf("FAIL: actual Vulkan accelerator parity\n");
        return 1;
    }
    std::printf("actual Vulkan accelerator lossless OK\n");
    return 0;
}
