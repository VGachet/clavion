// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Pattern.h"

#include <string>
#include <vector>

namespace clv {

/** Snap modes of the piano roll (SPEC PR-SNAP). */
enum class SnapMode : std::uint8_t
{
    Main,          // follows the global snap
    Line,          // nearest visible grid line (depends on zoom)
    Cell,          // start of the grid cell under the mouse
    None,          // no snap
    Step6, Step4, Step3, Step2, Step1,   // 1/6 .. 1 step (step = 1/16 note)
    Beat6, Beat4, Beat3, Beat2, Beat1,   // 1/6 .. 1 beat
    Bar,
    Events,        // existing note starts / ends
    Markers,       // time markers
};

struct SnapModeInfo
{
    SnapMode mode;
    const char* name;
};

const std::vector<SnapModeInfo>& snapModes();

/** Fixed grid size in ticks for absolute modes; 0 for None/Line/Cell/Events/Markers/Main. */
Tick snapGrid(SnapMode mode, int tsNumerator = 4, int tsDenominator = 4) noexcept;

/** Context needed to resolve relative modes. */
struct SnapContext
{
    SnapMode globalMode = SnapMode::Step1;  // value of "Main"
    Tick lineGrid = kPPQ / 4;               // visible grid line spacing (Line / Cell)
    int tsNumerator = 4, tsDenominator = 4;
    const Pattern* pattern = nullptr;       // Events
    std::vector<Tick> markers;              // Markers
};

/** Resolves Main to the global mode. */
SnapMode resolveMode(SnapMode mode, const SnapContext& ctx) noexcept;

/** Grid used for "length" style operations (quick quantize, chop, default lengths). */
Tick effectiveGrid(SnapMode mode, const SnapContext& ctx) noexcept;

/** Nearest snap point (used when moving / drawing). */
Tick snapNearest(Tick t, SnapMode mode, const SnapContext& ctx) noexcept;

/** Snap point at or before t (Cell behaviour, drawing a new note). */
Tick snapFloor(Tick t, SnapMode mode, const SnapContext& ctx) noexcept;

} // namespace clv
