// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Pattern.h"

#include <cstdint>
#include <vector>

namespace clv {

/** Order of events that share a tick. */
enum class RenderEventType : std::uint8_t
{
    NoteOff     = 0, // first: retrigger-safe
    Control     = 1, // pitch bend / CC that must precede the note-on
    NoteOn      = 2,
    PostControl = 3, // channel pressure after the note-on (MPE)
};

/** One pre-computed MIDI event inside the loop [0, loopLength].
    A note-off may sit exactly at loopLength: the scheduler plays it at the
    start of the next cycle, before that cycle's note-ons. */
struct RenderEvent
{
    Tick            tick   = 0;
    RenderEventType type   = RenderEventType::NoteOn;
    std::uint8_t    status = 0x90; // full status byte (type | channel)
    std::uint8_t    data1  = 0;
    std::uint8_t    data2  = 0;

    std::uint8_t channel() const noexcept { return static_cast<std::uint8_t>(status & 0x0f); }
    std::uint8_t key() const noexcept { return data1; }
    std::uint8_t value() const noexcept { return data2; }
};

/** Immutable, sorted list of events built off the audio thread. */
struct RenderList
{
    std::uint64_t generation = 0; // bumped by the publisher on every rebuild
    Tick loopLength = ticksPerBar();
    std::vector<RenderEvent> events; // sorted by (tick, type, status, data1)
};

enum class OutputMode : std::uint8_t
{
    Plain = 0, // one MIDI channel; pan / fine pitch / mods not sent per note
    Mpe   = 1, // MPE lower zone: master ch 1, members ch 2..16
    MonoBend = 2, // one channel; slides, porta and fine pitch as channel pitch bend
                  // (any instrument that follows pitch bend; one gliding note at a time)
};

struct RenderOptions
{
    OutputMode   mode        = OutputMode::Plain;
    std::uint8_t midiChannel = 0;  // Plain and MonoBend, 0..15
    int          mpeBendRange = 48; // semitones: MPE members, or the channel in MonoBend
    std::uint8_t ccModX      = 74; // MPE "timbre" / brightness
    std::uint8_t ccModY      = 71; // Plain mode only (MPE uses channel pressure)
    std::uint8_t ccPan       = 10;
    bool         plainSendsControllers = false; // Plain: send CC pan/modX/modY before each note
};

/** Builds the event list.
    - muted notes, keys above 127 and notes after the loop end are skipped;
    - notes are cut at the loop end;
    - repeats are expanded into retriggered notes;
    - slide notes do not sound: in MPE and MonoBend they bend the notes of
      their colour that they overlap; porta notes glide from the previous
      note. Plain mode has no bends. */
RenderList buildRenderList(const Pattern& pattern, const RenderOptions& options = {});

std::uint8_t velocityToMidi(float velocity) noexcept;
std::uint8_t releaseToMidi(float release) noexcept;
std::uint8_t unitToMidi(float value) noexcept;

/** Length in ticks of one repeat subdivision (FL "repeats" 1..14). 0 for none. */
Tick repeatLength(int repeats) noexcept;

/** 14-bit pitch-bend value for a bend in semitones, given the bend range. */
int pitchBendValue(double semitones, int rangeSemitones) noexcept;

} // namespace clv
