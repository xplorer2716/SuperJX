// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <chrono>
#include <functional>

namespace superjx::plugin::ui
{

/// Pauses between two messages that the user can choose. The shortest one is enough for a JX-10.
inline constexpr std::array<std::chrono::milliseconds, 4> offeredDelays{
    std::chrono::milliseconds(20), std::chrono::milliseconds(30), std::chrono::milliseconds(50), std::chrono::milliseconds(100)};

/// Text of a pause.
[[nodiscard]] juce::String textOf(midi::Duration delay);

/// Size of the window of the application, as a percentage of the logical canvas.
class WindowSize
{
public:
    WindowSize() = default;
    WindowSize(const WindowSize&) = delete;
    WindowSize& operator=(const WindowSize&) = delete;
    virtual ~WindowSize() = default;

    /// Whether the window has this size now.
    [[nodiscard]] virtual bool hasSize(int percent) const = 0;

    /// Whether the screen is large enough for this size.
    [[nodiscard]] virtual bool fits(int percent) const = 0;

    virtual void chooseSize(int percent) = 0;
};

/// Menus MIDI, Options and Help of the menu bar. Each menu is read from the relay and the window when it opens, so that no setting
/// is copied here.
class MainMenu final : public juce::MenuBarModel
{
public:
    /// Both must live longer, and longer than the menus that are open.
    MainMenu(SessionRelay& sessionRelay, WindowSize& size);

    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex(int index, const juce::String& name) override;
    void menuItemSelected(int itemId, int index) override;

    /// Called when the user asks for the window of the MIDI settings.
    std::function<void()> onSettings;

    /// Called when the user asks for the About window.
    std::function<void()> onAbout;

private:
    [[nodiscard]] juce::PopupMenu midiMenu() const;
    [[nodiscard]] juce::PopupMenu optionsMenu() const;
    [[nodiscard]] juce::PopupMenu helpMenu() const;

    SessionRelay& relay;
    WindowSize& windowSize;
};

} // namespace superjx::plugin::ui
