// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

namespace superjx::plugin::ui
{

/// Menu of the MIDI settings, with the ports of the system now and the current choices ticked. Each item applies its choice
/// to the relay, which must live longer than the menu.
[[nodiscard]] juce::PopupMenu connectionMenu(SessionRelay& relay);

} // namespace superjx::plugin::ui
