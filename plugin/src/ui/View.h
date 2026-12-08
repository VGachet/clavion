// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Note.h"

#include <algorithm>
#include <cmath>

namespace ui {

using clv::Tick;

/** Piano roll tools (SPEC PR-TOOL). */
enum class Tool { Draw, Paint, PaintDrum, Delete, Mute, Slice, Select, Zoom, Playback, Interpolate, Count };

inline const char* toolName(Tool t)
{
    switch (t)
    {
        case Tool::Draw: return "Draw";
        case Tool::Paint: return "Paint";
        case Tool::PaintDrum: return "Paint drum";
        case Tool::Delete: return "Delete";
        case Tool::Mute: return "Mute";
        case Tool::Slice: return "Slice";
        case Tool::Select: return "Select";
        case Tool::Zoom: return "Zoom";
        case Tool::Playback: return "Playback";
        case Tool::Interpolate: return "Interpolate";
        case Tool::Count: break;
    }
    return "";
}

/** Shared scroll / zoom of the grid, ruler, keyboard and event lane. */
struct ViewState
{
    double pxPerTick = 68.0 / clv::kPPQ; // 68 px per beat, 17 px per step
    double scrollTick = 0.0;             // tick at x = 0
    float keyHeight = 13.0f;
    float topKey = 86.0f;                // key whose row starts at y = 0 (fractional = scrolled)

    static constexpr double kMinPxPerTick = 2.0 / clv::kPPQ;
    static constexpr double kMaxPxPerTick = 2000.0 / clv::kPPQ;

    float tickToX(double t) const noexcept { return static_cast<float>((t - scrollTick) * pxPerTick); }
    double xToTickExact(float x) const noexcept { return scrollTick + x / pxPerTick; }
    Tick xToTick(float x) const noexcept { return static_cast<Tick>(std::floor(xToTickExact(x))); }

    float keyToY(int key) const noexcept { return (topKey - static_cast<float>(key)) * keyHeight; }
    int yToKey(float y) const noexcept { return static_cast<int>(std::ceil(topKey - y / keyHeight)); }

    void clamp(float visibleHeight) noexcept
    {
        pxPerTick = std::clamp(pxPerTick, kMinPxPerTick, kMaxPxPerTick);
        scrollTick = std::max(0.0, scrollTick);
        keyHeight = std::clamp(keyHeight, 5.0f, 40.0f);
        const float visibleKeys = visibleHeight / keyHeight;
        topKey = std::clamp(topKey, std::min(static_cast<float>(clv::kMaxKey), visibleKeys - 1.0f),
                            static_cast<float>(clv::kMaxKey));
    }

    /** Zooms horizontally keeping the tick under `anchorX` in place. */
    void zoomAt(double factor, float anchorX) noexcept
    {
        const double t = xToTickExact(anchorX);
        pxPerTick = std::clamp(pxPerTick * factor, kMinPxPerTick, kMaxPxPerTick);
        scrollTick = std::max(0.0, t - anchorX / pxPerTick);
    }
};

} // namespace ui
