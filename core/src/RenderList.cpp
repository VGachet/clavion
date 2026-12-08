// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/render/RenderList.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <tuple>

namespace clv {

std::uint8_t velocityToMidi(float velocity) noexcept
{
    const auto v = static_cast<int>(std::lround(std::clamp(velocity, 0.0f, 1.0f) * 127.0f));
    return static_cast<std::uint8_t>(std::clamp(v, 1, 127)); // velocity 0 would mean note-off
}

std::uint8_t releaseToMidi(float release) noexcept
{
    return unitToMidi(release);
}

std::uint8_t unitToMidi(float value) noexcept
{
    const auto v = static_cast<int>(std::lround(std::clamp(value, 0.0f, 1.0f) * 127.0f));
    return static_cast<std::uint8_t>(std::clamp(v, 0, 127));
}

Tick repeatLength(int repeats) noexcept
{
    // 1/4, 1/8 dotted, 1/4 triplet, 1/8, 1/16 dotted, 1/8 triplet, 1/16,
    // 1/32 dotted, 1/16 triplet, 1/32, 1/64 dotted, 1/32 triplet, 1/64, 1/64 triplet
    static constexpr std::array<Tick, 15> table { 0,
        kPPQ, kPPQ * 3 / 4, kPPQ * 2 / 3, kPPQ / 2, kPPQ * 3 / 8, kPPQ / 3, kPPQ / 4,
        kPPQ * 3 / 16, kPPQ / 6, kPPQ / 8, kPPQ * 3 / 32, kPPQ / 12, kPPQ / 16, kPPQ / 24 };
    return (repeats >= 0 && repeats < static_cast<int>(table.size())) ? table[static_cast<std::size_t>(repeats)] : 0;
}

int pitchBendValue(double semitones, int rangeSemitones) noexcept
{
    if (rangeSemitones <= 0)
        return 8192;
    const double v = 8192.0 + semitones / rangeSemitones * 8192.0;
    return std::clamp(static_cast<int>(std::lround(v)), 0, 16383);
}

namespace {

/** One sounding note after repeat expansion. */
struct Voice
{
    Tick start = 0, end = 0;
    std::uint8_t key = 60;
    const Note* source = nullptr;
    int channel = 0;
};

constexpr Tick kRampStep = kPPQ / 32;   // pitch-bend ramp resolution
constexpr Tick kPortaTime = kPPQ / 8;   // [?] FL porta time, to measure

void addNote(RenderList& out, Tick on, Tick off, int channel, const Note& n)
{
    out.events.push_back({ on, RenderEventType::NoteOn, static_cast<std::uint8_t>(0x90 | channel), n.key,
                           velocityToMidi(n.velocity) });
    out.events.push_back({ off, RenderEventType::NoteOff, static_cast<std::uint8_t>(0x80 | channel), n.key,
                           releaseToMidi(n.release) });
}

void addBend(RenderList& out, Tick tick, int channel, double semitones, int range, RenderEventType type)
{
    const int v = pitchBendValue(semitones, range);
    out.events.push_back({ tick, type, static_cast<std::uint8_t>(0xE0 | channel),
                           static_cast<std::uint8_t>(v & 0x7f), static_cast<std::uint8_t>((v >> 7) & 0x7f) });
}

void addCc(RenderList& out, Tick tick, int channel, std::uint8_t cc, std::uint8_t value)
{
    out.events.push_back({ tick, RenderEventType::Control, static_cast<std::uint8_t>(0xB0 | channel), cc, value });
}

/** Linear pitch-bend ramp from `from` to `to` semitones over [start, end), clipped to the loop. */
void addRamp(RenderList& out, Tick start, Tick end, Tick loop, int channel, double from, double to, int range)
{
    if (end <= start)
        return;
    const Tick span = end - start;
    for (Tick t = start + kRampStep; t < end + kRampStep; t += kRampStep)
    {
        const Tick at = std::min(t, end);
        if (at >= loop)
            break;
        const double f = static_cast<double>(at - start) / static_cast<double>(span);
        addBend(out, at, channel, from + (to - from) * f, range, RenderEventType::Control);
        if (at == end)
            break;
    }
}

std::vector<Voice> expandVoices(const Pattern& pattern, Tick loop)
{
    std::vector<Voice> voices;
    voices.reserve(pattern.size());

    for (const auto& n : pattern.notes())
    {
        if (n.muted || n.slide || n.key > kMaxMidiKey || n.start >= loop)
            continue;

        const Tick end = std::min(n.end(), loop);
        if (end <= n.start)
            continue;

        const Tick step = repeatLength(n.repeats);
        if (step <= 0 || step >= end - n.start)
        {
            voices.push_back({ n.start, end, n.key, &n, 0 });
            continue;
        }

        for (Tick t = n.start; t < end; t += step)
            voices.push_back({ t, std::min(t + step, end), n.key, &n, 0 });
    }

    std::stable_sort(voices.begin(), voices.end(),
                     [](const Voice& a, const Voice& b) { return std::tie(a.start, a.key) < std::tie(b.start, b.key); });
    return voices;
}

void renderPlain(const Pattern&, const std::vector<Voice>& voices, const RenderOptions& o, RenderList& out)
{
    const int ch = std::min<int>(o.midiChannel, 15);
    for (const auto& v : voices)
    {
        if (o.plainSendsControllers)
        {
            addCc(out, v.start, ch, o.ccPan, unitToMidi(v.source->pan));
            addCc(out, v.start, ch, o.ccModX, unitToMidi(v.source->modX));
            addCc(out, v.start, ch, o.ccModY, unitToMidi(v.source->modY));
        }
        addNote(out, v.start, v.end, ch, *v.source);
    }
}

void renderMpe(const Pattern& pattern, std::vector<Voice>& voices, const RenderOptions& o, RenderList& out)
{
    constexpr int kFirstMember = 1;  // channel 2
    constexpr int kMembers = 15;     // channels 2..16
    std::array<Tick, kMembers> busyUntil {};
    std::array<std::uint64_t, kMembers> lastUse {};
    std::uint64_t clock = 0;
    const int range = std::max(1, o.mpeBendRange);
    const Tick loop = out.loopLength;

    // 1. channel allocation: a free member channel, least recently used first;
    //    otherwise steal the one that frees soonest.
    for (auto& v : voices)
    {
        int best = -1;
        for (int c = 0; c < kMembers; ++c)
            if (busyUntil[static_cast<std::size_t>(c)] <= v.start
                && (best < 0 || lastUse[static_cast<std::size_t>(c)] < lastUse[static_cast<std::size_t>(best)]))
                best = c;

        if (best < 0)
        {
            best = 0;
            for (int c = 1; c < kMembers; ++c)
                if (busyUntil[static_cast<std::size_t>(c)] < busyUntil[static_cast<std::size_t>(best)])
                    best = c;
        }

        busyUntil[static_cast<std::size_t>(best)] = v.end;
        lastUse[static_cast<std::size_t>(best)] = ++clock;
        v.channel = kFirstMember + best;
    }

    // 2. notes with their per-note expression
    for (std::size_t i = 0; i < voices.size(); ++i)
    {
        const auto& v = voices[i];
        const Note& n = *v.source;
        const double fine = n.fineTune / 10.0;

        double startBend = fine;
        if (n.porta)
        {
            // glide from the latest earlier voice that ends at / after our start - porta window
            const Voice* prev = nullptr;
            for (std::size_t j = 0; j < i; ++j)
                if (voices[j].start < v.start && voices[j].end + kPortaTime >= v.start
                    && (prev == nullptr || voices[j].start >= prev->start))
                    prev = &voices[j];
            if (prev != nullptr)
                startBend = static_cast<double>(prev->key) - static_cast<double>(v.key)
                          + prev->source->fineTune / 10.0;
        }

        addBend(out, v.start, v.channel, startBend, range, RenderEventType::Control);
        addCc(out, v.start, v.channel, o.ccModX, unitToMidi(n.modX));
        addCc(out, v.start, v.channel, o.ccPan, unitToMidi(n.pan));
        addNote(out, v.start, v.end, v.channel, n);
        out.events.push_back({ v.start, RenderEventType::PostControl,
                               static_cast<std::uint8_t>(0xD0 | v.channel), unitToMidi(n.modY), 0 });

        if (startBend != fine)
            addRamp(out, v.start, std::min(v.end, v.start + kPortaTime), loop, v.channel, startBend, fine, range);
    }

    // 3. slide notes bend every voice of the same colour they overlap
    for (const auto& s : pattern.notes())
    {
        if (! s.slide || s.muted || s.start >= loop)
            continue;

        for (const auto& v : voices)
        {
            if (v.start < s.start && v.end > s.start && v.source->color == s.color)
            {
                const double from = v.source->fineTune / 10.0;
                const double to = static_cast<double>(s.key) - static_cast<double>(v.key) + s.fineTune / 10.0;
                addRamp(out, s.start, std::min(s.end(), v.end), loop, v.channel, from, to, range);
            }
        }
    }
}

} // namespace

RenderList buildRenderList(const Pattern& pattern, const RenderOptions& options)
{
    RenderList list;
    list.loopLength = pattern.length();

    auto voices = expandVoices(pattern, list.loopLength);
    list.events.reserve(voices.size() * (options.mode == OutputMode::Mpe ? 6 : 2));

    if (options.mode == OutputMode::Mpe)
        renderMpe(pattern, voices, options, list);
    else
        renderPlain(pattern, voices, options, list);

    std::stable_sort(list.events.begin(), list.events.end(), [](const RenderEvent& a, const RenderEvent& b) {
        return std::tie(a.tick, a.type) < std::tie(b.tick, b.type);
    });

    return list;
}

} // namespace clv
