// GPU candidate-energy correctness: Vulkan result must rank the same
// winner as the CPU reference and agree within float tolerance.
// Software Vulkan (Lavapipe) in CI is a correctness check only.
#include <cmath>
#include <cstdio>
#include <random>

#include "flitzsound/codec.hpp"
#include "flitzsound/gpu_encoder.hpp"
#include "flitzsound/gpu_search.hpp"

int main() {
    using namespace flitzsound::gpu;
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
    const bool have_device = available();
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
        if (std::fabs(v) > ac_cpu[0] * 1.0001) {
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
    const std::vector<double> ac_gpu = autocorrelation(stream);
    if (ac_gpu.size() != ac_cpu.size()) {
        std::printf("FAIL: gpu returned %zu autocorrelations\n", ac_gpu.size());
        return 1;
    }
    for (size_t lag = 0; lag < ac_cpu.size(); ++lag) {
        const double err = std::fabs(ac_gpu[lag] - ac_cpu[lag]);
        if (err > 0.002 * ac_cpu[0]) {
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
    return 0;
}
