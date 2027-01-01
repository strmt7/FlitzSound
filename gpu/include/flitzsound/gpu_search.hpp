#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace flitzsound::gpu {

// Encoder-search acceleration. The GPU only ranks predictor
// candidates by approximate residual energy; the CPU always verifies
// exact coded size before selection, and decoding never touches the
// GPU. If no Vulkan device is available, available() is false and
// callers use the CPU path unchanged.

struct Candidate {
    // Float coefficients (quantized q / 2^shift). Missing entries are zero;
    // entries past order are ignored. Used values must be finite and bounded.
    std::vector<float> coeffs;
};

bool available();
std::string device_name();
// Reports Vulkan's device type, not a physical GPU performance claim.
bool device_is_cpu();

// Approximate coded-bit energy per candidate over the stream.
// Returns empty vector when no device is available or shape/budget is invalid.
std::vector<uint32_t> candidate_energy(const std::vector<int32_t>& stream,
                                       const std::vector<Candidate>& candidates,
                                       uint32_t order);

// CPU reference with identical math, for verification and fallback.
std::vector<uint32_t> candidate_energy_cpu(const std::vector<int32_t>& stream,
                                           const std::vector<Candidate>& candidates,
                                           uint32_t order);

// Autocorrelation r[lag] = sum_{n>=lag} x[n] * x[n-lag] for
// lag = 0..max_lag (max_lag <= 32), the Toeplitz Gram row used to
// build OLS/LPC predictor candidates. Raw (un-normalized) sums as
// doubles. Returns empty vector when no device is available or
// max_lag > 32 or stream shape/budget is invalid.
std::vector<double> autocorrelation(const std::vector<int32_t>& stream,
                                    uint32_t max_lag = 32);

// CPU reference (long-double accumulation), for verification/fallback.
std::vector<double> autocorrelation_cpu(const std::vector<int32_t>& stream,
                                        uint32_t max_lag = 32);

} // namespace flitzsound::gpu
