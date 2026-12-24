// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/LfoShape.hpp"

#include <array>
#include <cmath>
#include <cstddef>

namespace superjx::plugin::ui
{

namespace
{

constexpr float rest = 0.5F;
constexpr float high = 1;
constexpr float low = 0;
constexpr float quarterPeriod = 0.25F;
constexpr float halfPeriod = 0.5F;
constexpr float threeQuarterPeriod = 0.75F;

/// Levels of the random wave, two for each period: written here, so that equal values give the same drawing (RQ-GUI-019).
constexpr std::array randomLevels{0.8F, 0.25F, 0.6F, 0.05F, 0.95F, 0.4F, 0.7F, 0.15F,
                                  0.55F, 0.9F, 0.1F, 0.75F, 0.35F, 1.0F, 0.2F, 0.65F};
constexpr auto randomStepsPerPeriod = static_cast<std::size_t>(randomLevels.size() / static_cast<std::size_t>(lfoMostPeriods));

/// Corners of one period of a wave, x being a part of the period (RQ-GUI-019, FACT-VEC-282).
std::vector<PlotPoint> cornersOf(LfoWave wave, std::size_t period)
{
    switch (wave)
    {
        case LfoWave::triangle:
            return {{quarterPeriod, high}, {threeQuarterPeriod, low}, {1, rest}};
        case LfoWave::square:
            return {{0, high}, {halfPeriod, high}, {halfPeriod, low}, {1, low}};
        case LfoWave::random:
            break;
    }
    std::vector<PlotPoint> corners;
    for (std::size_t step = 0; step < randomStepsPerPeriod; ++step)
    {
        const float level = randomLevels[(period * randomStepsPerPeriod + step) % randomLevels.size()];
        const auto width = 1.0F / static_cast<float>(randomStepsPerPeriod);
        corners.push_back({static_cast<float>(step) * width, level});
        corners.push_back({static_cast<float>(step + 1) * width, level});
    }
    return corners;
}

} // namespace

// RQ-GUI-019, FACT-VEC-105: the delay is a pause before the modulation. Proportions only, since the real durations are not
// known. The width of a period follows the rate alone, so that the delay does not change the frequency that is seen.
std::vector<PlotPoint> lfoLine(const LfoValues& values)
{
    const float start = values.delay * lfoLongestDelay;
    const float periodWidth = 1 / std::lerp(lfoFewestPeriods, lfoMostPeriods, values.rate);
    std::vector<PlotPoint> line{{0, rest}, {start, rest}};
    for (std::size_t period = 0;; ++period)
        for (const auto& corner : cornersOf(values.wave, period))
        {
            const PlotPoint point{start + (static_cast<float>(period) + corner.x) * periodWidth, corner.y};
            if (point.x >= 1)
            {
                const auto last = line.back();
                const float part = point.x > last.x ? (1 - last.x) / (point.x - last.x) : 0;
                line.push_back({1, std::lerp(last.y, point.y, part)});
                return line;
            }
            line.push_back(point);
        }
}

} // namespace superjx::plugin::ui
