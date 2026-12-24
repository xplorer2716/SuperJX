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
constexpr auto sysExName = "SysEx";
constexpr auto nrpnName = "NRPN";

} // namespace

// RQ-GUI-012, RQ-GUI-014, RQ-STA-016, DEC-STA-002: the names are given whole.
void addPortChoices(juce::PopupMenu& menu, SessionRelay& relay, PortDirection direction)
{
    const auto state = relay.portState(direction);
    menu.addItem(noPort, true, state.status == PortStatus::notChosen, [&relay, direction] { relay.closePort(direction); });
    for (const auto& port : relay.availablePorts(direction))
        menu.addItem(juce::String::fromUTF8(port.name.c_str()), true,
                     state.status == PortStatus::open && state.port.identifier == port.identifier,
                     [&relay, direction, identifier = port.identifier] { relay.choosePort(direction, identifier); });
}

// RQ-MID-001, RQ-GUI-014, RQ-STA-016, DEC-STA-002
juce::PopupMenu channelChoices(SessionRelay& relay)
{
    juce::PopupMenu channels;
    for (int channel = firstChannel; channel <= lastChannel; ++channel)
        channels.addItem(juce::String(channel), true, channel == relay.session().channel(),
                         [&relay, channel] { juce::ignoreUnused(relay.chooseChannel(channel)); });
    return channels;
}

// RQ-MID-002, RQ-STA-016, DEC-STA-002
juce::PopupMenu transportChoices(SessionRelay& relay)
{
    juce::PopupMenu transports;
    for (const auto& [transport, name] : {std::pair{editor::Transport::sysEx, sysExName}, {editor::Transport::nrpn, nrpnName}})
        transports.addItem(name, true, relay.session().transport() == transport,
                           [&relay, chosen = transport] { relay.chooseTransport(chosen); });
    return transports;
}

// RQ-GUI-014, RQ-GUI-015, RQ-MID-001, DEC-GUI-005
juce::PopupMenu connectionMenu(SessionRelay& relay)
{
    juce::PopupMenu menu;
    menu.addSectionHeader(inputTitle);
    addPortChoices(menu, relay, PortDirection::input);
    menu.addSectionHeader(outputTitle);
    addPortChoices(menu, relay, PortDirection::output);
    menu.addSeparator();
    menu.addSubMenu(channelTitle, channelChoices(relay));
    return menu;
}

} // namespace superjx::plugin::ui
