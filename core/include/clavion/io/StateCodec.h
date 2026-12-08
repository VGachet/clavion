// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/keys/Keys.h"
#include "clavion/model/Pattern.h"
#include "clavion/model/Scale.h"
#include "clavion/model/Snap.h"
#include "clavion/render/RenderList.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace clv {

enum class MarkerType : std::uint8_t { Normal = 0, PatternLength = 1, TimeSignature = 2, Key = 3 };

struct Marker
{
    Tick time = 0;
    std::string name;
    MarkerType type = MarkerType::Normal;
    bool operator==(const Marker&) const = default;
};

/** Everything the plugin stores in the host session (Live set). */
struct PluginState
{
    Pattern pattern;
    std::uint8_t midiChannel = 0;             // 0..15 (Plain mode)
    // v2
    OutputMode outputMode = OutputMode::Plain;
    std::uint8_t mpeBendRange = 48;
    ScaleSettings scale;
    std::uint8_t tsNumerator = 4;
    std::uint8_t tsDenominator = 4;
    SnapMode globalSnap = SnapMode::Step1;
    KeyboardLayout keyboardLayout = KeyboardLayout::Auto;
    std::vector<Marker> markers;
};

/** Versioned binary state, little-endian.
    v1: "CLVN" | u32 version | u8 midiChannel | i64 patternLength | u32 noteCount | notes...
    v2: v1 followed by: u8 outputMode | u8 bendRange | scale (5 x u8) | u8 tsNum | u8 tsDen
        | u8 globalSnap | u8 keyboardLayout | u32 markerCount | markers (i64 time, u8 type, u16 len, utf8)
    Every version keeps decoding the older ones (tests/core/StateCodecTests.cpp). */
inline constexpr std::uint32_t kStateVersion = 2;

std::vector<std::uint8_t> encodeState(const PluginState& state);
std::optional<PluginState> decodeState(const std::uint8_t* data, std::size_t size);

} // namespace clv
