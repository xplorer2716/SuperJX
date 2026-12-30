// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/SessionCore.hpp"

#include "editor/Nrpn.hpp"
#include "jx10/Protocol.hpp"

#include <algorithm>
#include <array>
#include <type_traits>
#include <utility>
#include <variant>

namespace superjx::editor
{

namespace
{

// Parameters over which a choice is spread (RQ-PAT-002, RQ-PAT-003, DEC-PRM-003)
constexpr auto upperToneId = "patch.upper.toneNumber";
constexpr auto lowerToneId = "patch.lower.toneNumber";
constexpr auto keyModeId = "patch.common.keyMode";
constexpr auto keyModeExtensionId = "patch.common.keyModeExtension";
constexpr auto bendRangeId = "patch.common.bendRange";
constexpr auto bendRangeExtensionId = "patch.common.bendRangeExtension";

/// Values of both parameters of a key mode (RQ-PAT-002).
struct KeyModeValues
{
    KeyMode mode;
    int value;
    int extension;
};

// FACT-VEC-246
constexpr std::array keyModes{KeyModeValues{KeyMode::dual, 0x00, 0x00},       KeyModeValues{KeyMode::split, 0x01, 0x00},
                              KeyModeValues{KeyMode::wholeUpper, 0x02, 0x00}, KeyModeValues{KeyMode::wholeLower, 0x03, 0x00},
                              KeyModeValues{KeyMode::xFade, 0x00, 0x01},      KeyModeValues{KeyMode::tVoice, 0x00, 0x02}};

/// Values of the parameters of a bend range; the first one has no effect for 12 semitones (RQ-PAT-003).
struct BendRangeValues
{
    int semitones;
    std::optional<int> value;
    int extension;
};

// FACT-VEC-218, FACT-VEC-219
constexpr std::array bendRanges{BendRangeValues{2, 0x00, 0x00}, BendRangeValues{3, 0x20, 0x00}, BendRangeValues{4, 0x40, 0x00},
                                BendRangeValues{7, 0x60, 0x00}, BendRangeValues{12, std::nullopt, 0x01}};

/// Value of 33H and 34H in a Patch that does not have them: neither X-Fade nor T-Voice, and no bend range of 12 semitones
/// (RQ-PAT-004, FACT-VEC-219, FACT-VEC-246).
constexpr int missingPatchValue = 0;

/// Item of the key that stands for a whole Tone or Patch (RQ-TON-002, DEC-MID-003).
constexpr int wholeSound = -1;

/// Key of a whole Tone or Patch in the queue (RQ-TON-002, DEC-MID-003).
constexpr midi::Key wholeKeyOf(Target target) noexcept
{
    return {static_cast<int>(target), wholeSound};
}

/// Key of a value in the queue (RQ-MID-006, DEC-MID-003).
constexpr midi::Key keyOf(ParameterId parameter) noexcept
{
    return {static_cast<int>(parameter.target), parameter.number};
}

/// Value that a key of the queue stands for (RQ-MID-006, DEC-MID-003).
constexpr ParameterId parameterOf(midi::Key key) noexcept
{
    return {static_cast<Target>(key.target), key.item};
}

constexpr int channelMask = 0x0F;
constexpr std::size_t controllerSize = 3;

/// Controller of a message; nothing for another message (RQ-MID-015).
std::optional<ControllerValue> controllerOf(std::span<const std::uint8_t> bytes)
{
    if (bytes.size() != controllerSize || (bytes[0] & ~channelMask) != controlChange || !jx10::isDataValue(bytes[1])
        || !jx10::isDataValue(bytes[2]))
        return std::nullopt;
    return ControllerValue{bytes[1], bytes[2]};
}

constexpr int noteOff = 0x80;
constexpr int programChange = 0xC0;
constexpr int channelPressure = 0xD0;
constexpr int systemStart = 0xF0;
constexpr int allNotesOffController = 123;
constexpr int noteOn = 0x90;
constexpr int controllerStatus = 0xB0;
constexpr int holdPedal = 64;
constexpr int pedalDown = 64;
constexpr int usualRelease = 64;
/// Time between two readings of what the host plays (RQ-DAW-020, DEC-DAW-013).
constexpr std::chrono::milliseconds playingPeriod{1};

/// Number of bytes of a message with this first byte; 0 for one that MIDI does not define, a SysEx message included
/// (RQ-STA-005, RQ-STA-011).
constexpr std::size_t sizeOf(int status) noexcept
{
    if (status < noteOff)
        return 0;
    if (status < systemStart)
        return (status & ~channelMask) == programChange || (status & ~channelMask) == channelPressure ? 2 : 3;
    switch (status)
    {
    case 0xF1:
    case 0xF3:
        return 2;
    case 0xF2:
        return 3;
    case 0xF6:
    case 0xF8:
    case 0xFA:
    case 0xFB:
    case 0xFC:
    case 0xFE:
    case 0xFF:
        return 1;
    default:
        return 0;
    }
}

/// Tells whether the bytes are one whole message that can be played: an output takes anything else for a failure
/// (RQ-STA-005, RQ-STA-011, DEC-STA-007).
bool isPlayable(std::span<const std::uint8_t> bytes)
{
    return !bytes.empty() && bytes.size() == sizeOf(bytes.front())
           && std::ranges::all_of(bytes.subspan(1), [](int byte) { return jx10::isDataValue(byte); });
}

} // namespace

// RQ-MID-009, RQ-MID-014, DEC-MID-006: the starting sound has a value for each number of its level, so that no message can
// hold a number too high (RQ-MID-007), and the numbers without a description are kept too (RQ-SYX-007)
SessionCore::SessionCore(const jx10::ParameterSet& descriptions, std::function<void()> dispatchRequest, HostChanges* hostChanges,
                         HostPlaying* hostPlaying)
    : parameters(descriptions), requestDispatch(std::move(dispatchRequest)), host(hostChanges), hostPlayer(hostPlaying), nrpnEncoder(descriptions),
      inputNumbers(descriptions), controllerNumbers(descriptions)
{
    for (const auto target : {Target::toneA, Target::toneB, Target::patch})
    {
        auto& sound = soundOf(target);
        for (const int value : descriptions.startingValues(levelOf(target)))
            sound.cells.push_back({value});
    }
}

// RQ-TON-001, RQ-MID-008
std::vector<SoundChange> SessionCore::change(ParameterId parameter, int value, Origin origin)
{
    const std::lock_guard lock(mutex);
    if (origin == Origin::synth || !holds(parameter) || !jx10::isDataValue(value))
        return {};
    return write(parameter, value, origin);
}

// RQ-TON-001, RQ-TON-003, RQ-MID-004, RQ-MID-006, RQ-MID-009, RQ-STA-007, DEC-MID-004
std::vector<SoundChange> SessionCore::write(ParameterId parameter, int value, Origin origin)
{
    std::vector changed{parameter};
    if (isShared(parameter, origin))
        changed.push_back({otherTone(parameter.target), parameter.number});
    std::vector<SoundChange> changes;
    for (const auto& each : changed)
    {
        write(each, value);
        if (isSent(origin))
            queueChange(each);
        changes.push_back({each.target, origin, {each.number}});
    }
    return changes;
}

// RQ-TON-003
void SessionCore::setLink(bool isOn)
{
    const std::lock_guard lock(mutex);
    isLinkOn = isOn;
}

// RQ-TON-003
bool SessionCore::isLinked() const
{
    const std::lock_guard lock(mutex);
    return isLinkOn;
}

// RQ-TON-002, RQ-MID-004, RQ-MID-006: without a message for a whole Tone, what already waits leaves with the new values
std::vector<SoundChange> SessionCore::copyTone(Target source)
{
    if (levelOf(source) != jx10::Level::tone)
        return {};
    const std::lock_guard lock(mutex);
    const auto target = otherTone(source);
    SoundChange change{target, Origin::user, {}};
    for (int number = 0; holds({source, number}); ++number)
    {
        write({target, number}, *cellOf({source, number}).value);
        change.numbers.push_back(number);
    }
    if (isOutputOpen && !chosenEncoder().wholeUnavailability())
        queueWhole(target);
    return {change};
}

// RQ-TON-004, RQ-PAT-005, RQ-MID-004
std::vector<SoundChange> SessionCore::setName(Target target, std::string_view name)
{
    const auto& field = parameters.nameField(levelOf(target));
    const auto characters = field.completed(name);
    if (!characters)
        return {};
    std::vector<jx10::ParameterChange> values;
    for (int number = field.firstSysexNumber; const char character : *characters)
        values.push_back({number++, character});
    const std::lock_guard lock(mutex);
    return {writeAndQueue(target, values, Origin::user)};
}

// RQ-PAT-002
std::vector<SoundChange> SessionCore::chooseKeyMode(KeyMode mode)
{
    const std::lock_guard lock(mutex);
    return {writeAndQueue(Target::patch, valuesOf(mode), Origin::user)};
}

// RQ-PAT-003
std::vector<SoundChange> SessionCore::chooseBendRange(int semitones)
{
    const auto values = valuesOf(BendRange{semitones});
    if (values.empty())
        return {};
    const std::lock_guard lock(mutex);
    return {writeAndQueue(Target::patch, values, Origin::user)};
}

// RQ-DAW-004, DEC-DAW-005
void SessionCore::readHost()
{
    const std::lock_guard lock(mutex);
    applyHost();
}

// RQ-DAW-004, DEC-MID-006
std::vector<SoundChange> SessionCore::takeHostChanges()
{
    const std::lock_guard lock(mutex);
    return std::exchange(untoldHostChanges, {});
}

// RQ-DAW-006, RQ-SYC-005, DEC-DAW-009: the synthesizer has another sound, whose program number is not that of the project; its memory may
// not hold that of the project
std::vector<SoundChange> SessionCore::replaceSound(const SoundValues& values)
{
    const std::lock_guard lock(mutex);
    if (host != nullptr)
        (void)host->take();
    untoldHostChanges.clear();
    queue.removeIf([](const midi::Key&) { return true; });
    std::vector<SoundChange> changes;
    for (const auto target : {Target::toneA, Target::toneB, Target::patch})
    {
        auto& sound = soundOf(target);
        sound.isUnconfirmed = true;
        sound.isEdited = true;
        sound.program.reset();
        SoundChange change{target, Origin::project, {}};
        for (ParameterId parameter{target, 0}; holds(parameter); ++parameter.number)
        {
            cellOf(parameter) = {values[static_cast<std::size_t>(target)][static_cast<std::size_t>(parameter.number)],
                                 ++lastMoment};
            change.numbers.push_back(parameter.number);
        }
        changes.push_back(std::move(change));
    }
    return changes;
}

// RQ-DAW-006
SoundValues SessionCore::sound()
{
    std::unique_lock lock(mutex);
    applyHost();
    SoundValues values;
    for (const auto target : {Target::toneA, Target::toneB, Target::patch})
        for (const auto& cell : soundOf(target).cells)
            values[static_cast<std::size_t>(target)].push_back(cell.value);
    if (!untoldHostChanges.empty())
        askDispatch(std::move(lock));
    return values;
}

// RQ-PAT-004, RQ-MID-004, RQ-MID-006: after a Patch message without 33H and 34H, the JX-10 keeps those of its present Patch
// (FACT-HWT-134). They are unknown after such a message only, that is one from an old file.
std::optional<std::vector<SoundChange>> SessionCore::sendPatch()
{
    const std::lock_guard lock(mutex);
    if (!isOutputOpen || chosenEncoder().wholeUnavailability())
        return std::nullopt;
    auto changes = completePatch(Origin::user);
    queueWhole(Target::patch);
    return changes;
}

// RQ-DAW-008, RQ-DAW-009, RQ-DAW-011, RQ-DAW-017, RQ-MID-004, RQ-PAT-004, DEC-DAW-009: the Patch is the first one, since its Tone numbers could make the JX-10 load its own Tones (FACT-VEC-158, FACT-VEC-203).
std::optional<std::vector<SoundChange>> SessionCore::sendSound()
{
    const std::lock_guard lock(mutex);
    if (!isOutputOpen || chosenEncoder().wholeUnavailability())
        return std::nullopt;
    awaitedAnswer.reset(); // RQ-SYC-007: the Patch asked again would replace this sound
    auto changes = completePatch(Origin::project);
    queue.removeIf([](const midi::Key&) { return true; });
    for (const auto target : {Target::patch, Target::toneA, Target::toneB})
        queueWhole(target);
    return changes;
}

// RQ-MID-007, RQ-MID-009
std::optional<int> SessionCore::value(ParameterId parameter) const
{
    const std::lock_guard lock(mutex);
    if (!holds(parameter))
        return std::nullopt;
    return soundOf(parameter.target).cells[static_cast<std::size_t>(parameter.number)].value;
}

// RQ-SYC-002, RQ-SYC-005, RQ-SYC-007, DEC-SYC-001: what the host has changed until now belongs to the earlier Patch
std::vector<SoundChange> SessionCore::choosePatch(int number)
{
    const std::lock_guard lock(mutex);
    if (number < 0 || number > highestPatchNumber || !acceptsPlayed)
        return {};
    applyHost();
    selectPatch(number);
    awaitedAnswer->canAskAgain = true;
    return forgetEarlierPatch(number, patchSelectedAt);
}

// RQ-SYC-003, DEC-SYC-002: what waits belongs to the earlier Tone. The Patch holds the number, so that it is edited.
std::vector<SoundChange> SessionCore::chooseTone(Target tone, int number)
{
    if (levelOf(tone) != jx10::Level::tone || number < 0 || number > highestToneNumber)
        return {};
    const ParameterId holder{Target::patch, patchNumber(tone == Target::toneA ? upperToneId : lowerToneId)};
    const std::lock_guard lock(mutex);
    if (!isOutputOpen || chosenEncoder().unavailability(holder))
        return {};
    applyHost();
    queue.removeIf([&](const midi::Key& key) { return key.target == wholeKeyOf(tone).target; });
    std::vector changes{writeAndQueue(Target::patch, {{holder.number, number}}, Origin::user)};
    auto& sound = soundOf(tone);
    sound.program = number;
    sound.isUnconfirmed = true;
    judgeEdits(tone, lastMoment);
    changes.push_back({tone, Origin::synth, {}});
    return changes;
}

// RQ-SYC-005, DEC-SYC-003
bool SessionCore::wouldLoseEdits(Target chosen) const
{
    const std::lock_guard lock(mutex);
    if (chosen != Target::patch)
        return soundOf(chosen).isEdited;
    return std::ranges::any_of(sounds, &Sound::isEdited);
}

// RQ-MID-013, RQ-SYC-001
std::optional<int> SessionCore::program(Target target) const
{
    const std::lock_guard lock(mutex);
    return soundOf(target).program;
}

// RQ-MID-013
bool SessionCore::isUnconfirmed(Target target) const
{
    const std::lock_guard lock(mutex);
    return soundOf(target).isUnconfirmed;
}

// RQ-MID-004, DEC-MID-005
std::optional<Unavailability> SessionCore::unavailability(ParameterId parameter) const
{
    const std::lock_guard lock(mutex);
    return holds(parameter) ? chosenEncoder().unavailability(parameter) : Unavailability::unknownNumber;
}

// RQ-MID-004, DEC-MID-005
std::optional<Unavailability> SessionCore::wholeUnavailability() const
{
    const std::lock_guard lock(mutex);
    return chosenEncoder().wholeUnavailability();
}

// RQ-MID-005
void SessionCore::setDelay(midi::Duration delay)
{
    const std::lock_guard lock(mutex);
    queue.setDelay(delay);
}

// RQ-STA-016, DEC-STA-002
midi::Duration SessionCore::currentDelay() const
{
    const std::lock_guard lock(mutex);
    return queue.delay();
}

// RQ-MID-002, RQ-MID-004, DEC-MID-005: the messages are made when they leave, so that what stays needs no change
bool SessionCore::chooseTransport(Transport transport)
{
    const std::lock_guard lock(mutex);
    chosenTransport = transport;
    bool isDropped = false;
    queue.removeIf(
        [&](const midi::Key& key)
        {
            const auto reason = key.item == wholeSound ? chosenEncoder().wholeUnavailability()
                                                       : chosenEncoder().unavailability(parameterOf(key));
            isDropped = isDropped || reason.has_value();
            return reason.has_value();
        });
    return isDropped;
}

// RQ-MID-002, RQ-GUI-012
Transport SessionCore::currentTransport() const
{
    const std::lock_guard lock(mutex);
    return chosenTransport;
}

// RQ-MID-001, RQ-STA-005, RQ-STA-012
bool SessionCore::chooseChannel(int number)
{
    if (number < lowestChannel || number > highestChannel)
        return false;
    const std::lock_guard lock(mutex);
    if (!chosenPlayingChannel && number != channel + lowestChannel)
    {
        releaseNotes();
        endHostNotes();
    }
    channel = number - lowestChannel;
    return true;
}

// RQ-STA-005, RQ-STA-012
bool SessionCore::choosePlayingChannel(std::optional<int> number)
{
    if (number && (*number < lowestChannel || *number > highestChannel))
        return false;
    const std::lock_guard lock(mutex);
    const auto chosen = number ? std::optional(*number - lowestChannel) : std::nullopt;
    if (chosen.value_or(channel) != usedPlayingChannel())
    {
        releaseNotes();
        endHostNotes();
    }
    chosenPlayingChannel = chosen;
    return true;
}

// RQ-STA-005
std::optional<int> SessionCore::playingChannel() const
{
    const std::lock_guard lock(mutex);
    return chosenPlayingChannel ? std::optional(*chosenPlayingChannel + lowestChannel) : std::nullopt;
}

// RQ-STA-012
void SessionCore::setNoteRelease(bool isOn)
{
    const std::lock_guard lock(mutex);
    isReleaseOn = isOn;
}

// RQ-STA-012
bool SessionCore::releasesNotes() const
{
    const std::lock_guard lock(mutex);
    return isReleaseOn;
}

// RQ-MID-001, RQ-GUI-012
int SessionCore::currentChannel() const
{
    const std::lock_guard lock(mutex);
    return channel + lowestChannel;
}

// RQ-STA-007, RQ-STA-009
void SessionCore::assignControllers(std::vector<ControllerAssignment> newAssignments)
{
    const std::lock_guard lock(mutex);
    assignments = std::move(newAssignments);
}

// RQ-STA-010
void SessionCore::holdParameter(std::optional<ParameterId> parameter)
{
    const std::lock_guard lock(mutex);
    heldParameter = parameter;
}

// RQ-MID-001, RQ-MID-009, RQ-STA-005, RQ-DAW-018, DEC-STA-008
void SessionCore::startOutput(std::function<void()> wakeSending)
{
    const std::lock_guard lock(mutex);
    ++outputOpening;
    isOutputOpen = true;
    acceptsPlayed = true;
    wake = std::move(wakeSending);
    notesOfHost.reset();
    isPedalOfHostDown = false;
    if (hostPlayer != nullptr)
        hostPlayer->forget();
}

// RQ-STA-012, RQ-DAW-019, DEC-STA-015: failed() ends the wait too
void SessionCore::finishOutput(midi::Duration limit)
{
    std::unique_lock lock(mutex);
    queue.removeIf([](const midi::Key&) { return true; });
    releaseNotes();
    endHostNotes();
    acceptsPlayed = false;
    playedHasLeft.wait_for(lock, limit, [this] { return played.empty() && !isPlayedLeaving; });
}

// RQ-MID-001, RQ-MID-009, RQ-STA-005, RQ-SYC-007: the thread to wake is about to end
void SessionCore::stopOutput()
{
    const std::lock_guard lock(mutex);
    isOutputOpen = false;
    acceptsPlayed = false;
    wake = {};
    awaitedAnswer.reset();
    played.clear();
    isPlayedLeaving = false;
    queue.removeIf([](const midi::Key&) { return true; });
}

// RQ-MID-001: what the earlier input has lost is forgotten with what it has given
std::uint64_t SessionCore::changeInput()
{
    const std::lock_guard lock(mutex);
    isMessageLost = false;
    inputNumbers.restart();
    return ++inputOpening;
}

// RQ-STA-001, DEC-STA-008
std::uint64_t SessionCore::startController()
{
    const std::lock_guard lock(mutex);
    isControllerOpen = true;
    controllerNumbers.restart();
    return ++controllerOpening;
}

// RQ-STA-001, RQ-STA-012
void SessionCore::stopController()
{
    const std::lock_guard lock(mutex);
    releaseNotes();
    isControllerOpen = false;
    ++controllerOpening;
}

// RQ-STA-001, RQ-STA-003
void SessionCore::abandonController()
{
    const std::lock_guard lock(mutex);
    isControllerOpen = false;
    ++controllerOpening;
}

// RQ-MID-007, DEC-MID-006
std::size_t SessionCore::startDispatch()
{
    const std::lock_guard lock(mutex);
    isDispatchRequested = false;
    return inbox.size();
}

// RQ-MID-010: the failure of an output closed since then is dropped, even if the same port was opened again
std::optional<midi::PortFailure> SessionCore::takeFailure()
{
    const std::lock_guard lock(mutex);
    const auto taken = std::exchange(outputFailure, std::nullopt);
    if (!taken || !isOutputOpen || taken->opening != outputOpening)
        return std::nullopt;
    return taken->failure;
}

// RQ-MID-001, RQ-MID-007, RQ-MID-008, RQ-MID-013, RQ-STA-020, RQ-STA-021, DEC-MID-006, DEC-STA-011: the messages stay in the inbox
// until their turn, since the observer of the previous one may have changed the input. A lost message is older than all those that
// wait, so that a whole Tone or Patch among them confirms its values.
std::vector<SoundChange> SessionCore::applyNext()
{
    const std::lock_guard lock(mutex);
    if (inbox.empty())
        return {};
    const auto received = std::move(inbox.front());
    inbox.pop_front();
    if (const auto* const edit = std::get_if<ControllerEdit>(&received.content))
    {
        if (received.opening != controllerOpening || received.receivedAt < patchSelectedAt)
            return {};
        return std::visit([this](const auto& message) { return take(message); }, *edit);
    }
    if (received.opening != inputOpening)
        return {};
    auto changes = std::exchange(isMessageLost, false) ? doubtWholeSound() : std::vector<SoundChange>{};
    const auto applied =
        std::visit([&](const auto& message) { return apply(message, received.receivedAt); }, std::get<SoundEdit>(received.content));
    changes.insert(changes.end(), applied.begin(), applied.end());
    return changes;
}

// RQ-MID-007, RQ-MID-015, DEC-MID-006: what is not a message of the JX-10, such as an active sensing, is refused at its first
// bytes. It takes neither the lock nor the message thread, like a bulk dump.
void SessionCore::receive(std::uint64_t opening, std::span<const std::uint8_t> bytes)
{
    if (const auto controller = controllerOf(bytes); controller && NrpnReader::reads(controller->number))
    {
        receiveNumber(opening, bytes[0] & channelMask, *controller);
        return;
    }
    auto decoded = jx10::decode(bytes);
    auto* message = std::get_if<jx10::Message>(&decoded);
    if (message == nullptr)
        return;
    std::visit(
        [&](auto&& content)
        {
            if constexpr (std::is_constructible_v<SoundEdit, decltype(content)>)
                keepReceived(opening, std::move(content));
        },
        std::move(*message));
}

// RQ-STA-014, DEC-STA-016
std::uint32_t SessionCore::sentCount() const noexcept
{
    return sentMessages;
}

// RQ-STA-005, RQ-STA-006, RQ-STA-011, RQ-STA-020, RQ-STA-021, DEC-STA-008, DEC-STA-009: nothing here waits for the message thread. Of the
// SysEx messages, only those that change the sound being edited are taken.
void SessionCore::receiveController(std::uint64_t opening, std::span<const std::uint8_t> bytes)
{
    std::optional<ControllerEdit> edit;
    if (!bytes.empty() && bytes.front() == systemStart)
    {
        auto decoded = jx10::decode(bytes);
        auto* const message = std::get_if<jx10::Message>(&decoded);
        if (message == nullptr)
            return;
        if (auto* const parameter = std::get_if<jx10::ParameterMessage>(message))
            edit = std::move(*parameter);
        else if (auto* const sound = std::get_if<jx10::SoundMessage>(message))
            edit = std::move(*sound);
        else
            return;
    }
    else if (!isPlayable(bytes))
        return;

    std::unique_lock lock(mutex);
    if (opening != controllerOpening)
        return;
    if (const auto controller = controllerOf(bytes))
    {
        if (isAssigned(controller->number))
            edit = *controller;
        else if (NrpnReader::reads(controller->number))
        {
            const int channelReceived = bytes.front() & channelMask;
            const auto reading = controllerNumbers.read(channelReceived, *controller);
            if (const auto* const other = std::get_if<std::vector<ControllerValue>>(&reading))
            {
                std::vector<midi::Bytes> together;
                for (const auto& each : *other)
                    together.push_back(controllerMessage(usedPlayingChannel(), each));
                play(std::move(together));
            }
            const auto* const change = std::get_if<NrpnChange>(&reading);
            if (change == nullptr)
                return;
            edit = NrpnMessage{channelReceived, *change};
        }
    }
    if (edit)
    {
        keep(opening, std::move(*edit));
        askDispatch(std::move(lock));
        return;
    }
    if (!acceptsPlayed)
        return;
    const int status = bytes.front();
    if ((status & ~channelMask) == programChange)
    {
        selectPatch(bytes[1]);
        keep(opening, ControllerEdit{PatchSelection{bytes[1]}});
        askDispatch(std::move(lock));
        return;
    }
    midi::Bytes message(bytes.begin(), bytes.end());
    if (status < systemStart)
        message.front() = static_cast<std::uint8_t>((status & ~channelMask) | usedPlayingChannel());
    play({std::move(message)});
}

// RQ-DAW-004, RQ-DAW-015, RQ-STA-015, RQ-SYC-007, DEC-DAW-005, DEC-DAW-012, DEC-STA-007, DEC-SYC-006: the audio thread wakes nobody, so that the host is
// read again after one delay at most. What is played goes before the changes, without a pause.
midi::NextMessages SessionCore::next(midi::TimePoint now)
{
    std::unique_lock lock(mutex);
    applyHost();
    const auto nextOfHost = playHost(now);
    judgeAnswer(now);
    midi::NextMessages answer;
    if (played.empty())
        answer = nextQueued(now);
    else
    {
        answer.messages = std::move(played.front());
        played.pop_front();
        isPlayedLeaving = true;
    }
    isLeavingCounted = !answer.messages.empty() && !isActiveSensing(answer.messages.front());
    if (awaitedAnswer && awaitedAnswer->limit)
        answer.askAgainAt = std::min(answer.askAgainAt.value_or(midi::TimePoint::max()), *awaitedAnswer->limit);
    if (host != nullptr)
        answer.askAgainAt = std::min(answer.askAgainAt.value_or(midi::TimePoint::max()), now + queue.delay());
    if (nextOfHost)
        answer.askAgainAt = std::min(answer.askAgainAt.value_or(midi::TimePoint::max()), *nextOfHost);
    if (!untoldHostChanges.empty())
        askDispatch(std::move(lock));
    return answer;
}

// RQ-MID-002, RQ-MID-004 to RQ-MID-006, RQ-TON-002, RQ-TON-003, DEC-MID-003, DEC-MID-005: only known values with valid numbers, that
// the transport can carry, are queued, so that the encoders cannot throw.
midi::NextMessages SessionCore::nextQueued(midi::TimePoint now)
{
    const auto key = queue.take(now);
    if (!key)
        return {{}, queue.nextTime()};
    if (key->item == wholeSound)
        return {takeWhole(static_cast<Target>(key->target)), std::nullopt};
    const auto parameter = parameterOf(*key);
    beingSent = {parameter};
    if (auto messages = takeForBothTones(parameter); !messages.empty())
        return {std::move(messages), std::nullopt};
    return {chosenEncoder().encode(parameter, *cellOf(parameter).value, channel), std::nullopt};
}

// RQ-MID-005, RQ-STA-015, DEC-MID-007, DEC-STA-007: called after each answer of next(). The pause counts from the last change: a
// clock would otherwise hold them all.
void SessionCore::sent(midi::TimePoint start, midi::TimePoint returned, std::size_t byteCount)
{
    const std::lock_guard lock(mutex);
    if (isLeavingCounted)
        ++sentMessages;
    if (std::exchange(isPlayedLeaving, false))
    {
        playedHasLeft.notify_all();
        return;
    }
    queue.messageSent(start, returned, byteCount);
    ++lastMoment;
    for (const auto& parameter : beingSent)
        cellOf(parameter).changedOrSentAt = lastMoment;
    beingSent.clear();
}

// RQ-MID-010, RQ-STA-005, DEC-MID-006, DEC-MID-007: the value has not left, so that a received one can replace it
void SessionCore::failed(const midi::PortFailure& failure)
{
    std::unique_lock lock(mutex);
    beingSent.clear();
    played.clear();
    isPlayedLeaving = false;
    acceptsPlayed = false;
    playedHasLeft.notify_all();
    outputFailure = OutputFailure{outputOpening, failure};
    askDispatch(std::move(lock));
}

// RQ-MID-001, RQ-MID-007, RQ-MID-013, DEC-MID-006, DEC-MID-007
void SessionCore::keepReceived(std::uint64_t opening, SoundEdit message)
{
    std::unique_lock lock(mutex);
    keep(opening, std::move(message));
    askDispatch(std::move(lock));
}

// RQ-MID-001, RQ-MID-007, RQ-MID-013, RQ-STA-020, DEC-MID-006
void SessionCore::keep(std::uint64_t opening, std::variant<SoundEdit, ControllerEdit> content)
{
    if (inbox.size() == maximumInboxSize)
    {
        const auto& lost = inbox.front();
        isMessageLost = isMessageLost || (std::holds_alternative<SoundEdit>(lost.content) && lost.opening == inputOpening);
        inbox.pop_front();
    }
    inbox.push_back({opening, ++lastMoment, std::move(content)});
}

// RQ-STA-005
int SessionCore::usedPlayingChannel() const noexcept
{
    return chosenPlayingChannel.value_or(channel);
}

// RQ-STA-005, RQ-STA-011, RQ-STA-015, DEC-STA-007, DEC-STA-008: a line that is full means that the output blocks, and the end of a
// note may be among what is lost
void SessionCore::play(std::vector<midi::Bytes> together)
{
    if (!acceptsPlayed)
        return;
    if (played.size() == maximumPlayedCount)
    {
        played.clear();
        played.push_back({controllerMessage(usedPlayingChannel(), {allNotesOffController, 0})});
    }
    played.push_back(std::move(together));
    if (wake)
        wake();
}

// RQ-STA-012: without a controller input, no note is held by SuperJX
void SessionCore::releaseNotes()
{
    if (isReleaseOn && isControllerOpen)
        play({controllerMessage(usedPlayingChannel(), {allNotesOffController, 0})});
}

// RQ-DAW-018, RQ-DAW-020, DEC-DAW-013: gives the time of the next reading
std::optional<midi::TimePoint> SessionCore::playHost(midi::TimePoint now)
{
    if (hostPlayer == nullptr || !acceptsPlayed || !hostPlayer->isCalled())
        return std::nullopt;
    auto taken = hostPlayer->take();
    if (taken.isIncomplete)
        endHostNotes();
    for (auto& message : taken.messages)
    {
        followHostNote(message);
        message.front() = static_cast<std::uint8_t>((message.front() & ~channelMask) | usedPlayingChannel());
        play({std::move(message)});
    }
    return now + playingPeriod;
}

// RQ-DAW-019
void SessionCore::followHostNote(const midi::Bytes& message)
{
    if (message.size() < 3)
        return;
    const int kind = message[0] & ~channelMask;
    if (kind == noteOn || kind == noteOff)
        notesOfHost.set(message[1], kind == noteOn && message[2] > 0);
    else if (kind == controllerStatus && message[1] == holdPedal)
        isPedalOfHostDown = message[2] >= pedalDown;
}

// RQ-DAW-019: one message for each note, since the JX-10 may not know "all notes off"
void SessionCore::endHostNotes()
{
    const auto channelBits = usedPlayingChannel();
    for (std::size_t note = 0; note < notesOfHost.size(); ++note)
        if (notesOfHost.test(note))
            play({{static_cast<std::uint8_t>(noteOff | channelBits), static_cast<std::uint8_t>(note), usualRelease}});
    if (isPedalOfHostDown)
        play({controllerMessage(channelBits, {holdPedal, 0})});
    notesOfHost.reset();
    isPedalOfHostDown = false;
}

// RQ-STA-007
bool SessionCore::isAssigned(int controller) const noexcept
{
    return std::ranges::find(assignments, controller, &ControllerAssignment::controller) != assignments.end();
}

// RQ-STA-010, RQ-TON-003: with the link on, the pointer moves both Tones
bool SessionCore::isHeld(const SoundChoice& choice) const noexcept
{
    if (!heldParameter || !choice.holds(heldParameter->number))
        return false;
    const bool isForBoth = isLinkOn && levelOf(choice.target) == jx10::Level::tone && levelOf(heldParameter->target) == jx10::Level::tone;
    return choice.target == heldParameter->target || isForBoth;
}

// RQ-STA-006, RQ-STA-012, RQ-SYC-002, RQ-SYC-007, DEC-STA-011, DEC-SYC-001: what waits belongs to the earlier Patch
void SessionCore::selectPatch(int number)
{
    awaitedAnswer = AwaitedAnswer{number};
    releaseNotes();
    queue.removeIf([](const midi::Key&) { return true; });
    play({{static_cast<std::uint8_t>(programChange | channel), static_cast<std::uint8_t>(number)}});
    patchSelectedAt = ++lastMoment;
}

// RQ-SYC-007, DEC-SYC-006: called by the sending thread. The limit counts from the first question that follows the program change. The
// messages that wait for the message thread may complete the answer.
void SessionCore::judgeAnswer(midi::TimePoint now)
{
    if (!awaitedAnswer || !played.empty())
        return;
    auto& limit = awaitedAnswer->limit;
    if (!limit || (now >= *limit && !inbox.empty()))
        limit = now + longestAnswer;
    if (now < *limit)
        return;
    const auto answer = *std::exchange(awaitedAnswer, std::nullopt);
    if (answer.canAskAgain && isAnswerCut(answer))
        selectPatch(answer.number);
}

// RQ-SYC-007: false after an edit, which a second loading would lose, and after the choice of another Patch
bool SessionCore::isAnswerCut(const AwaitedAnswer& answer) const noexcept
{
    return answer.hasBegun && soundOf(Target::patch).program == answer.number && std::ranges::none_of(sounds, &Sound::isEdited)
           && std::ranges::any_of(sounds, &Sound::isUnconfirmed);
}

// RQ-SYC-002, RQ-SYC-004, RQ-SYC-005, RQ-STA-006, RQ-MID-013: the Tones of another Patch have other numbers. Without a number, whether
// something was loaded is not known, so that the edits stay.
std::vector<SoundChange> SessionCore::forgetEarlierPatch(std::optional<int> number, Moment loadedAt)
{
    for (const auto target : {Target::patch, Target::toneA, Target::toneB})
    {
        soundOf(target).program.reset();
        if (number)
            judgeEdits(target, loadedAt);
    }
    soundOf(Target::patch).program = number;
    return doubtWholeSound();
}

// RQ-SYC-005, DEC-SYC-003: only a value that is newer than the loading is still an edit. A Patch asked here was loaded at the program
// change, long before its answer.
void SessionCore::judgeEdits(Target target, Moment loadedAt) noexcept
{
    if (awaitedAnswer)
        loadedAt = std::min(loadedAt, patchSelectedAt);
    bool isEdited = false;
    for (ParameterId parameter{target, 0}; holds(parameter) && !isEdited; ++parameter.number)
        isEdited = isNewerHere(parameter, loadedAt);
    soundOf(target).isEdited = isEdited;
}

// RQ-MID-015, DEC-STA-009
void SessionCore::receiveNumber(std::uint64_t opening, int channelReceived, ControllerValue controller)
{
    NrpnReading reading;
    {
        const std::lock_guard lock(mutex);
        if (opening != inputOpening)
            return;
        reading = inputNumbers.read(channelReceived, controller);
    }
    if (const auto* const change = std::get_if<NrpnChange>(&reading))
        keepReceived(opening, NrpnMessage{channelReceived, *change});
}

// RQ-MID-007, RQ-MID-010, DEC-MID-006
void SessionCore::askDispatch(std::unique_lock<std::mutex> lock)
{
    const bool isAlreadyRequested = std::exchange(isDispatchRequested, true);
    lock.unlock();
    if (!isAlreadyRequested)
        requestDispatch();
}

// RQ-TON-001
SessionCore::Sound& SessionCore::soundOf(Target target) noexcept
{
    return sounds[static_cast<std::size_t>(target)];
}

// RQ-TON-001
const SessionCore::Sound& SessionCore::soundOf(Target target) const noexcept
{
    return sounds[static_cast<std::size_t>(target)];
}

// RQ-MID-007
bool SessionCore::holds(ParameterId parameter) const noexcept
{
    return parameter.number >= 0 && static_cast<std::size_t>(parameter.number) < soundOf(parameter.target).cells.size();
}

// RQ-TON-001: the number must be one of the sound
SessionCore::Cell& SessionCore::cellOf(ParameterId parameter) noexcept
{
    return soundOf(parameter.target).cells[static_cast<std::size_t>(parameter.number)];
}

// RQ-MID-002, DEC-MID-005
const Encoder& SessionCore::chosenEncoder() const noexcept
{
    if (chosenTransport == Transport::nrpn)
        return nrpnEncoder;
    return sysExEncoder;
}

// RQ-MID-009, RQ-SYC-005, DEC-MID-007, DEC-SYC-003: value set on this side, which no message received before can replace, even if it is never
// sent
void SessionCore::write(ParameterId parameter, int newValue) noexcept
{
    soundOf(parameter.target).isEdited = true;
    cellOf(parameter) = {newValue, ++lastMoment};
}

// RQ-TON-003, DEC-MID-004: tells whether both Tones take a value; a name is not a parameter
bool SessionCore::isShared(ParameterId parameter, Origin origin) const noexcept
{
    return isLinkOn && origin == Origin::user && levelOf(parameter.target) == jx10::Level::tone
           && parameters.findBySysex(jx10::Level::tone, parameter.number) != nullptr;
}

// RQ-MID-006, DEC-MID-003: tells whether the current value will leave, alone or in a whole sound
bool SessionCore::isWaiting(ParameterId parameter) const noexcept
{
    return queue.contains(keyOf(parameter)) || queue.contains(wholeKeyOf(parameter.target));
}

// RQ-MID-004, RQ-MID-006, RQ-MID-009, DEC-MID-003: queues a value, unless it cannot be sent or already waits
void SessionCore::queueChange(ParameterId parameter)
{
    if (isOutputOpen && !chosenEncoder().unavailability(parameter) && !isWaiting(parameter))
        queue.add(keyOf(parameter));
}

// RQ-DAW-002, RQ-DAW-004, DEC-DAW-005, DEC-MID-004: each change acts alone, whatever the link. What to tell is joined for each
// target, since the message thread can be late.
void SessionCore::applyHost()
{
    if (host == nullptr)
        return;
    for (const auto& hostChange : host->take())
    {
        SoundChange change;
        if (const auto* single = std::get_if<HostValue>(&hostChange))
            change = writeAndQueue(single->parameter.target, {{single->parameter.number, single->value}}, Origin::host);
        else if (const auto* mode = std::get_if<KeyMode>(&hostChange))
            change = writeAndQueue(Target::patch, valuesOf(*mode), Origin::host);
        else
            change = writeAndQueue(Target::patch, valuesOf(std::get<BendRange>(hostChange)), Origin::host);
        const auto untold = std::ranges::find(untoldHostChanges, change.target, &SoundChange::target);
        if (untold == untoldHostChanges.end())
        {
            untoldHostChanges.push_back(change);
            continue;
        }
        for (const int number : change.numbers)
            if (std::ranges::find(untold->numbers, number) == untold->numbers.end())
                untold->numbers.push_back(number);
    }
}

// RQ-TON-004, RQ-PAT-002, RQ-PAT-003, RQ-PAT-005, RQ-DAW-004: values set together, told at once
SoundChange SessionCore::writeAndQueue(Target target, const std::vector<jx10::ParameterChange>& values, Origin origin)
{
    SoundChange change{target, origin, {}};
    for (const auto& [number, value] : values)
    {
        write({target, number}, value);
        queueChange({target, number});
        change.numbers.push_back(number);
    }
    return change;
}

// RQ-PAT-002, RQ-DAW-002: values of both parameters of a key mode
std::vector<jx10::ParameterChange> SessionCore::valuesOf(KeyMode mode) const
{
    const auto& chosen = *std::ranges::find(keyModes, mode, &KeyModeValues::mode);
    return {{patchNumber(keyModeId), chosen.value}, {patchNumber(keyModeExtensionId), chosen.extension}};
}

// RQ-PAT-003, RQ-DAW-002: values of the parameters of a bend range; none if the JX-10 does not have it
std::vector<jx10::ParameterChange> SessionCore::valuesOf(BendRange range) const
{
    const auto chosen = std::ranges::find(bendRanges, range.semitones, &BendRangeValues::semitones);
    if (chosen == bendRanges.end())
        return {};
    std::vector<jx10::ParameterChange> values;
    if (chosen->value)
        values.push_back({patchNumber(bendRangeId), *chosen->value});
    values.push_back({patchNumber(bendRangeExtensionId), chosen->extension});
    return values;
}

// RQ-PAT-002, RQ-PAT-003, DEC-PRM-003: the ROM family must describe this parameter
int SessionCore::patchNumber(std::string_view identifier) const
{
    return parameters.find(identifier)->sysexNumber;
}

// RQ-TON-002, RQ-MID-006, DEC-MID-003: a whole sound replaces the waiting values, which it holds
void SessionCore::queueWhole(Target target)
{
    const auto whole = wholeKeyOf(target);
    queue.removeIf([&](const midi::Key& key) { return key.target == whole.target && key != whole; });
    queue.add(whole);
}

// RQ-PAT-004, RQ-DAW-008: gives a value to those that an old file does not have, and what to tell if there are some
std::vector<SoundChange> SessionCore::completePatch(Origin origin)
{
    std::vector<jx10::ParameterChange> missing;
    for (ParameterId parameter{Target::patch, 0}; holds(parameter); ++parameter.number)
        if (!cellOf(parameter).value)
            missing.push_back({parameter.number, missingPatchValue});
    if (missing.empty())
        return {};
    return {writeAndQueue(Target::patch, missing, origin)};
}

// RQ-TON-002, RQ-MID-006: message of a whole sound, with the values of this moment. They are all known: only those of a Patch
// can become unknown, never while it waits, and completePatch() comes first.
std::vector<midi::Bytes> SessionCore::takeWhole(Target target)
{
    jx10::Bytes values;
    beingSent.clear();
    for (ParameterId parameter{target, 0}; holds(parameter); ++parameter.number)
    {
        values.push_back(static_cast<std::uint8_t>(*cellOf(parameter).value));
        beingSent.push_back(parameter);
    }
    return sysExEncoder.encodeWhole(target, std::move(values), channel);
}

// RQ-TON-003, RQ-MID-003, DEC-MID-003: while the link is on, equal values that wait for both Tones leave together if the
// transport can; nothing otherwise
std::vector<midi::Bytes> SessionCore::takeForBothTones(ParameterId parameter)
{
    if (!isLinkOn || levelOf(parameter.target) != jx10::Level::tone)
        return {};
    const ParameterId twin{otherTone(parameter.target), parameter.number};
    const auto value = cellOf(parameter).value;
    if (!queue.contains(keyOf(twin)) || cellOf(twin).value != value)
        return {};
    auto messages = chosenEncoder().encodeForBothTones(parameter.number, *value, channel);
    if (!messages.empty())
    {
        queue.removeIf([&](const midi::Key& key) { return key == keyOf(twin); });
        beingSent.push_back(twin);
    }
    return messages;
}

// RQ-MID-013: every value may differ from those of the synthesizer; one change for each target
std::vector<SoundChange> SessionCore::doubtWholeSound()
{
    std::vector<SoundChange> changes;
    for (const auto target : {Target::patch, Target::toneA, Target::toneB})
    {
        soundOf(target).isUnconfirmed = true;
        changes.push_back({target, Origin::synth, {}});
    }
    return changes;
}

// DEC-MID-007: tells whether the value of the editor was set, or reaches the synthesizer, after the reception of another one
bool SessionCore::isNewerHere(ParameterId parameter, Moment receivedAt) noexcept
{
    return isWaiting(parameter) || std::ranges::find(beingSent, parameter) != beingSent.end()
           || cellOf(parameter).changedOrSentAt > receivedAt;
}

// RQ-MID-007, RQ-MID-008, DEC-MID-007: false if the value is ignored; nothing as a value means that it becomes unknown
bool SessionCore::assignReceived(ParameterId parameter, std::optional<int> newValue, Moment receivedAt)
{
    if (!holds(parameter) || isNewerHere(parameter, receivedAt))
        return false;
    cellOf(parameter).value = newValue;
    return true;
}

// RQ-MID-007, RQ-SYC-005: values of an IPR message, which the panel gives when a parameter is edited
std::vector<SoundChange> SessionCore::apply(const jx10::ParameterMessage& message, Moment receivedAt)
{
    if (message.address.channel != channel)
        return {};
    SoundChange change{targetOf(message.address), Origin::synth, {}};
    for (const auto& received : message.changes)
        if (assignReceived({change.target, received.number}, received.value, receivedAt))
            change.numbers.push_back(received.number);
    if (change.numbers.empty())
        return {};
    soundOf(change.target).isEdited = true;
    return {change};
}

// RQ-MID-007, RQ-MID-013, RQ-SYC-005: whole Tone or Patch of an APR message; the values that it does not hold become unknown (RQ-SYX-004)
std::vector<SoundChange> SessionCore::apply(const jx10::SoundMessage& message, Moment receivedAt)
{
    if (message.address.channel != channel)
        return {};
    SoundChange change{targetOf(message.address), Origin::synth, {}};
    auto& sound = soundOf(change.target);
    for (int number = 0; holds({change.target, number}); ++number)
        if (assignReceived({change.target, number}, message.valueOf(number), receivedAt))
            change.numbers.push_back(number);
    sound.isUnconfirmed = false;
    judgeEdits(change.target, receivedAt);
    return {change};
}

// RQ-MID-013: a PGR message says which sound was loaded, not its values. With a Patch, the JX-10 loads both Tones too
// (FACT-VEC-158, FACT-VEC-203), RQ-SYC-004, RQ-SYC-007.
std::vector<SoundChange> SessionCore::apply(const jx10::ProgramMessage& message, Moment receivedAt)
{
    if (message.address.channel != channel)
        return {};
    const auto target = targetOf(message.address);
    if (target == Target::patch)
    {
        if (awaitedAnswer && awaitedAnswer->number == message.number)
            awaitedAnswer->hasBegun = true;
        return forgetEarlierPatch(message.number, receivedAt);
    }
    // RQ-SYC-005: a Tone that was not expected was chosen on the panel, and the Patch holds its number
    if (!soundOf(target).isUnconfirmed)
        soundOf(Target::patch).isEdited = true;
    soundOf(target).program = message.number;
    judgeEdits(target, receivedAt);
    soundOf(target).isUnconfirmed = true;
    return {{target, Origin::synth, {}}};
}

// RQ-MID-015, RQ-MID-008: the JX-10 sends most of these values by IPR just before, which is then not told again
std::vector<SoundChange> SessionCore::apply(const NrpnMessage& message, Moment receivedAt)
{
    if (message.channel != channel)
        return {};
    std::vector<SoundChange> changes;
    for (const auto tone : {Target::toneA, Target::toneB})
    {
        const ParameterId parameter{tone, message.change.number};
        if (message.change.tone.value_or(tone) == tone && cellOf(parameter).value != message.change.value
            && assignReceived(parameter, message.change.value, receivedAt))
        {
            soundOf(tone).isEdited = true;
            changes.push_back({tone, Origin::synth, {parameter.number}});
        }
    }
    return changes;
}

// RQ-STA-020, DEC-STA-010: a well-formed message can have a number that the sound does not have
std::vector<SoundChange> SessionCore::take(const jx10::ParameterMessage& message)
{
    if (message.address.channel != channel)
        return {};
    const auto target = targetOf(message.address);
    auto known = message.changes;
    std::erase_if(known, [&](const jx10::ParameterChange& change) { return !holds({target, change.number}); });
    if (known.empty())
        return {};
    return {writeAndQueue(target, known, Origin::controller)};
}

// RQ-STA-020, RQ-MID-004, RQ-PAT-004, DEC-STA-010: the JX-10 keeps what a short Patch does not hold (FACT-HWT-134), and so does the sound
std::vector<SoundChange> SessionCore::take(const jx10::SoundMessage& message)
{
    if (message.address.channel != channel)
        return {};
    SoundChange change{targetOf(message.address), Origin::controller, {}};
    for (ParameterId parameter{change.target, 0}; holds(parameter); ++parameter.number)
        if (const auto value = message.valueOf(parameter.number))
        {
            write(parameter, *value);
            change.numbers.push_back(parameter.number);
        }
    if (isOutputOpen && !chosenEncoder().wholeUnavailability())
    {
        if (change.target == Target::patch)
            for (const auto& completed : completePatch(Origin::controller))
                change.numbers.insert(change.numbers.end(), completed.numbers.begin(), completed.numbers.end());
        queueWhole(change.target);
    }
    return {change};
}

// RQ-STA-021, DEC-STA-010
std::vector<SoundChange> SessionCore::take(const NrpnMessage& message)
{
    std::vector<SoundChange> changes;
    for (const auto tone : {Target::toneA, Target::toneB})
        if (message.change.tone.value_or(tone) == tone)
            changes.push_back(writeAndQueue(tone, {{message.change.number, message.change.value}}, Origin::controller));
    return changes;
}

// RQ-STA-006, RQ-MID-013, RQ-SYC-004, DEC-SYC-001: whether a number of the cartridge has loaded something is not known
std::vector<SoundChange> SessionCore::take(const PatchSelection& selection)
{
    return forgetEarlierPatch(selection.number <= highestPatchNumber ? std::optional(selection.number) : std::nullopt, patchSelectedAt);
}

// RQ-STA-007, RQ-STA-008, RQ-STA-010, DEC-STA-010
std::vector<SoundChange> SessionCore::take(const ControllerValue& assigned)
{
    std::vector<SoundChange> changes;
    for (const auto& [choice, controller] : assignments)
    {
        if (controller != assigned.number || isHeld(choice))
            continue;
        const auto change = choice.changeFor(assigned.value);
        if (const auto* const single = std::get_if<HostValue>(&change))
        {
            const auto written = write(single->parameter, single->value, Origin::user);
            changes.insert(changes.end(), written.begin(), written.end());
        }
        else if (const auto* const mode = std::get_if<KeyMode>(&change))
            changes.push_back(writeAndQueue(Target::patch, valuesOf(*mode), Origin::user));
        else
            changes.push_back(writeAndQueue(Target::patch, valuesOf(std::get<BendRange>(change)), Origin::user));
    }
    return changes;
}

// RQ-STA-014
bool isActiveSensing(std::span<const std::uint8_t> message) noexcept
{
    constexpr std::uint8_t activeSensing = 0xFE;
    return !message.empty() && message.front() == activeSensing;
}

} // namespace superjx::editor
