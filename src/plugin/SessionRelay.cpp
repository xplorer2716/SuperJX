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

/// Time between two readings of the changes of the host while no output is open (DEC-DAW-005): the initial pause between two
/// messages.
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
                           std::function<midi::TimePoint()> clock, editor::HostPlaying* hostPlaying)
    : parameters(parameterSet), ports(systemPorts), now(std::move(clock)), dispatcher([this] { editingSession.dispatch(); }),
      editingSession(parameterSet, systemPorts, *this, [this] { dispatcher.request(); }, host, hostPlaying)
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
    return direction == PortDirection::output ? ports.outputs() : ports.inputs();
}

// RQ-GUI-012: an open port hides an earlier failure
PortState SessionRelay::portState(PortDirection direction) const
{
    if (const auto open = openPort(direction))
        return {PortStatus::open, *open};
    if (const auto& failed = sideOf(direction).failure)
        return {PortStatus::failed, failed->port};
    return {};
}

// RQ-MID-010, RQ-STA-001
std::optional<midi::PortFailure> SessionRelay::failure(PortDirection direction) const
{
    return openPort(direction) ? std::nullopt : sideOf(direction).failure;
}

// RQ-STA-002
bool SessionRelay::isUsedByOtherInput(PortDirection direction, const std::string& identifier) const
{
    if (direction == PortDirection::output)
        return false;
    const auto& other = sideOf(direction == PortDirection::input ? PortDirection::controller : PortDirection::input).chosen;
    return other && other->identifier == identifier;
}

// RQ-MID-001, RQ-GUI-014, RQ-STA-002, RQ-STA-003: the port is chosen even if it cannot be opened.
bool SessionRelay::choosePort(PortDirection direction, const std::string& identifier)
{
    if (isUsedByOtherInput(direction, identifier))
        return false;
    const bool wasConnected = isConnected();
    const auto& chosen = sideOf(direction).chosen;
    const auto listed = availablePorts(direction);
    const auto found = std::ranges::find(listed, identifier, &midi::PortInfo::identifier);
    if (found != listed.end())
        setChosenPort(direction, *found);
    else if (!chosen || chosen->identifier != identifier)
        setChosenPort(direction, midi::PortInfo{identifier, {}});
    open(direction, identifier);
    tellChoice();
    loadFirstPatch(wasConnected);
    return true;
}

// RQ-SYC-009
bool SessionRelay::isConnected() const
{
    return openPort(PortDirection::input) && openPort(PortDirection::output);
}

// RQ-SYC-009, RQ-DAW-010, DEC-SYC-001: never for ports restored at a start or by a project
void SessionRelay::loadFirstPatch(bool wasConnected)
{
    constexpr int firstPatch = 0;
    if (!wasConnected && isConnected() && !editingSession.program(editor::Target::patch)
        && !editingSession.wouldLoseEdits(editor::Target::patch))
        juce::ignoreUnused(editingSession.choosePatch(firstPatch));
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
    useTransport(transport);
    tellConnection();
    tellChoice();
}

// RQ-MID-002, RQ-MID-004, RQ-GUI-021, DEC-GUI-007
void SessionRelay::useTransport(editor::Transport transport)
{
    if (editingSession.chooseTransport(transport))
        blockedAt = now();
    else if (transport == editor::Transport::sysEx)
        blockedAt.reset();
}

// RQ-STA-016, RQ-STA-003, RQ-MID-005
void SessionRelay::chooseDelay(midi::Duration delay)
{
    editingSession.setDelay(delay);
    tellChoice();
}

// RQ-SYC-006, DEC-SYC-005
bool SessionRelay::confirmsLoss() const noexcept
{
    return isLossConfirmed;
}

