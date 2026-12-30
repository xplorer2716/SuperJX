// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/EditorSession.hpp"

#include <algorithm>
#include <chrono>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace superjx::editor
{

namespace
{

/// Longest wait for the last played messages when an output is closed (DEC-STA-015).
constexpr std::chrono::milliseconds longestFinish{100};

/// Tells whether a port is missing from the list of its side (RQ-MID-010).
bool isMissing(const midi::PortInfo& port, const std::vector<midi::PortInfo>& list)
{
    return std::ranges::find(list, port.identifier, &midi::PortInfo::identifier) == list.end();
}

} // namespace

// RQ-MID-009, DEC-MID-002: the ports are left alone, since a host also creates the plugin to list it
EditorSession::EditorSession(const jx10::ParameterSet& descriptions, midi::Ports& systemPorts, SessionObserver& sessionObserver,
                             std::function<void()> dispatchRequest, HostChanges* hostChanges, HostPlaying* hostPlaying)
    : ports(systemPorts), observer(sessionObserver), core(descriptions, std::move(dispatchRequest), hostChanges, hostPlaying)
{
}

// RQ-MID-001, RQ-STA-012, DEC-MID-006, DEC-STA-015: the output is closed by hand, for the last played messages; the members then
// close the input and the state
EditorSession::~EditorSession()
{
    if (isListening)
        ports.onListChange({});
    closeController();
    closeOutput();
}

// RQ-MID-007, RQ-MID-010, RQ-MID-013, RQ-DAW-004, RQ-STA-007, RQ-STA-020, RQ-STA-021, DEC-MID-006: the core gives one change at a time, and the observer is called between
// two of them, without the lock
void EditorSession::dispatch()
{
    auto count = core.startDispatch();
    if (const auto failure = core.takeFailure())
    {
        closeOutput();
        observer.portFailed(PortDirection::output, *failure);
    }
    for (const auto& change : core.takeHostChanges())
        observer.soundChanged(change);
    for (; count > 0; --count)
    {
        const auto changes = core.applyNext();
        // A change of the controller has something to send: the thread is woken before the observer, which may close it
        if (std::ranges::any_of(changes, isSent, &SoundChange::origin))
            wakeSending();
        for (const auto& change : changes)
            observer.soundChanged(change);
    }
}

// RQ-DAW-004, DEC-DAW-005, DEC-DAW-012
void EditorSession::readHostChanges()
{
    if (sending)
        return;
    core.readHost();
    for (const auto& change : core.takeHostChanges())
        observer.soundChanged(change);
}

// RQ-TON-001, RQ-TON-003, RQ-MID-006, RQ-MID-009, DEC-MID-004
bool EditorSession::change(ParameterId parameter, int value, Origin origin)
{
    return sendAndTell(core.change(parameter, value, origin));
}

// RQ-TON-003
void EditorSession::setLink(bool isOn)
{
    core.setLink(isOn);
}

// RQ-TON-003
bool EditorSession::isLinked() const
{
    return core.isLinked();
}

// RQ-TON-002
bool EditorSession::copyTone(Target source)
{
    return sendAndTell(core.copyTone(source));
}

// RQ-TON-004, RQ-PAT-005
bool EditorSession::setName(Target target, std::string_view name)
{
    return sendAndTell(core.setName(target, name));
}

// RQ-MID-007, RQ-MID-009
std::optional<int> EditorSession::value(ParameterId parameter) const
{
    return core.value(parameter);
}

// RQ-PAT-002
void EditorSession::chooseKeyMode(KeyMode mode)
{
    sendAndTell(core.chooseKeyMode(mode));
}

// RQ-PAT-003
bool EditorSession::chooseBendRange(int semitones)
{
    return sendAndTell(core.chooseBendRange(semitones));
}

// RQ-DAW-006, DEC-DAW-009
void EditorSession::replaceSound(const SoundValues& values)
{
    sendAndTell(core.replaceSound(values));
}

// RQ-DAW-006
SoundValues EditorSession::sound()
{
    return core.sound();
}

// RQ-PAT-004: there is something to tell only if unknown values were completed
bool EditorSession::sendPatch()
{
    const auto changes = core.sendPatch();
    if (!changes)
        return false;
    if (!sendAndTell(*changes))
        wakeSending();
    return true;
}

// RQ-DAW-008, RQ-DAW-017: there is something to tell only if unknown values were completed
bool EditorSession::sendSound()
{
    const auto changes = core.sendSound();
    if (!changes)
        return false;
    if (!sendAndTell(*changes))
        wakeSending();
    return true;
}

// RQ-SYC-002
bool EditorSession::choosePatch(int number)
{
    return sendAndTell(core.choosePatch(number));
}

// RQ-SYC-003
bool EditorSession::chooseTone(Target tone, int number)
{
    return sendAndTell(core.chooseTone(tone, number));
}

// RQ-SYC-005
bool EditorSession::wouldLoseEdits(Target chosen)
{
    core.readHost();
    return core.wouldLoseEdits(chosen);
}

// RQ-MID-013
std::optional<int> EditorSession::program(Target target) const
{
    return core.program(target);
}

// RQ-MID-013
bool EditorSession::isUnconfirmed(Target target) const
{
    return core.isUnconfirmed(target);
}

// RQ-MID-004
std::optional<Unavailability> EditorSession::unavailability(ParameterId parameter) const
{
    return core.unavailability(parameter);
}

// RQ-MID-004
std::optional<Unavailability> EditorSession::wholeUnavailability() const
{
    return core.wholeUnavailability();
}

// RQ-MID-005: a shorter delay must end the current wait
void EditorSession::setDelay(midi::Duration delay)
{
    core.setDelay(delay);
    wakeSending();
}

// RQ-STA-016, DEC-STA-002
midi::Duration EditorSession::delay() const
{
    return core.currentDelay();
}

// RQ-MID-002, RQ-MID-004
bool EditorSession::chooseTransport(Transport newTransport)
{
    return core.chooseTransport(newTransport);
}

// RQ-MID-002, RQ-GUI-012
Transport EditorSession::transport() const
{
    return core.currentTransport();
}

// RQ-MID-001
bool EditorSession::chooseChannel(int number)
{
    return core.chooseChannel(number);
}

// RQ-MID-001, RQ-GUI-012
int EditorSession::channel() const
{
    return core.currentChannel();
}

// RQ-MID-001, RQ-MID-010: each opening has its own number, so that a message of an earlier one is recognised
void EditorSession::chooseInput(const std::string& identifier)
{
    listenToPorts();
    closeInput();
    const auto receiver = [this, opening = core.changeInput()](std::span<const std::uint8_t> message)
    {
        if (!isActiveSensing(message))
            ++inputMessages;
        core.receive(opening, message);
    };
    auto result = ports.openInput(identifier, receiver);
    if (const auto* failure = std::get_if<midi::PortFailure>(&result))
        observer.portFailed(PortDirection::input, *failure);
    else
        openedInput = std::get<std::unique_ptr<midi::InputPort>>(std::move(result));
}

// RQ-MID-001, RQ-MID-009, RQ-MID-010: the earlier output is closed first, since it may be the same one. The thread starts
// before the output is told open, so that nothing is false if it cannot start; no wake-up is missed, since nothing is queued
// before startOutput() and each change that follows wakes the thread.
void EditorSession::chooseOutput(const std::string& identifier)
{
    listenToPorts();
    closeOutput();
    auto result = ports.openOutput(identifier);
    if (const auto* failure = std::get_if<midi::PortFailure>(&result))
    {
        observer.portFailed(PortDirection::output, *failure);
        return;
    }
    auto port = std::get<std::unique_ptr<midi::OutputPort>>(std::move(result));
    auto info = port->info();
    sending.emplace(std::move(port), core);
    outputInfo = std::move(info);
    core.startOutput([this] { sending->wake(); });
}

// RQ-STA-001, RQ-MID-010, DEC-STA-008
void EditorSession::chooseController(const std::string& identifier)
{
    listenToPorts();
    closeController();
    const auto receiver = [this, opening = core.startController()](std::span<const std::uint8_t> message)
    {
        if (!isActiveSensing(message))
            ++controllerMessages;
        core.receiveController(opening, message);
    };
    auto result = ports.openInput(identifier, receiver);
    if (const auto* failure = std::get_if<midi::PortFailure>(&result))
    {
        core.abandonController();
        observer.portFailed(PortDirection::controller, *failure);
    }
    else
        openedController = std::get<std::unique_ptr<midi::InputPort>>(std::move(result));
}

// RQ-STA-001, RQ-STA-012: waits for the end of a reception, so that no note follows the release
void EditorSession::closeController()
{
    if (!openedController)
        return;
    openedController.reset();
    core.stopController();
}

// RQ-STA-005
bool EditorSession::choosePlayingChannel(std::optional<int> number)
{
    return core.choosePlayingChannel(number);
}

// RQ-STA-005
std::optional<int> EditorSession::playingChannel() const
{
    return core.playingChannel();
}

// RQ-STA-012
void EditorSession::setNoteRelease(bool isOn)
{
    core.setNoteRelease(isOn);
}

// RQ-STA-012
bool EditorSession::releasesNotes() const
{
    return core.releasesNotes();
}

// RQ-STA-007, RQ-STA-009
void EditorSession::assignControllers(std::vector<ControllerAssignment> assignments)
{
    core.assignControllers(std::move(assignments));
}

// RQ-STA-010
void EditorSession::holdParameter(std::optional<ParameterId> parameter)
{
    core.holdParameter(parameter);
}

// RQ-MID-001, DEC-MID-006: waits for the end of a reception, which takes the lock of the core
void EditorSession::closeInput()
{
    openedInput.reset();
    core.changeInput();
}

// RQ-MID-001, RQ-MID-009, RQ-STA-012, DEC-STA-015: the queue is emptied first, so that nothing more leaves than what was played
void EditorSession::closeOutput()
{
    if (sending)
        core.finishOutput(longestFinish);
    core.stopOutput();
    sending.reset();
    outputInfo.reset();
}

// RQ-MID-001
std::optional<midi::PortInfo> EditorSession::input() const
{
    return openedInput ? std::optional(openedInput->info()) : std::nullopt;
}

// RQ-MID-001
std::optional<midi::PortInfo> EditorSession::output() const
{
    return outputInfo;
}

// RQ-STA-001
std::optional<midi::PortInfo> EditorSession::controller() const
{
    return openedController ? std::optional(openedController->info()) : std::nullopt;
}

// RQ-STA-014, DEC-STA-016
std::uint32_t EditorSession::messageCount(PortDirection direction) const noexcept
{
    if (direction == PortDirection::output)
        return core.sentCount();
    return direction == PortDirection::input ? inputMessages : controllerMessages;
}

// RQ-MID-006, RQ-MID-011: the thread is woken before the observer, which may close it. False if there is nothing to tell, since
// the change was then refused.
bool EditorSession::sendAndTell(const std::vector<SoundChange>& changes)
{
    if (changes.empty())
        return false;
    wakeSending();
    for (const auto& change : changes)
        observer.soundChanged(change);
    return true;
}

// RQ-MID-010, DEC-MID-002: called before a port is opened, so that its disappearance is never missed
void EditorSession::listenToPorts()
{
    if (isListening)
        return;
    ports.onListChange([this] { closeMissingPorts(); });
    isListening = true;
}

// RQ-MID-010, RQ-STA-001, DEC-MID-002: the ports are all closed before the observer is called, which may choose others
void EditorSession::closeMissingPorts()
{
    const auto missingInput = input();
    const auto missingOutput = output();
    const auto missingController = controller();
    const bool isInputMissing = missingInput && isMissing(*missingInput, ports.inputs());
    const bool isOutputMissing = missingOutput && isMissing(*missingOutput, ports.outputs());
    const bool isControllerMissing = missingController && isMissing(*missingController, ports.inputs());
    if (isInputMissing)
        closeInput();
    if (isControllerMissing)
        closeController();
    if (isOutputMissing)
        closeOutput();
    if (isInputMissing)
        observer.portFailed(PortDirection::input, {*missingInput, midi::FailureReason::disconnected});
    if (isOutputMissing)
        observer.portFailed(PortDirection::output, {*missingOutput, midi::FailureReason::disconnected});
    if (isControllerMissing)
        observer.portFailed(PortDirection::controller, {*missingController, midi::FailureReason::disconnected});
}

// RQ-MID-005, RQ-MID-011
void EditorSession::wakeSending()
{
    if (sending)
        sending->wake();
}

} // namespace superjx::editor
