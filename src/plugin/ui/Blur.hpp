// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace superjx::plugin::ui
{

/// Pixels that a blur of this deviation reaches around what it blurs.
[[nodiscard]] int blurReach(float deviation);

/// Empty image kept in memory, whatever the renderer of the window, so that its pixels are always the same.
[[nodiscard]] juce::Image emptyImage(juce::Image::PixelFormat format, int width, int height);

/// Gaussian blur of an image of one channel.
void blur(juce::Image& mask, float deviation);

} // namespace superjx::plugin::ui
