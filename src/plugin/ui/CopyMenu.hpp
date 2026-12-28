// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

namespace superjx::plugin::ui
{

/// Question asked before a Tone replaces the other one: only its first item makes the copy. The relay must live as long as
/// the menu.
[[nodiscard]] juce::PopupMenu copyMenu(SessionRelay& relay, editor::Target source);

} // namespace superjx::plugin::ui
