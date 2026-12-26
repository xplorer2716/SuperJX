// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace superjx::plugin::ui
{

/// What a light tells.
enum class LightState
{
    off,
    on,     ///< chosen step, or function in use
    open,   ///< port open
    active, ///< port through which a message passes
    failure ///< port that failed
};

/// Draws a light, whose upper left corner is given, with the halo of a lit one around it.
void drawLight(juce::Graphics& g, juce::Point<float> corner, LightState state);

} // namespace superjx::plugin::ui
