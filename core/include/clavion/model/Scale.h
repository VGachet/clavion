// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Pattern.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace clv {

/** A scale type: 12-bit mask of pitch classes relative to the root (bit 0 = root). */
struct ScaleType
{
    const char* name;
    std::uint16_t mask;
};

/** Standard scales (music theory, original table). Index 0 = chromatic. */
const std::vector<ScaleType>& scaleTypes();

struct ScaleSettings
{
    std::uint8_t root = 0;       // 0 = C
    std::uint8_t type = 1;       // index in scaleTypes(), 1 = Major
    bool snapNotes = false;      // "Snap PR notes to scale"
    bool snapInput = false;      // "Snap incoming MIDI" (typing keyboard / MIDI in)
    std::uint8_t shading = 0;    // 0 Default (none), 1 Black notes, 2 Auto (scale)
    bool operator==(const ScaleSettings&) const = default;
};

bool inScale(int key, int root, int type) noexcept;

/** Nearest key in the scale; ties go up. Chromatic returns the key unchanged. */
int snapToScale(int key, int root, int type) noexcept;

const char* pitchClassName(int pitchClass) noexcept; // "C", "C#", ...
std::string keyName(int key);                        // "C5" (60 = C5, FL convention)

struct DetectedScale
{
    int root = 0;
    int type = 1;
    double score = 0.0; // fraction of note duration inside the scale
};

/** Guesses root and type from note durations (Auto scale highlighting). */
DetectedScale detectScale(const Pattern& p);

} // namespace clv
