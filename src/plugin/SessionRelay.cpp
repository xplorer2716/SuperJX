// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/SessionRelay.hpp"

#include <utility>

namespace superjx::plugin
{

using editor::PortDirection;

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

// DEC-GUI-001, DEC-MID-002: no port is used here, since hosts create plugins only to list them
SessionRelay::SessionRelay(const jx10::ParameterSet& parameterSet, midi::Ports& systemPorts)
    : parameters(parameterSet), ports(systemPorts), dispatcher([this] { editingSession.dispatch(); }),
      editingSession(parameterSet, systemPorts, *this, [this] { dispatcher.request(); })
{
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

// RQ-MID-001, RQ-GUI-014: a failure is told by portFailed()
void SessionRelay::choosePort(PortDirection direction, const std::string& identifier)
{
    failedPort(direction).reset();
    if (direction == PortDirection::input)
        editingSession.chooseInput(identifier);
    else
        editingSession.chooseOutput(identifier);
    if (!failedPort(direction))
        tellConnection();
}

// RQ-MID-001, RQ-MID-009, RQ-GUI-014
void SessionRelay::closePort(PortDirection direction)
{
    failedPort(direction).reset();
    if (direction == PortDirection::input)
        editingSession.closeInput();
    else
        editingSession.closeOutput();
    tellConnection();
}

// RQ-MID-002, RQ-GUI-018
void SessionRelay::chooseTransport(editor::Transport transport)
{
    editingSession.chooseTransport(transport);
    tellConnection();
}

// RQ-STA-016, RQ-MID-005
void SessionRelay::chooseDelay(midi::Duration delay)
{
    editingSession.setDelay(delay);
}

// RQ-MID-001, RQ-GUI-014
bool SessionRelay::chooseChannel(int channel)
{
    const bool isAccepted = editingSession.chooseChannel(channel);
    if (isAccepted)
        tellConnection();
    return isAccepted;
}

// RQ-MID-007, DEC-GUI-002
void SessionRelay::soundChanged(const editor::SoundChange& change)
{
    if (listener != nullptr)
        listener->soundChanged(change);
}

// RQ-MID-010, RQ-GUI-012: kept, since there may be no window to tell
void SessionRelay::portFailed(PortDirection direction, const midi::PortFailure& failure)
{
    failedPort(direction) = failure.port;
    tellConnection();
}

// RQ-GUI-012
std::optional<midi::PortInfo>& SessionRelay::failedPort(PortDirection direction) noexcept
{
    return direction == PortDirection::input ? failedInput : failedOutput;
}

// RQ-GUI-012, DEC-GUI-002
void SessionRelay::tellConnection()
{
    if (listener != nullptr)
        listener->connectionChanged();
}

} // namespace superjx::plugin
