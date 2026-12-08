// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/tools/Template.h"

#include <algorithm>
#include <initializer_list>

namespace clv {

Tick Template::effectiveLength() const noexcept
{
    for (const auto& n : notes)
        if (n.color == kTemplateYellow)
            return std::max<Tick>(1, n.end());
    return std::max<Tick>(1, length);
}

Template templateFromPattern(const Pattern& p, std::string name)
{
    Template t;
    t.name = std::move(name);
    if (p.empty())
        return t;

    const Tick first = p.notes().front().start;
    Tick last = 0;
    for (auto n : p.notes())
    {
        n.start -= first;
        last = std::max(last, n.end());
        t.notes.push_back(n);
    }
    t.length = std::max(kPPQ, ((last + kPPQ - 1) / kPPQ) * kPPQ);
    return t;
}

namespace {

struct Hit
{
    Tick start;
    Tick length;
    int key = 60;
    float velocity = 0.8f;
};

Template make(const char* name, Tick length, std::initializer_list<Hit> hits)
{
    Template t;
    t.name = name;
    t.length = length;
    NoteId id = 1;
    for (const auto& h : hits)
    {
        Note n;
        n.id = id++;
        n.start = h.start;
        n.length = h.length;
        n.key = static_cast<std::uint8_t>(h.key);
        n.velocity = h.velocity;
        t.notes.push_back(n);
    }
    std::sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    return t;
}

constexpr Tick Q = kPPQ;        // quarter
constexpr Tick E = kPPQ / 2;    // eighth
constexpr Tick S = kPPQ / 4;    // sixteenth
constexpr Tick T = kPPQ / 6;    // sixteenth triplet

} // namespace

const std::vector<Template>& grooveTemplates()
{
    // Swing grooves: off-beat 16ths pushed later (percent = position of the off-beat inside the 8th).
    static const std::vector<Template> t {
        make("Straight 16ths", E, { { 0, S }, { S, S } }),
        make("Straight 8ths", Q, { { 0, E }, { E, E } }),
        make("Swing 16ths 55%", E, { { 0, S }, { E * 55 / 100, E * 45 / 100 } }),
        make("Swing 16ths 60%", E, { { 0, S }, { E * 60 / 100, E * 40 / 100 } }),
        make("Swing 16ths 66% (triplet)", E, { { 0, S }, { E * 2 / 3, E / 3 } }),
        make("Swing 8ths 60%", Q, { { 0, E }, { Q * 60 / 100, Q * 40 / 100 } }),
        make("Swing 8ths 66% (triplet)", Q, { { 0, E }, { Q * 2 / 3, Q / 3 } }),
        make("Triplets 1/8", Q, { { 0, Q / 3 }, { Q / 3, Q / 3 }, { Q * 2 / 3, Q / 3 } }),
        make("Laid back 2 and 4", 4 * Q,
             { { 0, Q }, { Q + 20, Q - 20 }, { 2 * Q, Q }, { 3 * Q + 20, Q - 20 } }),
    };
    return t;
}

const std::vector<Template>& chopPatterns()
{
    static const std::vector<Template> t {
        make("Chop 1/16", S, { { 0, S } }),
        make("Chop 1/8", E, { { 0, E } }),
        make("Chop 1/16 staccato", S, { { 0, S / 2 } }),
        make("Chop 1/8 dotted", E * 3 / 2, { { 0, E * 3 / 2 } }),
        make("Chop triplets", Q, { { 0, Q / 3 }, { Q / 3, Q / 3 }, { Q * 2 / 3, Q / 3 } }),
        make("Gallop", E, { { 0, S / 2 }, { S / 2, S / 2 }, { S, S } }),
        make("Gate 3-3-2", 2 * Q, { { 0, S * 2 }, { S * 3, S * 2 }, { S * 6, S } }),
        make("Gate offbeat", Q, { { E, E } }),
        make("Stutter", Q, { { 0, S / 2 }, { S / 2, S / 2 }, { S, S / 2 }, { S * 3 / 2, S / 2 }, { E, E } }),
        make("Octave jump 1/16", E, { { 0, S }, { S, S, 72 } }),
        make("Fifth echo 1/8", Q, { { 0, E }, { E, E, 67, 0.6f } }),
    };
    return t;
}

const std::vector<Template>& arpPatterns()
{
    // One note = one arpeggio step. Key 60 = the arpeggiated note, others transpose it.
    static const std::vector<Template> t {
        make("1/16", S, { { 0, S } }),
        make("1/8", E, { { 0, E } }),
        make("1/16 triplet", T, { { 0, T } }),
        make("1/8 dotted", E * 3 / 2, { { 0, E * 3 / 2 } }),
        make("1/16 staccato", S, { { 0, S / 2 } }),
        make("Gallop", E, { { 0, S / 2 }, { S / 2, S / 2 }, { S, S } }),
        make("Octave bounce", E, { { 0, S }, { S, S, 72 } }),
        make("Accents 4", Q, { { 0, S, 60, 1.0f }, { S, S, 60, 0.6f }, { 2 * S, S, 60, 0.7f }, { 3 * S, S, 60, 0.6f } }),
        make("Chord + 1/16", Q, { { 0, Q, 60, 0.5f }, { 0, S }, { S, S }, { 2 * S, S }, { 3 * S, S } }),
    };
    return t;
}

} // namespace clv
