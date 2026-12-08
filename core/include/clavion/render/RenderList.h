// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Pattern.h"

#include <cstdint>
#include <vector>

namespace clv {

enum class RenderEventType : std::uint8_t
{
    NoteOff = 0, // sorts before NoteOn at the same tick (retrigger-safe)
    NoteOn  = 1,
};

/** One pre-computed output event, positioned inside the loop [0, loopLength].
    A note-off may sit exactly at loopLength: the scheduler plays it at the
    start of the next cycle, before that cycle's note-ons. */
struct RenderEvent
{
    Tick            tick    = 0;
    RenderEventType type    = RenderEventType::NoteOn;
    std::uint8_t    channel = 0; // 0..15
    std::uint8_t    key     = 0; // 0..127
    std::uint8_t    value   = 0; // velocity (on) or release velocity (off)
};

/** Immutable, sorted list of events built off the audio thread.
    The audio thread only ever reads it. */
struct RenderList
{
    std::uint64_t generation = 0; // bumped by the publisher on every rebuild
    Tick loopLength = ticksPerBar();
    std::vector<RenderEvent> events; // sorted by (tick, type, channel, key)
};

struct RenderOptions
{
    std::uint8_t midiChannel = 0; // 0..15
};

/** Plain-MIDI rendering (mode "MIDI simple"):
    - muted notes and keys above 127 are skipped;
    - notes are cut at the loop end;
    - velocity 0..1 -> 1..127, release 0..1 -> 0..127. */
RenderList buildRenderList(const Pattern& pattern, const RenderOptions& options = {});

std::uint8_t velocityToMidi(float velocity) noexcept;
std::uint8_t releaseToMidi(float release) noexcept;

} // namespace clv
