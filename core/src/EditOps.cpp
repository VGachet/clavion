// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/edit/EditOps.h"
#include "clavion/model/Scale.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <tuple>

namespace clv {

// ---------------------------------------------------------------------------
// Properties
// ---------------------------------------------------------------------------
const char* propertyName(NoteProperty p) noexcept
{
    switch (p)
    {
        case NoteProperty::Velocity: return "Velocity";
        case NoteProperty::Pan:      return "Panning";
        case NoteProperty::Release:  return "Release";
        case NoteProperty::ModX:     return "Mod X";
        case NoteProperty::ModY:     return "Mod Y";
        case NoteProperty::FineTune: return "Fine pitch";
        case NoteProperty::Repeats:  return "Repeats";
        default:                     return "";
    }
}

bool isBipolar(NoteProperty p) noexcept
{
    return p == NoteProperty::Pan || p == NoteProperty::FineTune || p == NoteProperty::ModX || p == NoteProperty::ModY;
}

float getNormalized(const Note& n, NoteProperty p) noexcept
{
    switch (p)
    {
        case NoteProperty::Velocity: return n.velocity;
        case NoteProperty::Pan:      return n.pan;
        case NoteProperty::Release:  return n.release;
        case NoteProperty::ModX:     return n.modX;
        case NoteProperty::ModY:     return n.modY;
        case NoteProperty::FineTune: return static_cast<float>(n.fineTune + 120) / 240.0f;
        case NoteProperty::Repeats:  return static_cast<float>(n.repeats) / 14.0f;
        default:                     return 0.0f;
    }
}

void setNormalized(Note& n, NoteProperty p, float v) noexcept
{
    v = std::clamp(v, 0.0f, 1.0f);
    switch (p)
    {
        case NoteProperty::Velocity: n.velocity = v; break;
        case NoteProperty::Pan:      n.pan = v; break;
        case NoteProperty::Release:  n.release = v; break;
        case NoteProperty::ModX:     n.modX = v; break;
        case NoteProperty::ModY:     n.modY = v; break;
        case NoteProperty::FineTune: n.fineTune = static_cast<std::int16_t>(std::lround(v * 240.0f) - 120); break;
        case NoteProperty::Repeats:  n.repeats = static_cast<std::uint8_t>(std::lround(v * 14.0f)); break;
        default: break;
    }
}

float defaultNormalized(NoteProperty p) noexcept
{
    Note n;
    return getNormalized(n, p);
}

std::string formatProperty(NoteProperty p, float v)
{
    static constexpr const char* repeatNames[] = { "off", "1/4", "1/8 dotted", "1/4 triplet", "1/8", "1/16 dotted",
                                                   "1/8 triplet", "1/16", "1/32 dotted", "1/16 triplet", "1/32",
                                                   "1/64 dotted", "1/32 triplet", "1/64", "1/64 triplet" };
    const auto pct = [](float x) { return std::to_string(static_cast<int>(std::lround(x * 100.0f))) + "%"; };
    const std::string name = propertyName(p);

    switch (p)
    {
        case NoteProperty::Pan:
        {
            const int c = static_cast<int>(std::lround((v - 0.5f) * 200.0f));
            if (c == 0) return name + " - centered";
            return name + " - " + std::to_string(std::abs(c)) + (c < 0 ? "% left" : "% right");
        }
        case NoteProperty::FineTune:
        {
            Note n;
            setNormalized(n, p, v);
            const int cents = n.fineTune * 10;
            return name + " - " + (cents > 0 ? "+" : "") + std::to_string(cents) + " cents";
        }
        case NoteProperty::Repeats:
        {
            Note n;
            setNormalized(n, p, v);
            return name + " - " + repeatNames[n.repeats];
        }
        default:
            return name + " - " + pct(v);
    }
}

void setProperty(Pattern& p, const Ids& ids, NoteProperty prop, float normalized)
{
    for (auto id : ids)
        if (const auto* n = p.find(id))
        {
            Note c = *n;
            setNormalized(c, prop, normalized);
            p.update(c);
        }
}

// ---------------------------------------------------------------------------
// Edit
// ---------------------------------------------------------------------------
namespace {

template <typename Fn>
void forEach(Pattern& p, const Ids& ids, Fn&& fn)
{
    for (auto id : ids)
        if (const auto* n = p.find(id))
        {
            Note c = *n;
            fn(c);
            p.update(c);
        }
}

Tick ceilTo(Tick v, Tick g) noexcept
{
    return g <= 1 ? v : ((v + g - 1) / g) * g;
}

} // namespace

void moveNotes(Pattern& p, const Ids& ids, Tick dt, int dkey)
{
    forEach(p, ids, [&](Note& n) {
        n.start = std::max<Tick>(0, n.start + dt);
        n.key = static_cast<std::uint8_t>(std::clamp(n.key + dkey, 0, kMaxKey));
    });
}

void transpose(Pattern& p, const Ids& ids, int semitones)
{
    moveNotes(p, ids, 0, semitones);
}

void shiftTime(Pattern& p, const Ids& ids, Tick delta)
{
    moveNotes(p, ids, delta, 0);
}

void rotate(Pattern& p, const Ids& ids, Tick delta, Tick rangeStart, Tick rangeEnd)
{
    const Tick span = rangeEnd - rangeStart;
    if (span <= 0)
        return;
    forEach(p, ids, [&](Note& n) {
        Tick rel = (n.start - rangeStart + delta) % span;
        if (rel < 0)
            rel += span;
        n.start = rangeStart + rel;
    });
}

Tick duplicateInterval(const Pattern& p, const Ids& ids, Tick grid)
{
    Tick lo = -1, hi = 0;
    for (auto id : ids)
        if (const auto* n = p.find(id))
        {
            lo = lo < 0 ? n->start : std::min(lo, n->start);
            hi = std::max(hi, n->end());
        }
    if (lo < 0)
        return 0;
    return std::max(grid, ceilTo(hi - lo, std::max<Tick>(1, grid)));
}

Ids duplicate(Pattern& p, const Ids& ids, Tick interval)
{
    std::vector<Note> copies;
    for (auto id : ids)
        if (const auto* n = p.find(id))
        {
            Note c = *n;
            c.id = kInvalidNoteId;
            c.start += interval;
            copies.push_back(c);
        }

    Ids out;
    for (auto& c : copies)
        out.push_back(p.add(c));
    return out;
}

void deleteNotes(Pattern& p, const Ids& ids)
{
    for (auto id : ids)
        p.remove(id);
}

void discardLengths(Pattern& p, const Ids& ids, Tick minLength)
{
    forEach(p, ids, [&](Note& n) { n.length = std::max<Tick>(1, minLength); });
}

void setMuted(Pattern& p, const Ids& ids, bool muted)
{
    forEach(p, ids, [&](Note& n) { n.muted = muted; });
}

void toggleMuted(Pattern& p, const Ids& ids)
{
    forEach(p, ids, [&](Note& n) { n.muted = ! n.muted; });
}

void setColor(Pattern& p, const Ids& ids, std::uint8_t color)
{
    forEach(p, ids, [&](Note& n) { n.color = static_cast<std::uint8_t>(std::min<int>(color, 15)); });
}

void snapKeysToScale(Pattern& p, const Ids& ids, int root, int type)
{
    forEach(p, ids, [&](Note& n) {
        n.key = static_cast<std::uint8_t>(std::clamp(snapToScale(n.key, root, type), 0, kMaxKey));
    });
}

void insertSpace(Pattern& p, Tick at, Tick length)
{
    Ids later;
    for (const auto& n : p.notes())
        if (n.start >= at)
            later.push_back(n.id);
    shiftTime(p, later, length);
}

void sliceAndInsertSpace(Pattern& p, Tick at, Tick length)
{
    sliceNotes(p, selectAll(p), at);
    insertSpace(p, at, length);
}

void deleteSpace(Pattern& p, Tick at, Tick length)
{
    Ids inside, later;
    for (const auto& n : p.notes())
    {
        if (n.start >= at && n.start < at + length)
            inside.push_back(n.id);
        else if (n.start >= at + length)
            later.push_back(n.id);
    }
    deleteNotes(p, inside);
    shiftTime(p, later, -length);
}

Ids sliceNotes(Pattern& p, const Ids& ids, Tick at)
{
    Ids added;
    for (auto id : ids)
    {
        const auto* n = p.find(id);
        if (n == nullptr || at <= n->start || at >= n->end())
            continue;

        Note left = *n;
        Note right = *n;
        left.length = at - n->start;
        right.id = kInvalidNoteId;
        right.start = at;
        right.length = n->end() - at;
        p.update(left);
        added.push_back(p.add(right));
    }
    return added;
}

Ids sliceAt(Pattern& p, Tick at, int keyLo, int keyHi)
{
    return sliceNotes(p, selectKeyRange(p, keyLo, keyHi), at);
}

void sliceDeleteSmallest(Pattern& p, Tick at, int keyLo, int keyHi)
{
    Ids crossing;
    for (const auto& n : p.notes())
        if (n.key >= keyLo && n.key <= keyHi && at > n.start && at < n.end())
            crossing.push_back(n.id);

    for (auto id : crossing)
    {
        const Note n = *p.find(id);
        const Ids right = sliceNotes(p, { id }, at);
        if (right.empty())
            continue;
        const bool leftSmaller = (at - n.start) < (n.end() - at);
        p.remove(leftSmaller ? id : right.front());
    }
}

// ---------------------------------------------------------------------------
// Select
// ---------------------------------------------------------------------------
Ids selectAll(const Pattern& p)
{
    Ids ids;
    ids.reserve(p.size());
    for (const auto& n : p.notes())
        ids.push_back(n.id);
    return ids;
}

Ids selectInRect(const Pattern& p, Tick t0, Tick t1, int keyLo, int keyHi)
{
    if (t1 < t0) std::swap(t0, t1);
    if (keyHi < keyLo) std::swap(keyLo, keyHi);
    Ids ids;
    for (const auto& n : p.notes())
        if (n.start < t1 && n.end() > t0 && n.key >= keyLo && n.key <= keyHi)
            ids.push_back(n.id);
    return ids;
}

Ids selectTimeRange(const Pattern& p, Tick t0, Tick t1)
{
    return selectInRect(p, t0, t1, 0, kMaxKey);
}

Ids selectKeyRange(const Pattern& p, int keyLo, int keyHi)
{
    if (keyHi < keyLo) std::swap(keyLo, keyHi);
    Ids ids;
    for (const auto& n : p.notes())
        if (n.key >= keyLo && n.key <= keyHi)
            ids.push_back(n.id);
    return ids;
}

Ids selectInvert(const Pattern& p, const Selection& s)
{
    Ids ids;
    for (const auto& n : p.notes())
        if (! s.contains(n.id))
            ids.push_back(n.id);
    return ids;
}

Ids selectByColor(const Pattern& p, std::uint8_t color)
{
    Ids ids;
    for (const auto& n : p.notes())
        if (n.color == color)
            ids.push_back(n.id);
    return ids;
}

Ids selectMuted(const Pattern& p)
{
    Ids ids;
    for (const auto& n : p.notes())
        if (n.muted)
            ids.push_back(n.id);
    return ids;
}

Ids selectOdd(const Pattern& p, Tick grid)
{
    Ids ids;
    if (grid <= 0)
        return ids;
    for (const auto& n : p.notes())
        if (n.start % grid != 0 || (n.start / grid) % 2 == 1)
            ids.push_back(n.id);
    return ids;
}

Ids selectOverlapping(const Pattern& p)
{
    std::set<NoteId> out;
    const auto& notes = p.notes();
    for (std::size_t i = 0; i < notes.size(); ++i)
        for (std::size_t j = i + 1; j < notes.size() && notes[j].start < notes[i].end(); ++j)
        {
            if (notes[j].start >= notes[i].end() || notes[i].start >= notes[j].end())
                continue;
            out.insert(notes[i].key > notes[j].key ? notes[i].id : notes[j].id);
        }
    return { out.begin(), out.end() };
}

Ids selectStacked(const Pattern& p)
{
    std::map<std::pair<Tick, Tick>, std::vector<const Note*>> groups;
    for (const auto& n : p.notes())
        groups[{ n.start, n.length }].push_back(&n);

    Ids ids;
    for (auto& [k, v] : groups)
    {
        if (v.size() < 2)
            continue;
        const auto lowest = std::min_element(v.begin(), v.end(), [](auto* a, auto* b) { return a->key < b->key; });
        for (auto* n : v)
            if (n != *lowest)
                ids.push_back(n->id);
    }
    return ids;
}

Ids selectOneMoreAtRandom(const Pattern& p, const Selection& s, std::uint32_t seed)
{
    Ids out = s.ids();
    Ids candidates = selectInvert(p, s);
    if (candidates.empty())
        return out;
    seed = seed * 1664525u + 1013904223u;
    out.push_back(candidates[seed % candidates.size()]);
    return out;
}

// ---------------------------------------------------------------------------
// Groups
// ---------------------------------------------------------------------------
std::uint32_t nextFreeGroup(const Pattern& p)
{
    std::uint32_t g = 0;
    for (const auto& n : p.notes())
        g = std::max(g, n.group);
    return g + 1;
}

void groupNotes(Pattern& p, const Ids& ids)
{
    const auto g = nextFreeGroup(p);
    forEach(p, ids, [&](Note& n) { n.group = g; });
}

void ungroupNotes(Pattern& p, const Ids& ids)
{
    forEach(p, ids, [&](Note& n) { n.group = 0; });
}

Ids expandToGroups(const Pattern& p, const Ids& ids)
{
    std::set<std::uint32_t> groups;
    std::set<NoteId> out(ids.begin(), ids.end());
    for (auto id : ids)
        if (const auto* n = p.find(id); n != nullptr && n->group != 0)
            groups.insert(n->group);
    if (groups.empty())
        return ids;
    for (const auto& n : p.notes())
        if (groups.count(n.group) != 0)
            out.insert(n.id);
    return { out.begin(), out.end() };
}

// ---------------------------------------------------------------------------
// Quick tools
// ---------------------------------------------------------------------------
void glue(Pattern& p, const Ids& ids)
{
    std::set<NoteId> target(ids.begin(), ids.end());
    bool merged = true;
    while (merged)
    {
        merged = false;
        for (const auto& a : p.notes())
        {
            if (target.count(a.id) == 0)
                continue;
            for (const auto& b : p.notes())
            {
                if (b.id == a.id || target.count(b.id) == 0)
                    continue;
                if (b.start == a.end() && b.key == a.key && b.color == a.color)
                {
                    Note m = a;
                    m.length += b.length;
                    const NoteId bid = b.id;
                    p.update(m);
                    p.remove(bid);
                    target.erase(bid);
                    merged = true;
                    break;
                }
            }
            if (merged)
                break;
        }
    }
}

Ids quickChop(Pattern& p, const Ids& ids, Tick grid)
{
    Ids added;
    if (grid <= 0)
        return added;
    for (auto id : ids)
    {
        NoteId current = id;
        while (true)
        {
            const auto* n = p.find(current);
            if (n == nullptr)
                break;
            const Tick cut = (n->start / grid + 1) * grid;
            if (cut >= n->end())
                break;
            const Ids right = sliceNotes(p, { current }, cut);
            if (right.empty())
                break;
            added.push_back(right.front());
            current = right.front();
        }
    }
    return added;
}

void quickQuantize(Pattern& p, const Ids& ids, Tick grid, bool startOnly)
{
    if (grid <= 1)
        return;
    const auto roundTo = [grid](Tick t) { return ((t + grid / 2) / grid) * grid; };
    forEach(p, ids, [&](Note& n) {
        const Tick start = roundTo(n.start);
        if (! startOnly)
            n.length = std::max(grid, roundTo(n.end()) - start);
        n.start = start;
    });
}

} // namespace clv
