// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"
#include "plugin/ui/SegmentDisplay.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace superjx::plugin::ui
{

/// List of the numbers of the Patches or of the Tones, the present one ticked, then the choice of the confirmation. The number chosen,
/// counted from 0, is loaded, or given to the function if it would lose an edit that must be confirmed. The relay must live longer than
/// the menu.
[[nodiscard]] juce::PopupMenu numberMenu(SessionRelay& relay, editor::Target target, std::function<void(int number)> ask);

/// Question asked before a number is loaded in place of an edited sound.
[[nodiscard]] juce::PopupMenu lossMenu(SessionRelay& relay, editor::Target target, int number);

/// Adds the choice of the confirmation, ticked while it is on.
void addLossChoice(juce::PopupMenu& menu, SessionRelay& relay);

/// Opens the list below the number of a display, inside a component, then the question if there is one. Nothing is applied if the display
/// goes meanwhile.
void showNumberMenu(SessionRelay& relay, editor::Target target, SegmentDisplay& display, juce::Component* parent);

} // namespace superjx::plugin::ui