// RQ-SYC-006, DEC-SYC-005
void SessionRelay::chooseLossConfirmation(bool isOn)
{
    isLossConfirmed = isOn;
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

// RQ-STA-003, RQ-DAW-007, RQ-SYC-006, DEC-STA-005, DEC-SYC-005
MidiSettings SessionRelay::settings() const
{
    const std::lock_guard lock(chosenMutex);
    return {sideOf(PortDirection::input).chosen, sideOf(PortDirection::output).chosen, editingSession.channel(), editingSession.transport(), editingSession.delay(),
            isLossConfirmed};
}

// RQ-STA-003, RQ-STA-004, RQ-SYC-006, DEC-STA-005: the ports come last, so that they open with the other settings. Nothing is queued,
// hence nothing is sent.
void SessionRelay::applySettings(const MidiSettings& saved)
{
    juce::ignoreUnused(editingSession.chooseChannel(saved.channel));
    editingSession.chooseTransport(saved.transport);
    editingSession.setDelay(saved.delay);
    isLossConfirmed = saved.confirmsLoss;
    restore(PortDirection::input, saved.input);
    restore(PortDirection::output, saved.output);
    tellConnection();
}

// RQ-GUI-012, RQ-STA-018
void SessionRelay::offerController() noexcept
{
    isControllerOffered = true;
}

// RQ-GUI-012, RQ-STA-018
bool SessionRelay::offersController() const noexcept
{
    return isControllerOffered;
}

// RQ-STA-003, DEC-STA-013: the port may have been found by its name, with another identifier
ControllerSettings SessionRelay::controllerSettings() const
{
    auto settings = controllerChoices;
    settings.port = sideOf(PortDirection::controller).chosen;
    return settings;
}

// RQ-STA-002, RQ-STA-003, DEC-STA-013
void SessionRelay::applyController(const ControllerSettings& saved)
{
    useController(saved);
    restore(PortDirection::controller, saved.port);
    tellConnection();
}

// RQ-STA-005, RQ-STA-009, RQ-STA-012, DEC-STA-012: an assignment to an unknown choice cannot come from the file nor the window
void SessionRelay::useController(const ControllerSettings& settings)
{
    controllerChoices = settings;
    controllerChoices.port.reset();
    juce::ignoreUnused(editingSession.choosePlayingChannel(settings.playingChannel));
    editingSession.setNoteRelease(settings.releasesNotes);
    std::vector<editor::ControllerAssignment> assignments;
    for (const auto& choice : editor::soundChoices(parameters))
        if (const auto found = settings.assignments.find(choice.identifier()); found != settings.assignments.end())
            assignments.push_back({choice, found->second});
    editingSession.assignControllers(std::move(assignments));
}

// RQ-STA-001, RQ-STA-002, RQ-STA-003, RQ-STA-013, DEC-STA-014: both inputs can exchange their ports, so that all those that change are
// closed before any is opened
bool SessionRelay::accept(const MidiSettings& midi, const ControllerSettings& controller)
{
    if (midi.input && controller.port && midi.input->identifier == controller.port->identifier)
        return false;
    const bool wasConnected = isConnected();
    const std::array wanted{std::pair{PortDirection::input, midi.input}, std::pair{PortDirection::controller, controller.port},
                            std::pair{PortDirection::output, midi.output}};
    const auto isKept = [this](PortDirection direction, const std::optional<midi::PortInfo>& port)
    { return port ? openPort(direction) && openPort(direction)->identifier == port->identifier : portState(direction) == PortState{}; };
    std::vector<std::pair<PortDirection, std::optional<midi::PortInfo>>> changed;
    for (const auto& [direction, port] : wanted)
        if (!isKept(direction, port))
        {
            close(direction);
            changed.emplace_back(direction, port);
        }
    juce::ignoreUnused(editingSession.chooseChannel(midi.channel));
    useTransport(midi.transport);
    editingSession.setDelay(midi.delay);
    useController(controller);
    for (const auto& [direction, port] : changed)
    {
        setChosenPort(direction, port);
        if (port)
            open(direction, port->identifier);
    }
    tellConnection();
    tellChoice();
    loadFirstPatch(wasConnected);
    return true;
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
    if (const auto& output = sideOf(PortDirection::output); !sendSound() && output.chosen)
    {
        unsent.emplace();
        if (editingSession.output())
            blockedAt = now();
        else
            unsent->failure =
                midi::PortFailure{*output.chosen, output.failure ? output.failure->reason : midi::FailureReason::notFound};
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

// RQ-MID-001, RQ-STA-001: a failure is told by portFailed()
void SessionRelay::open(PortDirection direction, const std::string& identifier)
{
    sideOf(direction).failure.reset();
    switch (direction)
    {
    case PortDirection::input:
        editingSession.chooseInput(identifier);
        break;
    case PortDirection::output:
        editingSession.chooseOutput(identifier);
        break;
    case PortDirection::controller:
        editingSession.chooseController(identifier);
        break;
    }
    if (!sideOf(direction).failure)
        tellConnection();
}

// RQ-MID-001, RQ-MID-009, RQ-STA-001
void SessionRelay::close(PortDirection direction)
{
    sideOf(direction).failure.reset();
    switch (direction)
    {
    case PortDirection::input:
        editingSession.closeInput();
        break;
    case PortDirection::output:
        editingSession.closeOutput();
        break;
    case PortDirection::controller:
        editingSession.closeController();
        break;
    }
    tellConnection();
}

// RQ-STA-002, RQ-STA-003: by identifier, else by the only port of the same name. A port that is not found, or that the other input
// uses, keeps its saved name.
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
    const bool isTaken = found != listed.end() && isUsedByOtherInput(direction, found->identifier);
    if (found == listed.end() || isTaken)
    {
        close(direction);
        sideOf(direction).failure =
            midi::PortFailure{*saved, isTaken ? midi::FailureReason::alreadyUsed : midi::FailureReason::notFound};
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
    auto kept = failure;
    // A port that is not found has no name: that of the chosen one is shown
    if (const auto& chosen = sideOf(direction).chosen;
        kept.port.name.empty() && chosen && chosen->identifier == kept.port.identifier)
        kept.port.name = chosen->name;
    sideOf(direction).failure = kept;
    tellConnection();
}

// RQ-GUI-012, RQ-STA-001, RQ-STA-003
SessionRelay::Side& SessionRelay::sideOf(PortDirection direction) noexcept
{
    return sides[static_cast<std::size_t>(direction)];
}

// RQ-GUI-012, RQ-STA-001, RQ-STA-003
const SessionRelay::Side& SessionRelay::sideOf(PortDirection direction) const noexcept
{
    return sides[static_cast<std::size_t>(direction)];
}

// RQ-MID-001, RQ-STA-001
std::optional<midi::PortInfo> SessionRelay::openPort(PortDirection direction) const
{
    if (direction == PortDirection::controller)
        return editingSession.controller();
    return direction == PortDirection::input ? editingSession.input() : editingSession.output();
}

// RQ-STA-003, RQ-DAW-007
void SessionRelay::setChosenPort(PortDirection direction, const std::optional<midi::PortInfo>& port)
{
    const std::lock_guard lock(chosenMutex);
    sideOf(direction).chosen = port;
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
