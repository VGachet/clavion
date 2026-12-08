// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/model/Pattern.h"

#include <algorithm>
#include <cmath>
#include <tuple>

namespace clv {

namespace {

float clamp01(float v) noexcept
{
    if (! std::isfinite(v))
        return 0.5f;
    return std::clamp(v, 0.0f, 1.0f);
}

bool lessByPosition(const Note& a, const Note& b) noexcept
{
    return std::tie(a.start, a.key, a.id) < std::tie(b.start, b.key, b.id);
}

} // namespace

Note sanitized(Note n) noexcept
{
    n.start    = std::max<Tick>(0, n.start);
    n.length   = std::max<Tick>(1, n.length);
    n.key      = static_cast<std::uint8_t>(std::min<int>(n.key, kMaxKey));
    n.velocity = clamp01(n.velocity);
    n.release  = clamp01(n.release);
    n.pan      = clamp01(n.pan);
    n.modX     = clamp01(n.modX);
    n.modY     = clamp01(n.modY);
    n.fineTune = static_cast<std::int16_t>(std::clamp<int>(n.fineTune, -120, 120));
    n.color    = static_cast<std::uint8_t>(std::min<int>(n.color, 15));
    n.repeats  = static_cast<std::uint8_t>(std::min<int>(n.repeats, 14));
    return n;
}

bool operator==(const Note& a, const Note& b) noexcept
{
    return a.id == b.id && a.start == b.start && a.length == b.length && a.key == b.key
        && a.velocity == b.velocity && a.release == b.release && a.pan == b.pan
        && a.modX == b.modX && a.modY == b.modY && a.fineTune == b.fineTune
        && a.color == b.color && a.repeats == b.repeats && a.group == b.group
        && a.slide == b.slide && a.porta == b.porta && a.muted == b.muted;
}

void Pattern::setLength(Tick newLength) noexcept
{
    length_ = std::max(kMinLength, newLength);
}

NoteId Pattern::add(Note note)
{
    note = sanitized(note);

    if (note.id == kInvalidNoteId || find(note.id) != nullptr)
        note.id = nextId_;

    nextId_ = std::max(nextId_, note.id + 1);
    insertSorted(note);
    return note.id;
}

bool Pattern::remove(NoteId id)
{
    const auto it = std::find_if(notes_.begin(), notes_.end(),
                                 [id](const Note& n) { return n.id == id; });
    if (it == notes_.end())
        return false;

    notes_.erase(it);
    return true;
}

const Note* Pattern::find(NoteId id) const noexcept
{
    const auto it = std::find_if(notes_.begin(), notes_.end(),
                                 [id](const Note& n) { return n.id == id; });
    return it == notes_.end() ? nullptr : &*it;
}

bool Pattern::update(const Note& note)
{
    if (! remove(note.id))
        return false;

    insertSorted(sanitized(note));
    return true;
}

void Pattern::clear() noexcept
{
    notes_.clear();
}

void Pattern::insertSorted(const Note& note)
{
    const auto pos = std::upper_bound(notes_.begin(), notes_.end(), note, lessByPosition);
    notes_.insert(pos, note);
}

Pattern makeDemoPattern()
{
    Pattern p;
    p.setLength(ticksPerBar());

    constexpr std::uint8_t keys[] = { 60, 64, 67, 72, 67, 64, 60, 55 };
    const Tick eighth = kPPQ / 2;

    for (int i = 0; i < 8; ++i)
    {
        Note n;
        n.start  = eighth * i;
        n.length = eighth - kPPQ / 16; // slightly detached
        n.key    = keys[i];
        p.add(n);
    }

    return p;
}

} // namespace clv
