// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ConnectionMenu.hpp"

namespace superjx::plugin::ui
{

namespace
{

using editor::PortDirection;

constexpr auto inputTitle = "MIDI INPUT";
constexpr auto outputTitle = "MIDI OUTPUT";
constexpr auto controllerTitle = "CONTROLLER INPUT";
constexpr auto channelTitle = "CONTROL CHANNEL";
constexpr auto delayTitle = "DELAY BETWEEN MESSAGES";
constexpr auto delayUnit = " ms";
constexpr auto noPort = "None";
constexpr int firstChannel = 1;
constexpr int lastChannel = 16;
constexpr auto sysExName = "SysEx";
constexpr auto nrpnName = "NRPN";
constexpr auto sendSoundCommand = "Send sound";
constexpr auto unsentStart = "Project sound not sent: ";
constexpr auto needsSysEx = "it needs SysEx";
constexpr auto sendingNeedsSysEx = "Sending the sound needs SysEx";
constexpr auto controllerStart = "Controller input: ";
constexpr auto takenByController = " - used by the controller";
constexpr auto takenBySynthesizer = " - used by the synthesizer";
constexpr auto refusedStart = "Project not loaded: ";
constexpr auto aboutCommand = "About SuperJX...";

/// End of the line of a failure, after the name of its port (RQ-DAW-011, RQ-DAW-013, RQ-STA-001, RQ-GUI-015).
juce::String endOf(midi::FailureReason reason)
{
    switch (reason)
    {
    case midi::FailureReason::notFound:
        return " is missing";
    case midi::FailureReason::refused:
        return " cannot be opened";
    case midi::FailureReason::alreadyUsed:
        return " is in use";
    case midi::FailureReason::disconnected:
        return " was disconnected";
    }
    return {};
}

/// Adds the command that sends the whole sound, below the reason why a project was not sent or not loaded (RQ-DAW-011,
/// RQ-DAW-012, RQ-DAW-017, RQ-MID-004).
void addSending(juce::PopupMenu& menu, SessionRelay& relay)
{
    constexpr bool isLineEnabled = false;
    if (const auto& unsent = relay.unsentSound())
        menu.addItem(unsentStart
                         + (unsent->failure ? textOf(*unsent->failure) : juce::String(needsSysEx)),
                     isLineEnabled, false, {});
    if (const auto& fault = relay.projectFault(); !fault.empty())
        menu.addItem(refusedStart + juce::String::fromUTF8(fault.c_str()), isLineEnabled, false, {});
    const bool isOpen = relay.portState(PortDirection::output).status == PortStatus::open;
    const bool isCarried = !relay.session().wholeUnavailability();
    if (!isCarried)
        menu.addItem(sendingNeedsSysEx, isLineEnabled, false, {});
    menu.addItem(sendSoundCommand, isOpen && isCarried, false, [&relay] { relay.sendSound(); });
}

} // namespace

// RQ-MID-002, RQ-STA-013, RQ-STA-016
juce::String nameOf(editor::Transport transport)
{
    return transport == editor::Transport::sysEx ? sysExName : nrpnName;
}

// RQ-GUI-014, RQ-STA-016
juce::String textOf(midi::Duration delay)
{
    return juce::String(std::chrono::duration_cast<std::chrono::milliseconds>(delay).count()) + delayUnit;
}

// RQ-MID-010, RQ-STA-001, RQ-DAW-011
juce::String textOf(const midi::PortFailure& failure)
{
    return juce::String::fromUTF8(failure.port.name.c_str()) + endOf(failure.reason);
}

// RQ-GUI-012, RQ-GUI-014, RQ-STA-002, RQ-STA-016, DEC-STA-002: the names are given whole.
void addPortChoices(juce::PopupMenu& menu, SessionRelay& relay, PortDirection direction)
{
    const auto state = relay.portState(direction);
    menu.addItem(noPort, true, state.status == PortStatus::notChosen, [&relay, direction] { relay.closePort(direction); });
    for (const auto& port : relay.availablePorts(direction))
    {
        const bool isTaken = relay.isUsedByOtherInput(direction, port.identifier);
        const juce::String end = isTaken ? (direction == PortDirection::input ? takenByController : takenBySynthesizer) : "";
        menu.addItem(juce::String::fromUTF8(port.name.c_str()) + end, !isTaken,
                     state.status == PortStatus::open && state.port.identifier == port.identifier,
                     [&relay, direction, identifier = port.identifier] { relay.choosePort(direction, identifier); });
    }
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
    for (const auto transport : {editor::Transport::sysEx, editor::Transport::nrpn})
        transports.addItem(nameOf(transport), true, relay.session().transport() == transport,
                           [&relay, chosen = transport] { relay.chooseTransport(chosen); });
    return transports;
}

// RQ-MID-005, RQ-GUI-014, RQ-STA-016, DEC-STA-002, FACT-GBM-023
juce::PopupMenu delayChoices(SessionRelay& relay)
{
    juce::PopupMenu delays;
    for (const auto delay : offeredDelays)
        delays.addItem(textOf(delay), true, relay.session().delay() == delay, [&relay, delay] { relay.chooseDelay(delay); });
    return delays;
}

// RQ-GUI-014, RQ-GUI-022, RQ-STA-016, DEC-GUI-009
void addAboutEntry(juce::PopupMenu& menu, const std::function<void()>& showAbout)
{
    menu.addItem(aboutCommand, showAbout);
}

// RQ-GUI-014, RQ-GUI-015, RQ-MID-001, RQ-MID-005, RQ-DAW-017, RQ-STA-001, DEC-GUI-005: only the application has a controller input
juce::PopupMenu connectionMenu(SessionRelay& relay)
{
    juce::PopupMenu menu;
    menu.addSectionHeader(inputTitle);
    addPortChoices(menu, relay, PortDirection::input);
    menu.addSectionHeader(outputTitle);
    addPortChoices(menu, relay, PortDirection::output);
    if (relay.offersController())
    {
        menu.addSectionHeader(controllerTitle);
        addPortChoices(menu, relay, PortDirection::controller);
    }
    if (const auto failure = relay.failure(PortDirection::controller))
        menu.addItem(controllerStart + textOf(*failure), false, false, {});
    menu.addSeparator();
    menu.addSubMenu(channelTitle, channelChoices(relay));
    menu.addSubMenu(delayTitle, delayChoices(relay));
    menu.addSeparator();
    addSending(menu, relay);
    return menu;
}

} // namespace superjx::plugin::ui
