// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Adapter from the core's dependency-free SearchAccelerator interface
// to the Vulkan kernels in gpu_search.cpp. Segment values are int64 in
// the core (decorrelated streams can exceed int32 at 32-bit depth);
// they are scaled down by a power of two to fit int32 before dispatch.
// Uniform scaling leaves Levinson coefficients unchanged and candidate
// energy ranking approximately unchanged, and both results are only
// candidate proposals — exact size selection is CPU-side.
#include "flitzsound/gpu_encoder.hpp"

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

#include "flitzsound/gpu_search.hpp"

namespace flitzsound::gpu {
namespace {

std::vector<int32_t> scale_to_int32(const int64_t* stream, size_t count) {
    int64_t peak = 0;
    for (size_t i = 0; i < count; ++i) {
        const int64_t v = stream[i];
        peak = std::max(peak, v >= 0 ? v : -v);
    }
    int shift = 0;
    while ((peak >> shift) > INT32_MAX && shift < 40) ++shift;
    std::vector<int32_t> out(count);
    for (size_t i = 0; i < count; ++i)
        out[i] = static_cast<int32_t>(stream[i] >> shift);
    return out;
}

class GpuAccelerator final : public SearchAccelerator {
  public:
    bool available() const override { return gpu::available(); }
    std::string device_name() const override { return gpu::device_name(); }

    std::vector<double> autocorrelation(const int64_t* stream, size_t count,
                                        uint32_t max_lag) const override {
        if (!stream || count == 0 || max_lag > 32) return {};
        return gpu::autocorrelation(scale_to_int32(stream, count), max_lag);
    }

    std::vector<uint32_t> candidate_energy(
        const int64_t* stream, size_t count,
        const std::vector<std::vector<float>>& candidates,
        uint32_t order) const override {
        if (!stream || count == 0 || candidates.empty() || order == 0 ||
            order > 32)
            return {};
        std::vector<Candidate> gpu_candidates;
        gpu_candidates.reserve(candidates.size());
        for (const auto& coeffs : candidates) {
            Candidate candidate;
            candidate.coeffs.assign(order, 0.0f);
            for (uint32_t i = 0; i < order && i < coeffs.size(); ++i)
                candidate.coeffs[i] = coeffs[i];
            gpu_candidates.push_back(std::move(candidate));
        }
        return gpu::candidate_energy(scale_to_int32(stream, count),
                                     gpu_candidates, order);
    }
};

} // namespace

std::shared_ptr<const SearchAccelerator> make_gpu_accelerator() {
    if (!available()) return nullptr;
    return std::make_shared<GpuAccelerator>();
}

} // namespace flitzsound::gpu
