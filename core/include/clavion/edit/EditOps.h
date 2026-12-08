// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/edit/Selection.h"
#include "clavion/model/Pattern.h"

#include <cstdint>
#include <string>
#include <vector>

namespace clv {

using Ids = std::vector<NoteId>;

// ---------------------------------------------------------------------------
// Note properties shown in the event lane (SPEC PR-PROP)
// ---------------------------------------------------------------------------
enum class NoteProperty : std::uint8_t
{
    Velocity, Pan, Release, ModX, ModY, FineTune, Repeats,
    Count
};

const char* propertyName(NoteProperty p) noexcept;
bool isBipolar(NoteProperty p) noexcept;          // drawn from a centre line
float getNormalized(const Note& n, NoteProperty p) noexcept;
void setNormalized(Note& n, NoteProperty p, float v) noexcept;
float defaultNormalized(NoteProperty p) noexcept;
std::string formatProperty(NoteProperty p, float normalized); // "Velocity - 92%", "Fine pitch - +540 cents"

void setProperty(Pattern& p, const Ids& ids, NoteProperty prop, float normalized);

// ---------------------------------------------------------------------------
// Edit menu (SPEC PR-EDIT)
// ---------------------------------------------------------------------------
void moveNotes(Pattern& p, const Ids& ids, Tick dt, int dkey);
void transpose(Pattern& p, const Ids& ids, int semitones);
void shiftTime(Pattern& p, const Ids& ids, Tick delta);

/** Moves starts by delta, wrapping inside [rangeStart, rangeEnd). */
void rotate(Pattern& p, const Ids& ids, Tick delta, Tick rangeStart, Tick rangeEnd);

/** Interval used by Duplicate: span of the notes rounded up to `grid`. */
Tick duplicateInterval(const Pattern& p, const Ids& ids, Tick grid);

/** Copies the notes `interval` later. Returns the ids of the copies. */
Ids duplicate(Pattern& p, const Ids& ids, Tick interval);

void deleteNotes(Pattern& p, const Ids& ids);
void discardLengths(Pattern& p, const Ids& ids, Tick minLength);
void setMuted(Pattern& p, const Ids& ids, bool muted);
void toggleMuted(Pattern& p, const Ids& ids);
void setColor(Pattern& p, const Ids& ids, std::uint8_t color);
void snapKeysToScale(Pattern& p, const Ids& ids, int root, int type);

/** Notes starting at or after `at` move right by `length`. */
void insertSpace(Pattern& p, Tick at, Tick length);
/** Slices notes crossing `at`, then inserts space. */
void sliceAndInsertSpace(Pattern& p, Tick at, Tick length);
/** Removes notes starting in [at, at+length) and moves later notes left. */
void deleteSpace(Pattern& p, Tick at, Tick length);

/** Splits each note that strictly contains `at`. Returns the new right parts. */
Ids sliceNotes(Pattern& p, const Ids& ids, Tick at);
/** Slice tool: splits every note crossing `at` whose key is in [keyLo, keyHi]. */
Ids sliceAt(Pattern& p, Tick at, int keyLo, int keyHi);
/** Slices and deletes the shorter part (Right-Shift + right-click). */
void sliceDeleteSmallest(Pattern& p, Tick at, int keyLo, int keyHi);

// ---------------------------------------------------------------------------
// Select menu (SPEC PR-SEL)
// ---------------------------------------------------------------------------
Ids selectAll(const Pattern& p);
Ids selectInRect(const Pattern& p, Tick t0, Tick t1, int keyLo, int keyHi);
Ids selectTimeRange(const Pattern& p, Tick t0, Tick t1);
Ids selectKeyRange(const Pattern& p, int keyLo, int keyHi);
Ids selectInvert(const Pattern& p, const Selection& s);
Ids selectByColor(const Pattern& p, std::uint8_t color);
Ids selectMuted(const Pattern& p);
/** Notes starting off the grid or on odd grid steps ("swung" notes). [?] */
Ids selectOdd(const Pattern& p, Tick grid);
/** All but the lowest note of every group of overlapping notes. */
Ids selectOverlapping(const Pattern& p);
/** All but the lowest note of every group of identical (start, length) notes. */
Ids selectStacked(const Pattern& p);
/** Adds one random unselected note (deterministic for a given seed). */
Ids selectOneMoreAtRandom(const Pattern& p, const Selection& s, std::uint32_t seed);

// ---------------------------------------------------------------------------
// Groups (SPEC PR-GRP)
// ---------------------------------------------------------------------------
std::uint32_t nextFreeGroup(const Pattern& p);
void groupNotes(Pattern& p, const Ids& ids);
void ungroupNotes(Pattern& p, const Ids& ids);
/** Expands ids to every note sharing their groups. */
Ids expandToGroups(const Pattern& p, const Ids& ids);

// ---------------------------------------------------------------------------
// Quick tools (SPEC PR-TOOLS)
// ---------------------------------------------------------------------------
/** Merges touching notes (end == next start) of the same key and colour. */
void glue(Pattern& p, const Ids& ids);
/** Splits notes at every multiple of `grid` strictly inside them. */
Ids quickChop(Pattern& p, const Ids& ids, Tick grid);
/** Rounds starts (and ends unless startOnly) to `grid`. Length >= grid. */
void quickQuantize(Pattern& p, const Ids& ids, Tick grid, bool startOnly);

} // namespace clv
