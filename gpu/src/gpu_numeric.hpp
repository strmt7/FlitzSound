#pragma once

// Internal bounded numerical admission shared by the GPU adapter and
// CPU reference. Predictor proposals never control exact lossless decoding.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "flitzsound/gpu_search.hpp"

namespace flitzsound::gpu::detail {
inline constexpr size_t kMaxSamples = 1u << 20;
inline constexpr size_t kMaxCandidates = 4096;
inline constexpr uint64_t kMaxCandidateWork = UINT64_C(1) << 28;
inline constexpr float kMaxCoefficient = 2147483648.0f;

enum class ResultCategory { success, out_of_memory, device_lost, other };
enum class Ownership { pending, retire_complete, retire_refused, retain_unknown };
constexpr Ownership submission_ownership(ResultCategory r) noexcept {
    return r == ResultCategory::success ? Ownership::pending :
           r == ResultCategory::out_of_memory ? Ownership::retire_refused : Ownership::retain_unknown;
}
constexpr Ownership wait_ownership(ResultCategory r) noexcept {
    return r == ResultCategory::success ? Ownership::retire_complete :
           r == ResultCategory::device_lost ? Ownership::retire_refused : Ownership::retain_unknown;
}

inline uint64_t magnitude(int64_t v) noexcept {
    return v < 0 ? static_cast<uint64_t>(-(v + 1)) + 1u
                 : static_cast<uint64_t>(v);
}

inline bool stream_shape(size_t count, uint32_t max_lag) noexcept {
    return count != 0 && count <= kMaxSamples && max_lag <= 32;
}

inline bool candidate_shape(size_t count, size_t candidates, uint32_t order) noexcept {
    return stream_shape(count, order) && order != 0 && count > order &&
           candidates != 0 && candidates <= kMaxCandidates &&
           static_cast<uint64_t>(count - order) * candidates * order <= kMaxCandidateWork;
}

inline bool coefficients_ok(const std::vector<float>& coeffs, uint32_t order) noexcept {
    const size_t used = std::min<size_t>(order, coeffs.size());
    for (size_t i = 0; i < used; ++i)
        if (!std::isfinite(coeffs[i]) || std::fabs(coeffs[i]) > kMaxCoefficient)
            return false;
    return true;
}

inline bool candidate_input(size_t count, const std::vector<Candidate>& candidates,
                            uint32_t order) noexcept {
    if (!candidate_shape(count, candidates.size(), order)) return false;
    for (const auto& candidate : candidates)
        if (!coefficients_ok(candidate.coeffs, order)) return false;
    return true;
}

// With an admitted signed-32 input and |coefficient| <= 2^31, each
// product has magnitude <= 2^62. At most 32 products plus the
// sample (and float arithmetic rounding) stay below 2^68 in
// magnitude, with ample margin (the unrounded bound is about 2^67).
// A conservative rounded log2 upper bound is 68; the integer
// score plus one is in [1, 69] per sample. This
// is a conservative envelope, not a CPU/GPU equality claim.
inline bool candidate_energy_valid(const std::vector<uint32_t>& sums,
                                   size_t count, size_t candidates,
                                   uint32_t order) noexcept {
    if (!candidate_shape(count, candidates, order) || sums.size() != candidates)
        return false;
    const uint64_t terms = count - order;
    for (uint32_t sum : sums)
        if (sum < terms || sum > 69u * terms) return false;
    return true;
}

// The shader multiplies inputs pre-scaled to [-1,1], strides by
// 256 and reduces eight times. A 0.1% envelope exceeds the float
// accumulation roundoff across at most 4096 terms/lane; zero-term
// lags must be exactly zero. Do not feed impossible or nonfinite
// values into the predictor even when the dispatch completed.
inline bool correlation_sums_valid(const std::vector<float>& sums,
                                   size_t count, uint32_t max_lag) noexcept {
    if (!stream_shape(count, max_lag) || sums.size() != max_lag + 1 ||
        !std::isfinite(sums[0]) || sums[0] < 0.0f)
        return false;
    for (size_t lag = 0; lag < sums.size(); ++lag) {
        const size_t terms = lag < count ? count - lag : 0;
        if (!std::isfinite(sums[lag]) ||
            std::fabs(static_cast<double>(sums[lag])) > 1.001 * static_cast<double>(terms))
            return false;
    }
    return true;
}

inline std::vector<int32_t> scale_to_int32(const int64_t* stream, size_t count) {
    if (!stream || !stream_shape(count, 0)) return {};
    uint64_t peak = 0;
    for (size_t i = 0; i < count; ++i) peak = std::max(peak, magnitude(stream[i]));
    unsigned shift = 0;
    while ((peak >> shift) > static_cast<uint64_t>(INT32_MAX)) ++shift;
    std::vector<int32_t> out(count);
    for (size_t i = 0; i < count; ++i)
        out[i] = static_cast<int32_t>(stream[i] >> shift);
    return out;
}
} // namespace flitzsound::gpu::detail
