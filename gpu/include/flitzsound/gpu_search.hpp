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
    // Float coefficients (quantized q / 2^shift), size = order.
    std::vector<float> coeffs;
};

bool available();
std::string device_name();

// Approximate coded-bit energy per candidate over the stream.
// Returns empty vector when no device is available.
std::vector<uint32_t> candidate_energy(const std::vector<int32_t>& stream,
                                       const std::vector<Candidate>& candidates,
                                       uint32_t order);

// CPU reference with identical math, for verification and fallback.
std::vector<uint32_t> candidate_energy_cpu(const std::vector<int32_t>& stream,
                                           const std::vector<Candidate>& candidates,
                                           uint32_t order);

} // namespace flitzsound::gpu
