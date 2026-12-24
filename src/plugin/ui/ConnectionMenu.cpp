// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ConnectionMenu.hpp"

namespace superjx::plugin::ui
{

namespace
{

using editor::PortDirection;

constexpr auto inputTitle = "MIDI INPUT";
constexpr auto outputTitle = "MIDI OUTPUT";
constexpr auto channelTitle = "CONTROL CHANNEL";
constexpr auto noPort = "None";
constexpr int firstChannel = 1;
constexpr int lastChannel = 16;

/// Adds the ports of one side, whose names are given whole (RQ-GUI-012, RQ-GUI-014).
void addPorts(juce::PopupMenu& menu, SessionRelay& relay, PortDirection direction, const juce::String& title)
{
    const auto state = relay.portState(direction);
    menu.addSectionHeader(title);
    menu.addItem(noPort, true, state.status == PortStatus::notChosen, [&relay, direction] { relay.closePort(direction); });
    for (const auto& port : relay.availablePorts(direction))
        menu.addItem(juce::String::fromUTF8(port.name.c_str()), true,
                     state.status == PortStatus::open && state.port.identifier == port.identifier,
                     [&relay, direction, identifier = port.identifier] { relay.choosePort(direction, identifier); });
}

} // namespace

// RQ-GUI-014, RQ-GUI-015, RQ-MID-001, DEC-GUI-005
juce::PopupMenu connectionMenu(SessionRelay& relay)
{
    juce::PopupMenu menu;
    addPorts(menu, relay, PortDirection::input, inputTitle);
    addPorts(menu, relay, PortDirection::output, outputTitle);

    juce::PopupMenu channels;
    for (int channel = firstChannel; channel <= lastChannel; ++channel)
        channels.addItem(juce::String(channel), true, channel == relay.session().channel(),
                         [&relay, channel] { juce::ignoreUnused(relay.chooseChannel(channel)); });
    menu.addSeparator();
    menu.addSubMenu(channelTitle, channels);
    return menu;
}

} // namespace superjx::plugin::ui
