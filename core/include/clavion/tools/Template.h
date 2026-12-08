// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Pattern.h"

#include <string>
#include <vector>

namespace clv {

/** A score used as a pattern by the Quantizer (groove), Chopper and Arpeggiator.
    Conventions (SPEC TC-5), colours are 0-based:
    - key 60 (C5) = no transposition, 61 = +1 semitone, ...;
    - colour 4 ("blue"): region left unchopped;
    - colour 12 ("yellow"): only sets the pattern length, never sounds.
    All presets shipped with Clavion are original. */
struct Template
{
    std::string name;
    Tick length = kPPQ;
    std::vector<Note> notes; // sorted by start

    /** Effective length: the end of a yellow note if any, else `length`. */
    Tick effectiveLength() const noexcept;
};

inline constexpr std::uint8_t kTemplateBlue = 4;
inline constexpr std::uint8_t kTemplateYellow = 12;

/** Builds a template from any score (e.g. an imported .mid). Starts are made
    relative to the first note; length = last end rounded up to a beat. */
Template templateFromPattern(const Pattern& p, std::string name);

const std::vector<Template>& grooveTemplates();
const std::vector<Template>& chopPatterns();
const std::vector<Template>& arpPatterns();

} // namespace clv
