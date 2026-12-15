// GPU candidate-energy correctness: Vulkan result must rank the same
// winner as the CPU reference and agree within float tolerance.
// Software Vulkan (Lavapipe) in CI is a correctness check only.
#include <cmath>
#include <cstdio>
#include <random>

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
    if (!have_device) {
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
