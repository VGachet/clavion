// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/render/RenderList.h"

#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>
#include <cstdint>

namespace clv {

/** Host transport for one audio block. */
struct TransportState
{
    bool   playing    = false;
    double ppq        = 0.0;   // position of the first sample, in quarter notes
    double bpm        = 120.0;
    double sampleRate = 44100.0;
    int    numSamples = 0;
};

/** Plays a RenderList in a loop, synced to the host position.

    Real-time safe: no allocation, no lock. Emit is called as
    emit(int sampleOffset, uint8_t status, uint8_t data1, uint8_t data2).

    Rules:
    - events are played in the half-open interval [blockStart, blockEnd);
    - small position mismatches between blocks (rounding, tempo ramps) are
      bridged so no event is played twice or skipped;
    - a real jump (loop, locate) or a stop releases every sounding note;
    - when the list generation changes, sounding notes that no longer have a note-off
      in the new list are released immediately (no stuck notes). */
class Scheduler
{
public:
    template <typename Emit>
    void process(const RenderList* list, const TransportState& t, Emit&& emit)
    {
        const bool valid = list != nullptr && t.playing && t.bpm > 0.0 && t.sampleRate > 0.0
                        && t.numSamples > 0 && std::isfinite(t.ppq);
        if (! valid)
        {
            if (wasPlaying_)
                allNotesOff(0, emit);

            wasPlaying_ = false;
            haveExpected_ = false;
            if (list != nullptr)
                lastGeneration_ = list->generation;
            return;
        }

        if (list->generation != lastGeneration_)
        {
            releaseOrphans(*list, emit);
            lastGeneration_ = list->generation;
        }

        const double ticksPerSample = t.bpm / 60.0 * static_cast<double>(kPPQ) / t.sampleRate;
        const double blockTicks = ticksPerSample * t.numSamples;
        const double hostStart = t.ppq * static_cast<double>(kPPQ);
        const double hostEnd = hostStart + blockTicks;

        double rangeStart = hostStart;
        if (haveExpected_)
        {
            const double tolerance = std::max(2.0, blockTicks);
            if (std::abs(hostStart - expected_) <= tolerance)
                rangeStart = expected_; // continuous: resume exactly where we stopped
            else
                allNotesOff(0, emit);   // jump
        }

        expected_ = hostEnd;
        haveExpected_ = true;
        wasPlaying_ = true;

        if (hostEnd <= rangeStart)
            return;

        // Both bounds are shifted by the same epsilon so consecutive blocks still
        // partition the timeline exactly, while floating-point noise around a
        // block boundary can no longer move an event to the wrong block.
        playRange(*list, rangeStart - kEpsilonTicks, hostEnd - kEpsilonTicks, hostStart,
                  ticksPerSample, t.numSamples, emit);
    }

    /** Releases every sounding note at the given sample offset. */
    template <typename Emit>
    void allNotesOff(int sampleOffset, Emit&& emit)
    {
        for (std::uint8_t ch = 0; ch < 16; ++ch)
        {
            if (active_[ch].none())
                continue;

            for (std::uint8_t key = 0; key < 128; ++key)
            {
                if (active_[ch].test(key))
                    emit(sampleOffset, static_cast<std::uint8_t>(0x80 | ch), key, std::uint8_t { 0 });
            }

            active_[ch].reset();
        }
    }

    void reset() noexcept
    {
        for (auto& a : active_)
            a.reset();

        wasPlaying_ = false;
        haveExpected_ = false;
        lastGeneration_ = 0;
    }

    bool isNoteActive(int channel, int key) const noexcept { return active_[channel & 15].test(key & 127); }

    std::size_t activeCount() const noexcept
    {
        std::size_t n = 0;
        for (const auto& a : active_)
            n += a.count();
        return n;
    }

private:
    static constexpr int kMaxCyclesPerBlock = 4096;
    static constexpr double kEpsilonTicks = 1.0e-6;
    static constexpr double kEpsilonSamples = 1.0e-6;

