// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Contrast.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace superjx::tests
{

namespace
{

// Constants of the relative luminance and of the contrast ratio of WCAG 2 (RQ-DSN-011)
constexpr double channelMaximum = 255.0;
constexpr double linearLimit = 0.03928;
constexpr double linearDivisor = 12.92;
constexpr double curveOffset = 0.055;
constexpr double curveDivisor = 1.055;
constexpr double curveExponent = 2.4;
constexpr double redWeight = 0.2126;
constexpr double greenWeight = 0.7152;
constexpr double blueWeight = 0.0722;
constexpr double flare = 0.05;

/// Linear light of one channel (RQ-DSN-011).
double linear(std::uint8_t channel)
{
    const double value = channel / channelMaximum;
    return value <= linearLimit ? value / linearDivisor : std::pow((value + curveOffset) / curveDivisor, curveExponent);
}

/// Relative luminance of a colour (RQ-DSN-011).
double luminance(const design::Colour& colour)
{
    return redWeight * linear(colour.red) + greenWeight * linear(colour.green) + blueWeight * linear(colour.blue);
}

} // namespace

// RQ-DSN-011
double contrastRatio(const design::Colour& first, const design::Colour& second)
{
    const auto [darker, lighter] = std::minmax({luminance(first), luminance(second)});
    return (lighter + flare) / (darker + flare);
}

// RQ-DSN-011
std::string pairName(const ContrastPair& pair)
{
    return pair.foreground + " on " + pair.background;
}

// RQ-DSN-011
std::vector<ContrastFailure> contrastFailures(const std::vector<ContrastPair>& pairs,
                                              const std::map<std::string, design::Colour>& colours)
{
    std::vector<ContrastFailure> failures;
    for (const auto& pair : pairs)
    {
        const auto ratio = contrastRatio(colours.at(pair.foreground), colours.at(pair.background));
        if (ratio < pair.minimum)
            failures.push_back({pairName(pair), ratio});
    }
    return failures;
}

} // namespace superjx::tests
