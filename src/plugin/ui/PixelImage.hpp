// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace superjx::plugin::ui
{

/// Copies an image made of physical pixels, one for one: the nearest pixels are taken, never a mean. The corner is in
/// physical pixels, and the scale is that of the screen.
void drawPixels(juce::Graphics& g, const juce::Image& image, juce::Point<float> corner, float scale);

} // namespace superjx::plugin::ui