    template <typename Emit>
    void playRange(const RenderList& list, double from, double to, double hostStart,
                   double ticksPerSample, int numSamples, Emit&& emit)
    {
        const Tick loop = list.loopLength;
        if (loop <= 0 || list.events.empty())
            return;

        const auto& ev = list.events;
        const double loopD = static_cast<double>(loop);
        auto cycle = static_cast<std::int64_t>(std::floor(from / loopD));

        for (int guard = 0; guard < kMaxCyclesPerBlock; ++guard, ++cycle)
        {
            const double base = static_cast<double>(cycle) * loopD;
            if (base >= to)
                break;

            const double lo = std::max(from - base, 0.0);
            const double hi = std::min(to - base, loopD);
            if (hi <= lo)
                continue;

            const auto offsetFor = [&](Tick tick) {
                const double s = std::floor((base + static_cast<double>(tick) - hostStart) / ticksPerSample
                                            + kEpsilonSamples);
                return std::clamp(static_cast<int>(s), 0, numSamples - 1);
            };

            // Note-offs sitting exactly at the loop end belong to the start of this cycle.
            if (lo <= 0.0)
            {
                for (auto it = ev.rbegin(); it != ev.rend() && it->tick >= loop; ++it)
                    if (it->type == RenderEventType::NoteOff)
                        sendOff(*it, offsetFor(0), emit);
            }

            const auto first = static_cast<Tick>(std::ceil(lo));
            auto it = std::lower_bound(ev.begin(), ev.end(), first,
                                       [](const RenderEvent& e, Tick t) { return e.tick < t; });

            for (; it != ev.end() && static_cast<double>(it->tick) < hi && it->tick < loop; ++it)
            {
                switch (it->type)
                {
                    case RenderEventType::NoteOff: sendOff(*it, offsetFor(it->tick), emit); break;
                    case RenderEventType::NoteOn:  sendOn(*it, offsetFor(it->tick), emit); break;
                    case RenderEventType::Control:
                    case RenderEventType::PostControl:
                        emit(offsetFor(it->tick), it->status, it->data1, it->data2);
                        break;
                }
            }
        }
    }

    template <typename Emit>
    void sendOn(const RenderEvent& e, int offset, Emit&& emit)
    {
        auto& a = active_[e.channel()];
        if (a.test(e.key())) // retrigger: close the previous one first
            emit(offset, static_cast<std::uint8_t>(0x80 | e.channel()), e.key(), std::uint8_t { 0 });

        emit(offset, e.status, e.key(), e.value());
        a.set(e.key());
    }

    template <typename Emit>
    void sendOff(const RenderEvent& e, int offset, Emit&& emit)
    {
        auto& a = active_[e.channel()];
        if (! a.test(e.key()))
            return;

        emit(offset, e.status, e.key(), e.value());
        a.reset(e.key());
    }

    template <typename Emit>
    void releaseOrphans(const RenderList& list, Emit&& emit)
    {
        if (activeCount() == 0)
            return;

        std::array<std::bitset<128>, 16> hasOff {};
        for (const auto& e : list.events)
            if (e.type == RenderEventType::NoteOff)
                hasOff[e.channel()].set(e.key());

        for (std::uint8_t ch = 0; ch < 16; ++ch)
        {
            const auto orphans = active_[ch] & ~hasOff[ch];
            if (orphans.none())
                continue;

            for (std::uint8_t key = 0; key < 128; ++key)
                if (orphans.test(key))
                    emit(0, static_cast<std::uint8_t>(0x80 | ch), key, std::uint8_t { 0 });

            active_[ch] &= hasOff[ch];
        }
    }

    std::array<std::bitset<128>, 16> active_ {};
    std::uint64_t lastGeneration_ = 0;
    double expected_ = 0.0;
    bool haveExpected_ = false;
    bool wasPlaying_ = false;
};

} // namespace clv
