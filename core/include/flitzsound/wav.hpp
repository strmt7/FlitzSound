// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <vector>

#include "flitzsound/codec.hpp"

namespace flitzsound {

// Minimal RIFF/WAVE integer-PCM reader/writer (fmt + data chunks, including
// WAVE_FORMAT_EXTENSIBLE channel masks). Float WAV is rejected for now:
// the lossless codec's first format version is integer PCM only.
AudioBuffer read_wav(const std::vector<uint8_t>& bytes);
std::vector<uint8_t> write_wav(const AudioBuffer& audio);

} // namespace flitzsound
