// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "design/Colour.hpp"

#include <juce_graphics/juce_graphics.h>

namespace superjx::plugin::ui
{

/// Opaque JUCE colour of a design token: the only conversion of the project (RQ-DSN-003, RQ-DSN-010, DEC-DSN-004).
[[nodiscard]] inline juce::Colour toJuce(design::Colour colour)
{
    return juce::Colour(colour.red, colour.green, colour.blue);
}

} // namespace superjx::plugin::ui
