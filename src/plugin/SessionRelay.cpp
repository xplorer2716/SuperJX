// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/SessionRelay.hpp"

#include <algorithm>
#include <chrono>
#include <utility>

namespace superjx::plugin
{

using editor::PortDirection;

namespace
{

/// Time between two readings of the changes of the host while no output is open (DEC-DAW-005): the shortest pause between two
/// messages, as when an output is open.
constexpr auto hostReadingPeriod = std::chrono::duration_cast<std::chrono::milliseconds>(midi::defaultDelay);

} // namespace

// DEC-GUI-002, DEC-MID-006
SessionRelay::Dispatcher::Dispatcher(std::function<void()> action) : dispatch(std::move(action)) {}

// DEC-GUI-002: a session that has ended must not be asked to dispatch
SessionRelay::Dispatcher::~Dispatcher()
{
    cancelPendingUpdate();
}

// DEC-GUI-002, RQ-MID-011: called by any thread, waits for none
void SessionRelay::Dispatcher::request()
{
    triggerAsyncUpdate();
}

// DEC-MID-006
void SessionRelay::Dispatcher::handleAsyncUpdate()
{
    dispatch();
}

// RQ-DAW-004, DEC-DAW-005
SessionRelay::HostReader::HostReader(std::function<void()> action) : read(std::move(action))
{
    startTimer(static_cast<int>(hostReadingPeriod.count()));
}

// RQ-DAW-004, DEC-DAW-005
void SessionRelay::HostReader::timerCallback()
{
    read();
}

// RQ-DAW-004, DEC-GUI-001, DEC-MID-002: no port is used here, since hosts create plugins only to list them
SessionRelay::SessionRelay(const jx10::ParameterSet& parameterSet, midi::Ports& systemPorts, editor::HostChanges* host)
    : parameters(parameterSet), ports(systemPorts), dispatcher([this] { editingSession.dispatch(); }),
      editingSession(parameterSet, systemPorts, *this, [this] { dispatcher.request(); }, host)
{
    if (host != nullptr)
        hostReader.emplace([this] { editingSession.readHostChanges(); });
}

// DEC-GUI-002
void SessionRelay::setListener(RelayListener* newListener)
{
    listener = newListener;
}

// DEC-GUI-004
editor::EditorSession& SessionRelay::session() noexcept
{
    return editingSession;
}

// DEC-GUI-004
const editor::EditorSession& SessionRelay::session() const noexcept
{
    return editingSession;
}

// RQ-PRM-001
const jx10::ParameterSet& SessionRelay::descriptions() const noexcept
{
    return parameters;
}

// RQ-GUI-014
std::vector<midi::PortInfo> SessionRelay::availablePorts(PortDirection direction) const
{
    return direction == PortDirection::input ? ports.inputs() : ports.outputs();
}

// RQ-GUI-012: an open port hides an earlier failure
PortState SessionRelay::portState(PortDirection direction) const
{
    const bool isInput = direction == PortDirection::input;
    if (const auto open = isInput ? editingSession.input() : editingSession.output())
        return {PortStatus::open, *open};
    if (const auto& failed = isInput ? failedInput : failedOutput)
        return {PortStatus::failed, *failed};
    return {};
}

// RQ-MID-001, RQ-GUI-014, RQ-STA-003: the port is chosen even if it cannot be opened.
void SessionRelay::choosePort(PortDirection direction, const std::string& identifier)
{
    auto& chosen = chosenPort(direction);
    const auto listed = availablePorts(direction);
    const auto found = std::ranges::find(listed, identifier, &midi::PortInfo::identifier);
    if (found != listed.end())
        chosen = *found;
    else if (!chosen || chosen->identifier != identifier)
        chosen = midi::PortInfo{identifier, {}};
    open(direction, identifier);
    tellChoice();
}

// RQ-MID-001, RQ-MID-009, RQ-GUI-014, RQ-STA-003
void SessionRelay::closePort(PortDirection direction)
{
    chosenPort(direction).reset();
    close(direction);
    tellChoice();
}

// RQ-MID-002, RQ-GUI-018, RQ-STA-003
void SessionRelay::chooseTransport(editor::Transport transport)
{
    editingSession.chooseTransport(transport);
    tellConnection();
    tellChoice();
}

// RQ-STA-016, RQ-STA-003, RQ-MID-005
void SessionRelay::chooseDelay(midi::Duration delay)
{
    editingSession.setDelay(delay);
    tellChoice();
}

// RQ-MID-001, RQ-GUI-014, RQ-STA-003
bool SessionRelay::chooseChannel(int channel)
{
    const bool isAccepted = editingSession.chooseChannel(channel);
    if (isAccepted)
    {
        tellConnection();
        tellChoice();
    }
    return isAccepted;
}

// RQ-STA-003, DEC-STA-005
MidiSettings SessionRelay::settings() const
{
    return {chosenInput, chosenOutput, editingSession.channel(), editingSession.transport(), editingSession.delay()};
}

// RQ-STA-003, RQ-STA-004, DEC-STA-005: the ports come last, so that they open with the other settings. Nothing is queued,
// hence nothing is sent.
void SessionRelay::applySettings(const MidiSettings& saved)
{
    juce::ignoreUnused(editingSession.chooseChannel(saved.channel));
    editingSession.chooseTransport(saved.transport);
    editingSession.setDelay(saved.delay);
    restore(PortDirection::input, saved.input);
    restore(PortDirection::output, saved.output);
    tellConnection();
}

// RQ-STA-003
void SessionRelay::onChoice(std::function<void()> function)
{
    choiceMade = std::move(function);
}

// RQ-DAW-005
void SessionRelay::onSoundChange(std::function<void(const editor::SoundChange&)> function)
{
    soundHasChanged = std::move(function);
}

// RQ-MID-001: a failure is told by portFailed()
void SessionRelay::open(PortDirection direction, const std::string& identifier)
{
    failedPort(direction).reset();
    if (direction == PortDirection::input)
        editingSession.chooseInput(identifier);
    else
        editingSession.chooseOutput(identifier);
    if (!failedPort(direction))
        tellConnection();
}

// RQ-MID-001, RQ-MID-009
void SessionRelay::close(PortDirection direction)
{
    failedPort(direction).reset();
    if (direction == PortDirection::input)
        editingSession.closeInput();
    else
        editingSession.closeOutput();
    tellConnection();
}

// RQ-STA-003: by identifier, else by the only port of the same name. A port that is not found keeps its saved name.
void SessionRelay::restore(PortDirection direction, const std::optional<midi::PortInfo>& saved)
{
    chosenPort(direction) = saved;
    if (!saved)
    {
        close(direction);
        return;
    }
    const auto listed = availablePorts(direction);
    auto found = std::ranges::find(listed, saved->identifier, &midi::PortInfo::identifier);
    if (found == listed.end() && std::ranges::count(listed, saved->name, &midi::PortInfo::name) == 1)
        found = std::ranges::find(listed, saved->name, &midi::PortInfo::name);
    if (found == listed.end())
    {
        close(direction);
        failedPort(direction) = saved;
        return;
    }
    chosenPort(direction) = *found;
    open(direction, found->identifier);
}

// RQ-MID-007, RQ-DAW-005, DEC-GUI-002
void SessionRelay::soundChanged(const editor::SoundChange& change)
{
    if (soundHasChanged)
        soundHasChanged(change);
    if (listener != nullptr)
        listener->soundChanged(change);
}

// RQ-MID-010, RQ-GUI-012, RQ-STA-003: kept, since there may be no window to tell. It is not a choice: the chosen port stays.
void SessionRelay::portFailed(PortDirection direction, const midi::PortFailure& failure)
{
    auto port = failure.port;
    // A port that is not found has no name: that of the chosen one is shown
    if (const auto& chosen = chosenPort(direction); port.name.empty() && chosen && chosen->identifier == port.identifier)
        port.name = chosen->name;
    failedPort(direction) = port;
    tellConnection();
}

// RQ-GUI-012
std::optional<midi::PortInfo>& SessionRelay::failedPort(PortDirection direction) noexcept
{
    return direction == PortDirection::input ? failedInput : failedOutput;
}

// RQ-STA-003
std::optional<midi::PortInfo>& SessionRelay::chosenPort(PortDirection direction) noexcept
{
    return direction == PortDirection::input ? chosenInput : chosenOutput;
}

// RQ-STA-003: a copy, since the function can replace itself
void SessionRelay::tellChoice()
{
    if (const auto call = choiceMade)
        call();
}

// RQ-GUI-012, DEC-GUI-002
void SessionRelay::tellConnection()
{
    if (listener != nullptr)
        listener->connectionChanged();
}

} // namespace superjx::plugin
