// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/tools/Tools.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>

namespace clv {

namespace {

float lerp(float a, float b, float t) noexcept { return a + (b - a) * std::clamp(t, 0.0f, 1.0f); }

Tick scaled(Tick t, double f) noexcept { return static_cast<Tick>(std::llround(static_cast<double>(t) * f)); }

std::vector<Note> takeNotes(Pattern& p, const Ids& ids)
{
    std::vector<Note> out;
    for (auto id : ids)
        if (const auto* n = p.find(id))
        {
            out.push_back(*n);
            p.remove(id);
        }
    return out;
}

/** -1..1 curve warp; t > 0 makes the curve rise fast first (accelerating strum). */
double warp(double x, double tension) noexcept
{
    x = std::clamp(x, 0.0, 1.0);
    const double k = 1.0 + 3.0 * std::abs(tension);
    return tension >= 0.0 ? std::pow(x, 1.0 / k) : std::pow(x, k);
}

} // namespace

void mixLevels(Note& n, const Note& pat, const LevelAmounts& a) noexcept
{
    n.velocity = lerp(n.velocity, pat.velocity, a.velocity);
    n.pan = lerp(n.pan, pat.pan, a.pan);
    n.release = lerp(n.release, pat.release, a.release);
    n.modX = lerp(n.modX, pat.modX, a.modX);
    n.modY = lerp(n.modY, pat.modY, a.modY);
    n.fineTune = static_cast<std::int16_t>(std::lround(lerp(n.fineTune, pat.fineTune, a.pitch)));
}

double timeMultiplier(int index) noexcept
{
    static constexpr double table[] = { 0.25, 1.0 / 3.0, 0.5, 1.0, 2.0, 3.0, 4.0 };
    return table[std::clamp(index, -3, 3) + 3];
}

// ---------------------------------------------------------------------------
// Quantize
// ---------------------------------------------------------------------------
namespace {

struct Target
{
    Tick tick = 0;
    const Note* source = nullptr; // template note, if any
    Tick cell = 1;
};

Target nearestStart(Tick t, const QuantizeParams& q, bool useEnds)
{
    if (q.groove == nullptr || q.groove->notes.empty())
    {
        const Tick g = std::max<Tick>(1, q.grid);
        return { ((t + g / 2) / g) * g, nullptr, g };
    }

    const Tick L = q.groove->effectiveLength();
    std::size_t sounding = 0;
    for (const auto& n : q.groove->notes)
        sounding += n.color == kTemplateYellow ? 0 : 1;

    Target best;
    best.cell = std::max<Tick>(1, L / static_cast<Tick>(std::max<std::size_t>(1, sounding)));
    Tick bestDist = -1;
    const Tick cycle = t / L;
    for (Tick c = cycle - 1; c <= cycle + 1; ++c)
        for (const auto& n : q.groove->notes)
        {
            if (n.color == kTemplateYellow)
                continue;
            const Tick point = c * L + (useEnds ? n.end() : n.start);
            if (point < 0)
                continue;
            const Tick d = std::llabs(point - t);
            if (bestDist < 0 || d < bestDist)
            {
                bestDist = d;
                best.tick = point;
                best.source = &n;
            }
        }
    return best;
}

bool within(Tick t, const Target& target, float sensitivity) noexcept
{
    const double threshold = std::clamp(sensitivity, 0.0f, 1.0f) * static_cast<double>(target.cell) / 2.0;
    return static_cast<double>(std::llabs(target.tick - t)) <= threshold + 1e-9 && sensitivity > 0.0f;
}

} // namespace

void quantize(Pattern& p, const Ids& ids, const QuantizeParams& q)
{
    for (auto id : ids)
    {
        const auto* src = p.find(id);
        if (src == nullptr)
            continue;
        Note n = *src;
        const Tick start = n.start;
        const Tick end = n.end();

        const Target ts = nearestStart(start, q, false);
        Tick newStart = start;
        if (within(start, ts, q.sensitivity))
            newStart = start + scaled(ts.tick - start, q.start);

        Tick newLength = n.length;
        switch (q.mode)
        {
            case QuantizeMode::QuantizeDuration:
            {
                Tick target;
                if (ts.source != nullptr)
                    target = ts.source->length;
                else
                {
                    const Tick g = std::max<Tick>(1, q.grid);
                    target = std::max(g, ((n.length + g / 2) / g) * g);
                }
                newLength = n.length + scaled(target - n.length, q.duration);
                break;
            }
            case QuantizeMode::QuantizeEndTime:
            {
                const Target te = nearestStart(end, q, ts.source != nullptr);
                Tick newEnd = end;
                if (within(end, te, q.sensitivity))
                    newEnd = end + scaled(te.tick - end, q.duration);
                newLength = newEnd - newStart;
                break;
            }
            case QuantizeMode::LeaveDuration: break;
            case QuantizeMode::LeaveEndTime: newLength = end - newStart; break;
        }

        n.start = std::max<Tick>(0, newStart);
        n.length = std::max<Tick>(1, newLength);
        if (ts.source != nullptr)
            mixLevels(n, *ts.source, q.levels);
        p.update(n);
    }
}

// ---------------------------------------------------------------------------
// Chop
// ---------------------------------------------------------------------------
Ids chop(Pattern& p, const Ids& ids, const ChopParams& c)
{
    Ids out;
    if (c.pattern == nullptr || c.pattern->notes.empty())
        return out;

    const double f = timeMultiplier(c.timeMul);
    const Tick L = std::max<Tick>(1, scaled(c.pattern->effectiveLength(), f));

    for (const auto& n : takeNotes(p, ids))
    {
        const std::uint32_t group = c.groupNotes ? nextFreeGroup(p) : n.group;
        const Tick first = c.absolute ? (n.start / L) * L : n.start;

        for (Tick base = first; base < n.end(); base += L)
            for (const auto& t : c.pattern->notes)
            {
                if (t.color == kTemplateYellow)
                    continue;
                const Tick s = std::max(base + scaled(t.start, f), n.start);
                const Tick e = std::min(base + scaled(t.end(), f), n.end());
                if (e <= s)
                    continue;

                Note piece = n;
                piece.id = kInvalidNoteId;
                piece.start = s;
                piece.length = e - s;
                piece.group = group;
                if (t.color != kTemplateBlue)
                {
                    piece.key = static_cast<std::uint8_t>(std::clamp(n.key + (t.key - 60), 0, kMaxKey));
                    mixLevels(piece, t, c.levels);
                }
                out.push_back(p.add(piece));
            }
    }
    return out;
}

// ---------------------------------------------------------------------------
// Arpeggiate
// ---------------------------------------------------------------------------
namespace {

std::vector<int> arpSequence(std::vector<int> keys, int range, ArpOrder mode)
{
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());

