// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/SessionRelay.hpp"

#include "plugin/ProjectState.hpp"

#include <algorithm>
#include <chrono>
#include <utility>
#include <variant>

namespace superjx::plugin
{

using editor::PortDirection;

namespace
{

/// Time between two readings of the changes of the host while no output is open (DEC-DAW-005): the shortest pause between two
/// messages, as when an output is open.
constexpr auto hostReadingPeriod = std::chrono::duration_cast<std::chrono::milliseconds>(midi::defaultDelay);
/// Shortest time during which a blocked sending is remembered (RQ-GUI-021).
constexpr std::chrono::seconds shortestBlock{2};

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
SessionRelay::SessionRelay(const jx10::ParameterSet& parameterSet, midi::Ports& systemPorts, editor::HostChanges* host,
                           std::function<midi::TimePoint()> clock)
    : parameters(parameterSet), ports(systemPorts), now(std::move(clock)), dispatcher([this] { editingSession.dispatch(); }),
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
    const auto& chosen = chosenPort(direction);
    const auto listed = availablePorts(direction);
    const auto found = std::ranges::find(listed, identifier, &midi::PortInfo::identifier);
    if (found != listed.end())
        setChosenPort(direction, *found);
    else if (!chosen || chosen->identifier != identifier)
        setChosenPort(direction, midi::PortInfo{identifier, {}});
    open(direction, identifier);
    tellChoice();
}

// RQ-MID-001, RQ-MID-009, RQ-GUI-014, RQ-STA-003
void SessionRelay::closePort(PortDirection direction)
{
    setChosenPort(direction, std::nullopt);
    close(direction);
    tellChoice();
}

// RQ-MID-002, RQ-MID-004, RQ-GUI-018, RQ-GUI-021, RQ-STA-003, DEC-GUI-007
void SessionRelay::chooseTransport(editor::Transport transport)
{
    if (editingSession.chooseTransport(transport))
        blockedAt = now();
    else if (transport == editor::Transport::sysEx)
        blockedAt.reset();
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

// RQ-STA-003, RQ-DAW-007, DEC-STA-005
MidiSettings SessionRelay::settings() const
{
    const std::lock_guard lock(chosenMutex);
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

// RQ-DAW-006, RQ-DAW-007, DEC-DAW-006
std::string SessionRelay::projectText()
{
    return toJson(ProjectState{editingSession.sound(), settings()}, parameters);
}

// RQ-DAW-006 to RQ-DAW-008, RQ-DAW-010 to RQ-DAW-013, RQ-GUI-021, DEC-GUI-007, DEC-DAW-006, DEC-DAW-009: the sound comes first, so that nothing of the previous
// one can leave by the output of the project
bool SessionRelay::loadProject(std::string_view text)
{
    const auto read = projectStateFromJson(text, parameters);
    if (const auto* refusal = std::get_if<SettingsRefusal>(&read))
    {
        refusedProject = refusal->reason;
        return false;
    }
    refusedProject.clear();
    const auto& project = std::get<ProjectState>(read);
    editingSession.replaceSound(project.sound);
    applySettings(project.settings);
    unsent.reset();
    blockedAt.reset();
    if (!sendSound() && chosenOutput)
    {
        unsent.emplace();
        if (editingSession.output())
            blockedAt = now();
        else
            unsent->failure = midi::PortFailure{*chosenOutput, outputReason};
    }
    tellConnection();
    return true;
}

// RQ-DAW-008, RQ-DAW-011, RQ-DAW-017
bool SessionRelay::sendSound()
{
    if (!editingSession.sendSound())
        return false;
    unsent.reset();
    return true;
}

// RQ-DAW-011, RQ-DAW-017
const std::optional<UnsentSound>& SessionRelay::unsentSound() const noexcept
{
    return unsent;
}

// RQ-GUI-021, DEC-GUI-007
bool SessionRelay::isSendingBlocked() const noexcept
{
    return blockedAt.has_value();
}

// RQ-DAW-012
const std::string& SessionRelay::projectFault() const noexcept
{
    return refusedProject;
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
    setChosenPort(direction, saved);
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
        if (direction == PortDirection::output)
            outputReason = midi::FailureReason::notFound;
        return;
    }
    setChosenPort(direction, *found);
    open(direction, found->identifier);
}

// RQ-GUI-021, RQ-MID-004, DEC-GUI-007: a value received, a project, and a change without an open output are not sendings
void SessionRelay::noteSending(const editor::SoundChange& change)
{
    if (!editor::isSent(change.origin) || !editingSession.output())
        return;
    const auto isUnavailable = [&](int number) { return editingSession.unavailability({change.target, number}).has_value(); };
    if (std::ranges::any_of(change.numbers, isUnavailable))
        blockedAt = now();
    else if (blockedAt && now() - *blockedAt >= shortestBlock)
        blockedAt.reset();
}

// RQ-MID-007, RQ-DAW-005, RQ-GUI-021, DEC-GUI-002, DEC-GUI-007
void SessionRelay::soundChanged(const editor::SoundChange& change)
{
    noteSending(change);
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
    if (direction == PortDirection::output)
        outputReason = failure.reason;
    tellConnection();
}

// RQ-GUI-012
std::optional<midi::PortInfo>& SessionRelay::failedPort(PortDirection direction) noexcept
{
    return direction == PortDirection::input ? failedInput : failedOutput;
}

// RQ-STA-003
const std::optional<midi::PortInfo>& SessionRelay::chosenPort(PortDirection direction) const noexcept
{
    return direction == PortDirection::input ? chosenInput : chosenOutput;
}

// RQ-STA-003, RQ-DAW-007
void SessionRelay::setChosenPort(PortDirection direction, const std::optional<midi::PortInfo>& port)
{
    const std::lock_guard lock(chosenMutex);
    (direction == PortDirection::input ? chosenInput : chosenOutput) = port;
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
