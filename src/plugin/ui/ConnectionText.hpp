// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"

#include <juce_graphics/juce_graphics.h>

namespace superjx::plugin::ui
{

/// Caption of the line of a port.
[[nodiscard]] juce::String captionOf(editor::PortDirection direction);

/// Whole name of the port of a side, or words that say that there is none.
[[nodiscard]] juce::String portText(editor::PortDirection direction, const PortState& state);

/// Text, or its longest beginning followed by "…" that is not wider than a room; empty if the room is too small for one.
[[nodiscard]] juce::String cutToWidth(const juce::String& text, const juce::Font& font, float room);

} // namespace superjx::plugin::ui
