// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Time.h"

#include <cstdint>

namespace clv {

using NoteId = std::uint32_t;
inline constexpr NoteId kInvalidNoteId = 0;

/** Highest key the editor accepts (FL Studio has 132 keys, 0..131).
    Keys above 127 are kept in the model but cannot be sent as MIDI. */
inline constexpr int kMaxKey = 131;
inline constexpr int kMaxMidiKey = 127;

/** One note and all of its per-note properties.
    Ranges follow the FL Studio piano roll scripting API (see SPEC_PARITE.md §4).
    Values marked [?] still have to be measured in FL Studio. */
struct Note
{
    NoteId        id       = kInvalidNoteId;
    Tick          start    = 0;
    Tick          length   = kPPQ / 4;
    std::uint8_t  key      = 60;    // 0..131, MIDI numbering (60 = middle C)
    float         velocity = 0.8f;  // 0..1  [?] default
    float         release  = 0.5f;  // 0..1  [?] default
    float         pan      = 0.5f;  // 0..1, 0.5 = centre
    float         modX     = 0.5f;  // 0..1  (FL "fcut")
    float         modY     = 0.5f;  // 0..1  (FL "fres")
    std::int16_t  fineTune = 0;     // -120..120, tenths of a semitone
    std::uint8_t  color    = 0;     // 0..15
    std::uint8_t  repeats  = 0;     // 0..14
    std::uint32_t group    = 0;     // 0 = no group
    bool          slide    = false;
    bool          porta    = false;
    bool          muted    = false;

    Tick end() const noexcept { return start + length; }
};

/** Clamp every property of a note to its legal range. */
Note sanitized(Note note) noexcept;

bool operator==(const Note& a, const Note& b) noexcept;

} // namespace clv
