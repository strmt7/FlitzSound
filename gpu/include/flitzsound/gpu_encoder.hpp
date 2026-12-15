// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <memory>

#include "flitzsound/codec.hpp"

namespace flitzsound::gpu {

// Vulkan-backed SearchAccelerator for EncodeOptions::accelerator.
// Returns nullptr when no Vulkan compute device is available, in
// which case callers encode on the pure CPU path (byte-identical
// output). The accelerator only adds/nominates encoder candidates;
// exact coded-size selection stays on the CPU (docs/GPU.md).
std::shared_ptr<const SearchAccelerator> make_gpu_accelerator();

} // namespace flitzsound::gpu
