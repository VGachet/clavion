// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace clv {

/** Musical time in ticks. Integer on purpose: no rounding drift when editing. */
using Tick = std::int64_t;

/** Internal resolution: ticks per quarter note (FL Studio's maximum PPQ). */
inline constexpr Tick kPPQ = 960;

inline constexpr Tick ticksPerBar(int numerator = 4, int denominator = 4) noexcept
{
    return kPPQ * 4 * numerator / denominator;
}

} // namespace clv
