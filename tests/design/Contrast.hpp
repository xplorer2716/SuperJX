// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "design/Colour.hpp"

#include <map>
#include <string>
#include <vector>

namespace superjx::tests
{

/// Pair of colour tokens with the smallest contrast ratio that it must reach (RQ-DSN-011).
struct ContrastPair
{
    std::string foreground;
    std::string background;
    double minimum;
};

/// Pair that does not reach its minimum, with its ratio (RQ-DSN-011).
struct ContrastFailure
{
    std::string name;
    double ratio;
};

/// Contrast ratio of two colours by the WCAG 2 formula, from 1 to 21 (RQ-DSN-011).
[[nodiscard]] double contrastRatio(const design::Colour& first, const design::Colour& second);

/// Name of a pair in the reports (RQ-DSN-011).
[[nodiscard]] std::string pairName(const ContrastPair& pair);

/// Pairs below their minimum; every token of a pair must be in the colours (RQ-DSN-011).
[[nodiscard]] std::vector<ContrastFailure> contrastFailures(const std::vector<ContrastPair>& pairs,
                                                            const std::map<std::string, design::Colour>& colours);

} // namespace superjx::tests