    std::vector<int> up;
    for (int o = 0; o < std::max(1, range); ++o)
        for (int k : keys)
            up.push_back(k + 12 * o);

    switch (mode)
    {
        case ArpOrder::Normal: return up;
        case ArpOrder::Flip: std::reverse(up.begin(), up.end()); return up;
        case ArpOrder::Alternate:
        {
            std::vector<int> seq = up;
            for (std::size_t i = up.size() >= 2 ? up.size() - 2 : 0; i > 0; --i)
                seq.push_back(up[i]);
            return seq;
        }
    }
    return up;
}

} // namespace

Ids arpeggiate(Pattern& p, const Ids& ids, const ArpParams& a)
{
    Ids out;
    if (a.pattern == nullptr || a.pattern->notes.empty())
        return out;

    std::map<Tick, std::vector<Note>> chords;
    for (const auto& n : takeNotes(p, ids))
        chords[n.start].push_back(n);

    const double f = timeMultiplier(a.timeMul);
    const Tick patLen = a.pattern->effectiveLength();
    const Tick L = std::max<Tick>(1, scaled(patLen, f));

    // A note spanning the whole template holds the chord, but only when other
    // notes play steps; a lone full-length note is itself one step.
    const auto isHold = [&](const Note& t) { return t.start == 0 && t.end() >= patLen; };
    const bool hasSteps = std::any_of(a.pattern->notes.begin(), a.pattern->notes.end(),
                                      [&](const Note& t) { return t.color != kTemplateYellow && ! isHold(t); });

    for (auto& [start, notes] : chords)
    {
        Tick minEnd = notes.front().end(), maxEnd = 0;
        std::vector<int> keys;
        for (const auto& n : notes)
        {
            minEnd = std::min(minEnd, n.end());
            maxEnd = std::max(maxEnd, n.end());
            keys.push_back(n.key);
        }
        const Tick limit = a.sync == ArpSync::Chord ? minEnd : maxEnd;
        const std::uint32_t group = a.groupNotes ? nextFreeGroup(p) : notes.front().group;

        const auto source = [&](int key) -> const Note& {
            for (const auto& n : notes)
                if (n.key % 12 == ((key % 12) + 12) % 12)
                    return n;
            return notes.front();
        };

        const auto seq = arpSequence(keys, std::clamp(a.range, 1, 4), a.patternMode == ArpOrder::Flip ? ArpOrder::Flip : a.rangeMode);
        std::size_t stepIndex = 0;
        int rep = 0;

        for (Tick base = start; base < limit; base += L, ++rep)
        {
            const bool reverse = a.patternMode == ArpOrder::Alternate && (rep % 2 == 1);
            for (const auto& t : a.pattern->notes)
            {
                if (t.color == kTemplateYellow)
                    continue;
                const Tick s = base + scaled(t.start, f);
                if (s >= limit)
                    break;

                const bool sustained = hasSteps && isHold(t);
                if (sustained)
                {
                    for (const auto& cn : notes)
                    {
                        Note held = cn;
                        held.id = kInvalidNoteId;
                        held.start = s;
                        held.length = std::max<Tick>(1, std::min(s + L, std::min(limit, cn.end())) - s);
                        held.group = group;
                        mixLevels(held, t, a.levels);
                        out.push_back(p.add(held));
                    }
                    continue;
                }

                const std::size_t i = stepIndex++ % seq.size();
                const int key = seq[reverse ? seq.size() - 1 - i : i] + (t.key - 60);
                if (key < 0 || key > kMaxKey)
                    continue;

                Note n = source(key);
                n.id = kInvalidNoteId;
                n.key = static_cast<std::uint8_t>(key);
                n.start = s;
                const Tick len = std::max<Tick>(1, scaled(t.length, f * std::clamp(a.gate, 0.01f, 1.0f)));
                n.length = std::max<Tick>(1, std::min(s + len, limit) - s);
                n.group = group;
                mixLevels(n, t, a.levels);
                out.push_back(p.add(n));
            }
            if (a.sync == ArpSync::Time)
                break;
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// Strum
// ---------------------------------------------------------------------------
void strum(Pattern& p, const Ids& ids, const StrumParams& s)
{
    std::map<Tick, std::vector<Note>> chords;
    for (auto id : ids)
        if (const auto* n = p.find(id))
            chords[n->start].push_back(*n);

    int chordIndex = 0;
    std::vector<std::vector<Note>*> processed;
    for (auto& [start, notes] : chords)
    {
        if (notes.size() < 2)
            continue;

        bool lowToHigh = s.time >= 0.0f;
        if (s.alternate && (chordIndex % 2 == 1))
            lowToHigh = ! lowToHigh;
        ++chordIndex;

        std::sort(notes.begin(), notes.end(), [&](const Note& a, const Note& b) {
            return lowToHigh ? a.key < b.key : a.key > b.key;
        });

        const double span = std::abs(static_cast<double>(s.time)) * static_cast<double>(s.maxSpan);
        const std::size_t count = notes.size();
        for (std::size_t i = 0; i < count; ++i)
        {
            Note& n = notes[i];
            const double x = static_cast<double>(i) / static_cast<double>(count - 1);
            const Tick originalEnd = n.end();

            if (s.startOn)
            {
                double offset = span * warp(x, s.timeTension);
                if (s.triggerAhead)
                    offset -= span / 2.0;
                n.start = std::max<Tick>(0, start + static_cast<Tick>(std::llround(offset)));
                if (s.preserveEnd)
                    n.length = std::max<Tick>(1, originalEnd - n.start);

                const double v = warp(x, s.velocityTension) * std::abs(static_cast<double>(s.velocity));
                n.velocity = s.velocity >= 0.0f ? static_cast<float>(n.velocity * (1.0 - v))
                                                : static_cast<float>(n.velocity + (1.0 - n.velocity) * v);
            }

            if (s.endOn)
            {
                const double shift = s.endTime * static_cast<double>(s.maxSpan) * warp(x, s.endTension);
                n.length = std::max<Tick>(1, n.length + static_cast<Tick>(std::llround(shift)));
            }
        }
        processed.push_back(&notes);
    }

    if (s.chopChords)
        for (std::size_t c = 1; c < processed.size(); ++c)
        {
            const Tick nextStart = std::min_element(processed[c]->begin(), processed[c]->end(),
                                                    [](const Note& a, const Note& b) { return a.start < b.start; })->start;
            for (auto& prev : *processed[c - 1])
                if (prev.end() > nextStart && prev.start < nextStart)
                    prev.length = nextStart - prev.start;
        }

    for (auto* chord : processed)
        for (const auto& n : *chord)
            p.update(n);
}

// ---------------------------------------------------------------------------
// Flip
// ---------------------------------------------------------------------------
void flip(Pattern& p, const Ids& ids, const FlipParams& f)
{
    std::vector<Note> notes;
    for (auto id : ids)
        if (const auto* n = p.find(id))
            notes.push_back(*n);
    if (notes.empty())
        return;

    Tick lo = notes.front().start, hi = 0, maxStart = 0;
    int keyLo = kMaxKey, keyHi = 0;
    for (const auto& n : notes)
    {
        lo = std::min(lo, n.start);
        hi = std::max(hi, n.end());
        maxStart = std::max(maxStart, n.start);
        keyLo = std::min<int>(keyLo, n.key);
        keyHi = std::max<int>(keyHi, n.key);
    }

    for (auto& n : notes)
    {
        if (f.horizontal)
            n.start = f.preserveStartTimes ? lo + maxStart - n.start : lo + hi - n.end();
        if (f.vertical)
            n.key = static_cast<std::uint8_t>(keyLo + keyHi - n.key);
        p.update(n);
    }
}

} // namespace clv
