// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace superjx::plugin::ui
{

/// Fills an area with the glass of a display.
void fillGlass(juce::Graphics& g, juce::Rectangle<float> area, float radius);

/// Dust and smears on the glass of the main display, for a size in physical pixels: always the same ones, at the same places
/// of the glass at every scale.
[[nodiscard]] juce::Image glassTexture(int width, int height, float scale);

/// Glass of a small display with its thin edge, which is lit under the pointer.
void drawFlatGlass(juce::Graphics& g, juce::Rectangle<float> bounds, bool isEdgeLit);

/// Lit line that the panel shows just below a small display.
void drawLineBelow(juce::Graphics& g, juce::Rectangle<float> bounds);

} // namespace superjx::plugin::ui
