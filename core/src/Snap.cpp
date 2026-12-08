// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/model/Snap.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace clv {

const std::vector<SnapModeInfo>& snapModes()
{
    static const std::vector<SnapModeInfo> modes {
        { SnapMode::Main, "Main" },        { SnapMode::Line, "Line" },
        { SnapMode::Cell, "Cell" },        { SnapMode::None, "(none)" },
        { SnapMode::Step6, "1/6 step" },   { SnapMode::Step4, "1/4 step" },
        { SnapMode::Step3, "1/3 step" },   { SnapMode::Step2, "1/2 step" },
        { SnapMode::Step1, "1 step" },     { SnapMode::Beat6, "1/6 beat" },
        { SnapMode::Beat4, "1/4 beat" },   { SnapMode::Beat3, "1/3 beat" },
        { SnapMode::Beat2, "1/2 beat" },   { SnapMode::Beat1, "1 beat" },
        { SnapMode::Bar, "Bar" },          { SnapMode::Events, "Events" },
        { SnapMode::Markers, "Markers" },
    };
    return modes;
}

Tick snapGrid(SnapMode mode, int tsNumerator, int tsDenominator) noexcept
{
    constexpr Tick step = kPPQ / 4;
    const Tick beat = kPPQ * 4 / std::max(1, tsDenominator);
    switch (mode)
    {
        case SnapMode::Step6: return step / 6;
        case SnapMode::Step4: return step / 4;
        case SnapMode::Step3: return step / 3;
        case SnapMode::Step2: return step / 2;
        case SnapMode::Step1: return step;
        case SnapMode::Beat6: return beat / 6;
        case SnapMode::Beat4: return beat / 4;
        case SnapMode::Beat3: return beat / 3;
        case SnapMode::Beat2: return beat / 2;
        case SnapMode::Beat1: return beat;
        case SnapMode::Bar:   return beat * std::max(1, tsNumerator);
        default:              return 0;
    }
}

SnapMode resolveMode(SnapMode mode, const SnapContext& ctx) noexcept
{
    if (mode != SnapMode::Main)
        return mode;
    return ctx.globalMode == SnapMode::Main ? SnapMode::Step1 : ctx.globalMode;
}

Tick effectiveGrid(SnapMode mode, const SnapContext& ctx) noexcept
{
    mode = resolveMode(mode, ctx);
    if (const auto g = snapGrid(mode, ctx.tsNumerator, ctx.tsDenominator); g > 0)
        return g;
    if (mode == SnapMode::Line || mode == SnapMode::Cell)
        return std::max<Tick>(1, ctx.lineGrid);
    if (mode == SnapMode::None)
        return 1;
    return kPPQ / 4; // Events / Markers: step as fallback length
}

namespace {

Tick roundTo(Tick t, Tick g) noexcept
{
    if (g <= 1)
        return t;
    const Tick q = t >= 0 ? (t + g / 2) / g : -((-t + g / 2) / g);
    return q * g;
}

Tick floorTo(Tick t, Tick g) noexcept
{
    if (g <= 1)
        return t;
    const Tick q = t >= 0 ? t / g : -((-t + g - 1) / g);
    return q * g;
}

template <typename Points>
Tick nearestPoint(Tick t, const Points& points, bool floorOnly) noexcept
{
    Tick best = t;
    Tick bestDist = -1;
    for (const Tick p : points)
    {
        if (floorOnly && p > t)
            continue;
        const Tick d = std::llabs(p - t);
        if (bestDist < 0 || d < bestDist)
        {
            best = p;
            bestDist = d;
        }
    }
    return best;
}

std::vector<Tick> eventPoints(const SnapContext& ctx)
{
    std::vector<Tick> pts { 0 };
    if (ctx.pattern != nullptr)
        for (const auto& n : ctx.pattern->notes())
        {
            pts.push_back(n.start);
            pts.push_back(n.end());
        }
    return pts;
}

} // namespace

Tick snapNearest(Tick t, SnapMode mode, const SnapContext& ctx) noexcept
{
    mode = resolveMode(mode, ctx);
    switch (mode)
    {
        case SnapMode::None:    return t;
        case SnapMode::Line:    return roundTo(t, ctx.lineGrid);
        case SnapMode::Cell:    return floorTo(t, ctx.lineGrid);
        case SnapMode::Events:  return nearestPoint(t, eventPoints(ctx), false);
        case SnapMode::Markers: return ctx.markers.empty() ? t : nearestPoint(t, ctx.markers, false);
        default:                return roundTo(t, snapGrid(mode, ctx.tsNumerator, ctx.tsDenominator));
    }
}

Tick snapFloor(Tick t, SnapMode mode, const SnapContext& ctx) noexcept
{
    mode = resolveMode(mode, ctx);
    switch (mode)
    {
        case SnapMode::None:    return t;
        case SnapMode::Line:
        case SnapMode::Cell:    return floorTo(t, ctx.lineGrid);
        case SnapMode::Events:  return nearestPoint(t, eventPoints(ctx), true);
        case SnapMode::Markers: return ctx.markers.empty() ? t : nearestPoint(t, ctx.markers, true);
        default:                return floorTo(t, snapGrid(mode, ctx.tsNumerator, ctx.tsDenominator));
    }
}

} // namespace clv
