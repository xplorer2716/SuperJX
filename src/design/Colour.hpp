// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace superjx::design
{

/// Opaque colour of a design token, without any JUCE type (RQ-DSN-003, DEC-DSN-004).
struct Colour
{
    std::uint8_t red;
    std::uint8_t green;
    std::uint8_t blue;

    /// Same three channels (RQ-DSN-003).
    friend constexpr bool operator==(const Colour&, const Colour&) = default;
};

} // namespace superjx::design
