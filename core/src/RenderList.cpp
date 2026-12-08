// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/render/RenderList.h"

#include <algorithm>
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
    const auto v = static_cast<int>(std::lround(std::clamp(release, 0.0f, 1.0f) * 127.0f));
    return static_cast<std::uint8_t>(std::clamp(v, 0, 127));
}

RenderList buildRenderList(const Pattern& pattern, const RenderOptions& options)
{
    RenderList list;
    list.loopLength = pattern.length();
    list.events.reserve(pattern.size() * 2);

    const auto channel = static_cast<std::uint8_t>(std::min<int>(options.midiChannel, 15));

    for (const auto& note : pattern.notes())
    {
        if (note.muted || note.key > kMaxMidiKey || note.start >= list.loopLength)
            continue;

        const Tick off = std::min(note.end(), list.loopLength);
        if (off <= note.start)
            continue;

        list.events.push_back({ note.start, RenderEventType::NoteOn, channel, note.key,
                                velocityToMidi(note.velocity) });
        list.events.push_back({ off, RenderEventType::NoteOff, channel, note.key,
                                releaseToMidi(note.release) });
    }

    std::sort(list.events.begin(), list.events.end(), [](const RenderEvent& a, const RenderEvent& b) {
        return std::tie(a.tick, a.type, a.channel, a.key) < std::tie(b.tick, b.type, b.channel, b.key);
    });

    return list;
}

} // namespace clv
