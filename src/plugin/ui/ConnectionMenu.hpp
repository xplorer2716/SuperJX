// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace superjx::plugin::ui
{

/// Choices of the MIDI settings that the menu of the connection state and the menu bar share. The choices in use are ticked,
/// and each item applies its choice to the relay, which must live longer than the menu.
void addPortChoices(juce::PopupMenu& menu, SessionRelay& relay, editor::PortDirection direction);
[[nodiscard]] juce::PopupMenu channelChoices(SessionRelay& relay);
[[nodiscard]] juce::PopupMenu transportChoices(SessionRelay& relay);

/// Adds the entry that asks for the About window.
void addAboutEntry(juce::PopupMenu& menu, const std::function<void()>& showAbout);

/// Name of a transport.
[[nodiscard]] juce::String nameOf(editor::Transport transport);

/// Name of a port and why it cannot be used.
[[nodiscard]] juce::String textOf(const midi::PortFailure& failure);

/// Menu of the MIDI settings, with the ports of the system now and the current choices ticked. Each item applies its choice
/// to the relay, which must live longer than the menu.
[[nodiscard]] juce::PopupMenu connectionMenu(SessionRelay& relay);

} // namespace superjx::plugin::ui
