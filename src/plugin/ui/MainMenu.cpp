// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/MainMenu.hpp"

#include "plugin/ui/ConnectionMenu.hpp"
#include "plugin/ui/NumberMenu.hpp"

#include <array>
#include <chrono>

namespace superjx::plugin::ui
{

namespace
{

using editor::PortDirection;

constexpr auto midiTitle = "MIDI";
constexpr auto optionsTitle = "Options";
constexpr auto helpTitle = "Help";
constexpr auto inputTitle = "Input";
constexpr auto outputTitle = "Output";
constexpr auto channelTitle = "Control channel";
constexpr auto transportTitle = "Transport";
constexpr auto delayTitle = "Delay between messages";
constexpr auto settingsTitle = "Settings...";
constexpr auto sizeTitle = "Window size";
constexpr auto delayUnit = " ms";
constexpr auto sizeUnit = " %";
constexpr int midiIndex = 0;
constexpr int optionsIndex = 1;
/// Sizes of the window, in percent of the canvas (RQ-STA-016).
constexpr std::array sizes{75, 100, 125, 150, 175, 200};

} // namespace

// RQ-STA-016, FACT-GBM-023
juce::String textOf(midi::Duration delay)
{
    return juce::String(std::chrono::duration_cast<std::chrono::milliseconds>(delay).count()) + delayUnit;
}

// DEC-STA-002
MainMenu::MainMenu(SessionRelay& sessionRelay, WindowSize& size) : relay(sessionRelay), windowSize(size) {}

// RQ-STA-016
juce::StringArray MainMenu::getMenuBarNames()
{
    return {midiTitle, optionsTitle, helpTitle};
}

// RQ-STA-016, DEC-STA-002
juce::PopupMenu MainMenu::getMenuForIndex(int index, const juce::String&)
{
    if (index == midiIndex)
        return midiMenu();
    return index == optionsIndex ? optionsMenu() : helpMenu();
}

// RQ-STA-016: each item applies its own choice.
void MainMenu::menuItemSelected(int, int) {}

// RQ-STA-013, RQ-STA-016, DEC-STA-002
juce::PopupMenu MainMenu::midiMenu() const
{
    juce::PopupMenu menu;
    for (const auto& [direction, title] : {std::pair{PortDirection::input, inputTitle}, {PortDirection::output, outputTitle}})
    {
        juce::PopupMenu ports;
        addPortChoices(ports, relay, direction);
        menu.addSubMenu(title, ports);
    }
    menu.addSubMenu(channelTitle, channelChoices(relay));
    menu.addSubMenu(transportTitle, transportChoices(relay));

    juce::PopupMenu pauses;
    for (const auto delay : offeredDelays)
        pauses.addItem(textOf(delay), true, relay.session().delay() == delay,
                       [&target = relay, delay] { target.chooseDelay(delay); });
    menu.addSubMenu(delayTitle, pauses);
    menu.addItem(settingsTitle, onSettings);
    return menu;
}

// RQ-STA-016, RQ-SYC-006, DEC-STA-002: a size that the screen cannot hold is listed but cannot be chosen.
juce::PopupMenu MainMenu::optionsMenu() const
{
    juce::PopupMenu choices;
    for (const int percent : sizes)
        choices.addItem(juce::String(percent) + sizeUnit, windowSize.fits(percent), windowSize.hasSize(percent),
                        [&target = windowSize, percent] { target.chooseSize(percent); });
    juce::PopupMenu menu;
    menu.addSubMenu(sizeTitle, choices);
    addLossChoice(menu, relay);
    return menu;
}

// RQ-STA-016, RQ-GUI-022, DEC-GUI-009
juce::PopupMenu MainMenu::helpMenu() const
{
    juce::PopupMenu menu;
    addAboutEntry(menu, onAbout);
    return menu;
}

} // namespace superjx::plugin::ui
