// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace superjx::plugin::ui
{

/// Draws the name of the program, in letters of its own, with the line below. The corner is the upper left one of the letters.
void drawWordmark(juce::Graphics& g, juce::Point<float> corner);

} // namespace superjx::plugin::ui
