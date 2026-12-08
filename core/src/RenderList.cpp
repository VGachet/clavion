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

/** Linear bend from `from` (at `start`) to `to` (at `end`), emitted only up to
    `cut` and before the loop end. Returns the value reached at `cut`. */
double addRamp(RenderList& out, Tick start, Tick end, Tick cut, Tick loop, int channel, double from, double to,
               int range)
{
    cut = std::min(cut, end);
    if (cut <= start)
        return from;
    const auto valueAt = [&](Tick t) {
        return from + (to - from) * static_cast<double>(t - start) / static_cast<double>(end - start);
    };
    for (Tick t = start + kRampStep;; t += kRampStep)
    {
        const Tick at = std::min(t, cut);
        if (at >= loop)
            break;
        addBend(out, at, channel, valueAt(at), range, RenderEventType::Control);
        if (at == cut)
            break;
    }
    return valueAt(cut);
}

/** Bend target of a slide note, relative to the voice it acts on. */
struct Slide
{
    Tick start = 0, end = 0;
    double to = 0.0;
};

/** Slide notes of the voice's colour that start while it sounds, before `limit`. */
std::vector<Slide> slidesFor(const Pattern& pattern, const Voice& v, Tick limit)
{
    std::vector<Slide> slides;
    for (const auto& s : pattern.notes())
        if (s.slide && ! s.muted && s.color == v.source->color && s.start > v.start && s.start < limit)
            slides.push_back({ s.start, s.end(),
                               static_cast<double>(s.key) - static_cast<double>(v.key) + s.fineTune / 10.0 });
    std::stable_sort(slides.begin(), slides.end(), [](const Slide& a, const Slide& b) { return a.start < b.start; });
    return slides;
}

/** Porta: the voice starts at the pitch the previous voice had reached. */
double startBendFor(const std::vector<Voice>& voices, const std::vector<double>& endOffset, std::size_t i)
{
    const auto& v = voices[i];
    const double fine = v.source->fineTune / 10.0;
    if (! v.source->porta)
        return fine;

    // the latest earlier voice still sounding (or just ended) at our start
    std::size_t prev = i;
    for (std::size_t j = 0; j < i; ++j)
        if (voices[j].start < v.start && voices[j].end + kPortaTime >= v.start
            && (prev == i || voices[j].start >= voices[prev].start))
            prev = j;
    if (prev == i)
        return fine;
    return static_cast<double>(voices[prev].key) - static_cast<double>(v.key) + endOffset[prev];
}

/** Porta glide then slides of one voice, cut at `limit`. Returns the bend
    reached at the end, so that a following porta or slide continues from it. */
double addVoiceBends(RenderList& out, const Pattern& pattern, const Voice& v, int channel, double startBend, Tick limit,
                     int range)
{
    const Tick loop = out.loopLength;
    const double fine = v.source->fineTune / 10.0;
    const auto slides = slidesFor(pattern, v, limit);

    double current = startBend;
    if (startBend != fine)
    {
        const Tick cut = slides.empty() ? limit : std::min(limit, slides.front().start);
        current = addRamp(out, v.start, v.start + kPortaTime, cut, loop, channel, startBend, fine, range);
    }
    for (std::size_t k = 0; k < slides.size(); ++k)
    {
        // a later slide takes over from wherever this one got to
        const Tick cut = k + 1 < slides.size() ? std::min(limit, slides[k + 1].start) : limit;
        current = addRamp(out, slides[k].start, slides[k].end, cut, loop, channel, current, slides[k].to, range);
    }
    return current;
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

    // 2. notes with their per-note expression, porta and slides
    std::vector<double> endOffset(voices.size(), 0.0);
    for (std::size_t i = 0; i < voices.size(); ++i)
    {
        const auto& v = voices[i];
        const Note& n = *v.source;
        const double startBend = startBendFor(voices, endOffset, i);

        addBend(out, v.start, v.channel, startBend, range, RenderEventType::Control);
        addCc(out, v.start, v.channel, o.ccModX, unitToMidi(n.modX));
        addCc(out, v.start, v.channel, o.ccPan, unitToMidi(n.pan));
        addNote(out, v.start, v.end, v.channel, n);
        out.events.push_back({ v.start, RenderEventType::PostControl,
                               static_cast<std::uint8_t>(0xD0 | v.channel), unitToMidi(n.modY), 0 });

        endOffset[i] = addVoiceBends(out, pattern, v, v.channel, startBend, v.end, range);
    }
}

void renderMonoBend(const Pattern& pattern, const std::vector<Voice>& voices, const RenderOptions& o, RenderList& out)
{
    // One channel, one pitch bend: the most recent note owns it. Every
    // note-on resets the bend to its own fine pitch (or porta start), and its
    // glides stop when the next note starts. Notes sharing a start (chords)
    // hand the bend to the last one.
    const int ch = std::min<int>(o.midiChannel, 15);
    const int range = std::max(1, o.mpeBendRange);
    std::vector<double> endOffset(voices.size(), 0.0);

    for (std::size_t i = 0; i < voices.size(); ++i)
    {
        const auto& v = voices[i];
        const Tick limit = i + 1 < voices.size() ? std::min(v.end, voices[i + 1].start) : v.end;
        const double startBend = startBendFor(voices, endOffset, i);

        addBend(out, v.start, ch, startBend, range, RenderEventType::Control);
        if (o.plainSendsControllers)
        {
            addCc(out, v.start, ch, o.ccPan, unitToMidi(v.source->pan));
            addCc(out, v.start, ch, o.ccModX, unitToMidi(v.source->modX));
            addCc(out, v.start, ch, o.ccModY, unitToMidi(v.source->modY));
        }
        addNote(out, v.start, v.end, ch, *v.source);
        endOffset[i] = addVoiceBends(out, pattern, v, ch, startBend, limit, range);
    }
}

} // namespace

RenderList buildRenderList(const Pattern& pattern, const RenderOptions& options)
{
    RenderList list;
    list.loopLength = pattern.length();

    auto voices = expandVoices(pattern, list.loopLength);
    list.events.reserve(voices.size() * (options.mode == OutputMode::Mpe ? 6 : 3));

    if (options.mode == OutputMode::Mpe)
        renderMpe(pattern, voices, options, list);
    else if (options.mode == OutputMode::MonoBend)
        renderMonoBend(pattern, voices, options, list);
    else
        renderPlain(pattern, voices, options, list);

    std::stable_sort(list.events.begin(), list.events.end(), [](const RenderEvent& a, const RenderEvent& b) {
        return std::tie(a.tick, a.type) < std::tie(b.tick, b.type);
    });

    return list;
}

} // namespace clv
