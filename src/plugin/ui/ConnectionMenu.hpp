// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <chrono>
#include <functional>

namespace superjx::plugin::ui
{

/// Names of the MIDI settings, the same in the menu of the connection state, in the menu bar and in the window of the settings.
inline constexpr auto inputLabel = "Input";
inline constexpr auto outputLabel = "Output";
inline constexpr auto controllerLabel = "Controller input";
inline constexpr auto channelLabel = "Control channel";
inline constexpr auto delayLabel = "Delay between messages";

/// Pauses between two messages that the user can choose. 20 ms, the initial one, is enough for a JX-10.
inline constexpr std::array<std::chrono::milliseconds, 5> offeredDelays{
    midi::shortestDelay, std::chrono::milliseconds(20), std::chrono::milliseconds(30), std::chrono::milliseconds(50),
    std::chrono::milliseconds(100)};

/// Choices of the MIDI settings that the menu of the connection state and the menu bar share. The choices in use are ticked,
/// and each item applies its choice to the relay, which must live longer than the menu.
void addPortChoices(juce::PopupMenu& menu, SessionRelay& relay, editor::PortDirection direction);
[[nodiscard]] juce::PopupMenu channelChoices(SessionRelay& relay);
[[nodiscard]] juce::PopupMenu transportChoices(SessionRelay& relay);
[[nodiscard]] juce::PopupMenu delayChoices(SessionRelay& relay);

/// Adds the entry that asks for the About window.
void addAboutEntry(juce::PopupMenu& menu, const std::function<void()>& showAbout);

/// Name of a transport.
[[nodiscard]] juce::String nameOf(editor::Transport transport);

/// Text of a pause.
[[nodiscard]] juce::String textOf(midi::Duration delay);

/// Name of a port and why it cannot be used.
[[nodiscard]] juce::String textOf(const midi::PortFailure& failure);

/// Menu of the MIDI settings, with the ports of the system now and the current choices ticked. Each item applies its choice
/// to the relay, which must live longer than the menu.
[[nodiscard]] juce::PopupMenu connectionMenu(SessionRelay& relay);

} // namespace superjx::plugin::ui
