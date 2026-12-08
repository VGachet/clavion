// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Pattern.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace clv {

/** Everything the plugin stores in the host session (Live set). */
struct PluginState
{
    Pattern pattern;
    std::uint8_t midiChannel = 0; // 0..15
};

/** Versioned binary state, little-endian.
    Layout v1:
      "CLVN" | u32 version | u8 midiChannel | i64 patternLength | u32 noteCount | notes...
    Every future version must keep decoding older ones (tests/core/StateCodecTests.cpp). */
inline constexpr std::uint32_t kStateVersion = 1;

std::vector<std::uint8_t> encodeState(const PluginState& state);
std::optional<PluginState> decodeState(const std::uint8_t* data, std::size_t size);

} // namespace clv
