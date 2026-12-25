// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/PlotPoint.hpp"

#include <vector>

namespace superjx::plugin::ui
{

/// Waveforms of the LFO, in the order of the steps of their parameter.
enum class LfoWave
{
    random,
    square,
    triangle
};

/// What the drawing of an LFO shows; the delay and the rate go from 0 to 1 within their limits.
struct LfoValues
{
    LfoWave wave = LfoWave::random;
    float delay = 0;
    float rate = 0;

    bool operator==(const LfoValues&) const = default;
};

/// Part of the width that the longest delay takes.
inline constexpr float lfoLongestDelay = 1.0F / 3.0F;

/// Periods in the whole width at the lowest and at the highest rate.
inline constexpr float lfoFewestPeriods = 1;
inline constexpr float lfoMostPeriods = 8;

/// Points of the line, from left to right: flat at the middle level during the delay, then the wave up to the right end.
[[nodiscard]] std::vector<PlotPoint> lfoLine(const LfoValues& values);

} // namespace superjx::plugin::ui
