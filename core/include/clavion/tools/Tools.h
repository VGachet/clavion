// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/edit/EditOps.h"
#include "clavion/tools/Template.h"

namespace clv {

/** Per-property mix amounts (0 = keep the original, 1 = take the pattern's value). */
struct LevelAmounts
{
    float velocity = 0.0f;
    float pan = 0.0f;
    float release = 0.0f;
    float modX = 0.0f;
    float modY = 0.0f;
    float pitch = 0.0f;

    void setAll(float v) noexcept { velocity = pan = release = modX = modY = pitch = v; }
};

/** Mixes the note's properties towards the pattern note's. */
void mixLevels(Note& n, const Note& pattern, const LevelAmounts& amounts) noexcept;

/** Time multiplier steps shared by Chopper and Arpeggiator, index -3..3:
    1/4x, 1/3x (faster) ... 1x ... 2x, 3x, 4x (slower). [?] exact FL steps */
double timeMultiplier(int index) noexcept;

// ---------------------------------------------------------------------------
// Quantizer (Alt+Q) — SPEC Q-2..Q-6
// ---------------------------------------------------------------------------
enum class QuantizeMode : std::uint8_t { QuantizeDuration, QuantizeEndTime, LeaveDuration, LeaveEndTime };

struct QuantizeParams
{
    Tick grid = kPPQ / 4;               // used when no groove template
    const Template* groove = nullptr;   // template starts/ends become the grid
    float start = 1.0f;                 // 0 original .. 1 quantized          [?] FL default
    float sensitivity = 1.0f;           // 0 nothing .. 1 everything within half a cell
    float duration = 1.0f;              // 0 original .. 1 quantized
    QuantizeMode mode = QuantizeMode::LeaveDuration;
    LevelAmounts levels;                // only with a groove template
};

void quantize(Pattern& p, const Ids& ids, const QuantizeParams& params);

// ---------------------------------------------------------------------------
// Chopper (Alt+U) — SPEC C-2..C-4
// ---------------------------------------------------------------------------
struct ChopParams
{
    const Template* pattern = nullptr; // required
    int timeMul = 0;                   // -3..3, see timeMultiplier()
    bool absolute = true;              // aligned to the grid (true) or to each note start
    bool groupNotes = false;
    LevelAmounts levels;
};

/** Replaces each note by the pieces of the pattern that fall inside it. Returns new ids. */
Ids chop(Pattern& p, const Ids& ids, const ChopParams& params);

// ---------------------------------------------------------------------------
// Arpeggiator (Alt+A) — SPEC A-1..A-7
// ---------------------------------------------------------------------------
enum class ArpOrder : std::uint8_t { Normal, Flip, Alternate };
enum class ArpSync : std::uint8_t { Time, Block, Chord };

struct ArpParams
{
    const Template* pattern = nullptr; // required
    ArpOrder patternMode = ArpOrder::Normal;
    int timeMul = 0;                   // -3..3
    int range = 1;                     // octaves, 1..4
    ArpOrder rangeMode = ArpOrder::Normal;
    ArpSync sync = ArpSync::Block;
    float gate = 1.0f;                 // 0.05..1 of each step
    LevelAmounts levels;
    bool groupNotes = false;
};

Ids arpeggiate(Pattern& p, const Ids& ids, const ArpParams& params);

// ---------------------------------------------------------------------------
// Strum (Alt+S) — SPEC SR-1..SR-5
// ---------------------------------------------------------------------------
struct StrumParams
{
    bool startOn = true;
    float time = 0.25f;          // -1..1 of maxSpan; > 0 low to high, < 0 high to low
    float timeTension = 0.0f;    // -1..1 (> 0 accelerates)
    float velocity = 0.0f;       // -1..1 (> 0 velocity decreases along the strum)
    float velocityTension = 0.0f;
    bool preserveEnd = false;
    bool triggerAhead = false;
    bool endOn = false;
    float endTime = 0.0f;        // -1..1 of maxSpan
    float endTension = 0.0f;
    bool chopChords = false;
    bool alternate = false;
    Tick maxSpan = kPPQ;         // [?] time of a full-scale strum
};

/** A chord = at least two target notes sharing the same start. */
void strum(Pattern& p, const Ids& ids, const StrumParams& params);

// ---------------------------------------------------------------------------
// Flip (Alt+Y) — SPEC FL-1..FL-3
// ---------------------------------------------------------------------------
struct FlipParams
{
    bool horizontal = true;
    bool preserveStartTimes = false;
    bool vertical = false;
};

/** Mirrors the notes inside their own time span / key span. [?] FL axes */
void flip(Pattern& p, const Ids& ids, const FlipParams& params);

} // namespace clv
