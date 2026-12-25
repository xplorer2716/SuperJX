// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace superjx::plugin::ui
{

/// Grain of the grey metal, for a size in physical pixels: light and dark specks, one for each pixel, always the same ones
/// for a size.
[[nodiscard]] juce::Image grainImage(int width, int height, float strength);

} // namespace superjx::plugin::ui
