// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Note.h"
#include "clavion/model/Time.h"

#include <vector>

namespace clv {

/** A pattern: notes kept sorted by (start, key, id), plus a loop length.
    Not thread-safe: edited on the message thread only. The audio thread
    never sees a Pattern, only an immutable RenderList built from it. */
class Pattern
{
public:
    static constexpr Tick kMinLength = kPPQ / 4;

    Pattern() = default;

    Tick length() const noexcept { return length_; }
    void setLength(Tick newLength) noexcept;

    const std::vector<Note>& notes() const noexcept { return notes_; }
    std::size_t size() const noexcept { return notes_.size(); }
    bool empty() const noexcept { return notes_.empty(); }

    /** Adds a note (sanitized). Assigns a fresh id unless the note already
        carries one that is unused. Returns the id of the stored note. */
    NoteId add(Note note);

    bool remove(NoteId id);
    const Note* find(NoteId id) const noexcept;

    /** Replaces the note with the same id. Returns false if absent. */
    bool update(const Note& note);

    void clear() noexcept;

    NoteId nextId() const noexcept { return nextId_; }

private:
    void insertSorted(const Note& note);

    std::vector<Note> notes_;
    Tick length_ = ticksPerBar();
    NoteId nextId_ = 1;
};

/** The demo pattern used for the M0 routing test: a one-bar C major arpeggio. */
Pattern makeDemoPattern();

} // namespace clv
