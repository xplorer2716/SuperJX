// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/SessionCore.hpp"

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

/// Tells whether each change with this origin is sent. A value of the synthesizer never is (RQ-MID-008), and a project is
/// sent as a whole sound (DEC-MID-004).
constexpr bool isSent(Origin origin) noexcept
{
    return origin == Origin::user || origin == Origin::host;
}

} // namespace

// RQ-MID-009, RQ-MID-014, DEC-MID-006: the starting sound has a value for each number of its level, so that no message can
// hold a number too high (RQ-MID-007), and the numbers without a description are kept too (RQ-SYX-007)
SessionCore::SessionCore(const jx10::ParameterSet& descriptions, std::function<void()> dispatchRequest)
    : parameters(descriptions), requestDispatch(std::move(dispatchRequest)), nrpnEncoder(descriptions)
{
    for (const auto target : {Target::toneA, Target::toneB, Target::patch})
    {
        auto& sound = soundOf(target);
        for (const int value : descriptions.startingValues(levelOf(target)))
            sound.cells.push_back({value});
    }
}

// RQ-TON-001, RQ-TON-003, RQ-MID-004, RQ-MID-006, RQ-MID-008, RQ-MID-009, DEC-MID-004
std::vector<SoundChange> SessionCore::change(ParameterId parameter, int value, Origin origin)
{
    const std::lock_guard lock(mutex);
    if (origin == Origin::synth || !holds(parameter) || !jx10::isDataValue(value))
        return {};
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
    return {writeAndQueue(target, values)};
}

// RQ-PAT-002
std::vector<SoundChange> SessionCore::chooseKeyMode(KeyMode mode)
{
    const auto& chosen = *std::ranges::find(keyModes, mode, &KeyModeValues::mode);
    const std::lock_guard lock(mutex);
    return {writeAndQueue(Target::patch,
                          {{patchNumber(keyModeId), chosen.value}, {patchNumber(keyModeExtensionId), chosen.extension}})};
}

// RQ-PAT-003
std::vector<SoundChange> SessionCore::chooseBendRange(int semitones)
{
    const auto chosen = std::ranges::find(bendRanges, semitones, &BendRangeValues::semitones);
    if (chosen == bendRanges.end())
        return {};
    std::vector<jx10::ParameterChange> values;
    if (chosen->value)
        values.push_back({patchNumber(bendRangeId), *chosen->value});
    values.push_back({patchNumber(bendRangeExtensionId), chosen->extension});
    const std::lock_guard lock(mutex);
    return {writeAndQueue(Target::patch, values)};
}

// RQ-PAT-004, RQ-MID-004, RQ-MID-006, DEC-MID-003: 33H or 34H, if only one of them is known, leaves after the message, even
// if it waited before
bool SessionCore::sendPatch()
{
    const std::lock_guard lock(mutex);
    if (!isOutputOpen || chosenEncoder().wholeUnavailability())
        return false;
    queueWhole(Target::patch);
    for (ParameterId parameter{Target::patch, 0}; holds(parameter); ++parameter.number)
        if (!isInWhole(parameter))
        {
            queue.removeIf([&](const midi::Key& key) { return key == keyOf(parameter); });
            if (cellOf(parameter).value)
                queueChange(parameter);
        }
    return true;
}

// RQ-MID-007, RQ-MID-009
std::optional<int> SessionCore::value(ParameterId parameter) const
{
    const std::lock_guard lock(mutex);
    if (!holds(parameter))
        return std::nullopt;
    return soundOf(parameter.target).cells[static_cast<std::size_t>(parameter.number)].value;
}

// RQ-MID-013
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

// RQ-MID-002: the messages are made when they leave, so that what waits needs no change
void SessionCore::chooseTransport(Transport transport)
{
    const std::lock_guard lock(mutex);
    chosenTransport = transport;
}

// RQ-MID-001
bool SessionCore::chooseChannel(int number)
{
    if (number < lowestChannel || number > highestChannel)
        return false;
    const std::lock_guard lock(mutex);
    channel = number - lowestChannel;
    return true;
}

// RQ-MID-001, RQ-MID-009
void SessionCore::startOutput()
{
    const std::lock_guard lock(mutex);
    ++outputOpening;
    isOutputOpen = true;
}

// RQ-MID-001, RQ-MID-009
void SessionCore::stopOutput()
{
    const std::lock_guard lock(mutex);
    isOutputOpen = false;
    queue.removeIf([](const midi::Key&) { return true; });
}

// RQ-MID-001: what the earlier input has lost is forgotten with what it has given
std::uint64_t SessionCore::changeInput()
{
    const std::lock_guard lock(mutex);
    isMessageLost = false;
    return ++inputOpening;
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

// RQ-MID-001, RQ-MID-007, RQ-MID-008, RQ-MID-013, DEC-MID-006: the messages stay in the inbox until their turn, since the
// observer of the previous one may have changed the input. A lost message is older than all those that wait, so that a whole
// Tone or Patch among them confirms its values.
std::vector<SoundChange> SessionCore::applyNext()
{
    const std::lock_guard lock(mutex);
    if (inbox.empty())
        return {};
    const auto received = std::move(inbox.front());
    inbox.pop_front();
    if (received.opening != inputOpening)
        return {};
    auto changes = std::exchange(isMessageLost, false) ? doubtWholeSound() : std::vector<SoundChange>{};
    const auto applied = std::visit([&](const auto& message) { return apply(message, received.receivedAt); }, received.content);
    changes.insert(changes.end(), applied.begin(), applied.end());
    return changes;
}

// RQ-MID-007, DEC-MID-006: what is not a message of the JX-10, such as an active sensing, is refused at its first bytes. It
// takes neither the lock nor the message thread, like a bulk dump.
void SessionCore::receive(std::uint64_t opening, std::span<const std::uint8_t> bytes)
{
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

// RQ-MID-002, RQ-MID-004 to RQ-MID-006, RQ-TON-002, RQ-TON-003, DEC-MID-003, DEC-MID-005: a waiting change that the transport cannot carry leaves by
// SysEx. Only known values with valid numbers are queued, so that the encoders cannot throw.
midi::NextMessages SessionCore::next(midi::TimePoint now)
{
    const std::lock_guard lock(mutex);
    const auto key = queue.take(now);
    if (!key)
        return {{}, queue.nextTime()};
    if (key->item == wholeSound)
        return {takeWhole(static_cast<Target>(key->target)), std::nullopt};
    const auto parameter = parameterOf(*key);
    beingSent = {parameter};
    if (auto messages = takeForBothTones(parameter); !messages.empty())
        return {std::move(messages), std::nullopt};
    const auto& chosen = chosenEncoder();
    const Encoder& encoder = chosen.unavailability(parameter) ? sysExEncoder : chosen;
    return {encoder.encode(parameter, *cellOf(parameter).value, channel), std::nullopt};
}

// RQ-MID-005, DEC-MID-007: called after each answer of next()
void SessionCore::sent(midi::TimePoint start, midi::TimePoint returned, std::size_t byteCount)
{
    const std::lock_guard lock(mutex);
    queue.messageSent(start, returned, byteCount);
    ++lastMoment;
    for (const auto& parameter : beingSent)
        cellOf(parameter).changedOrSentAt = lastMoment;
    beingSent.clear();
}

// RQ-MID-010, DEC-MID-006, DEC-MID-007: the value has not left, so that a received one can replace it
void SessionCore::failed(const midi::PortFailure& failure)
{
    std::unique_lock lock(mutex);
    beingSent.clear();
    outputFailure = OutputFailure{outputOpening, failure};
    askDispatch(std::move(lock));
}

// RQ-MID-001, RQ-MID-007, RQ-MID-013, DEC-MID-006, DEC-MID-007
void SessionCore::keepReceived(std::uint64_t opening, SoundEdit message)
{
    std::unique_lock lock(mutex);
    if (inbox.size() == maximumInboxSize)
    {
        isMessageLost = isMessageLost || inbox.front().opening == inputOpening;
        inbox.pop_front();
    }
    inbox.push_back({opening, ++lastMoment, std::move(message)});
    askDispatch(std::move(lock));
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

// RQ-TON-001: the number must be one of the sound
const SessionCore::Cell& SessionCore::cellOf(ParameterId parameter) const noexcept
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

// RQ-MID-009, DEC-MID-007: value set on this side, which no message received before can replace, even if it is never sent
void SessionCore::write(ParameterId parameter, int newValue) noexcept
{
    cellOf(parameter) = {newValue, ++lastMoment};
}

// RQ-TON-003, DEC-MID-004: tells whether both Tones take a value; a name is not a parameter
bool SessionCore::isShared(ParameterId parameter, Origin origin) const noexcept
{
    return isLinkOn && origin == Origin::user && levelOf(parameter.target) == jx10::Level::tone
           && parameters.findBySysex(jx10::Level::tone, parameter.number) != nullptr;
}

// RQ-PAT-004, RQ-SYX-004: tells whether the message of a whole Tone or Patch will hold a value. That of a Patch holds 33H and 34H
// only if both are known, since no value is made up.
bool SessionCore::isInWhole(ParameterId parameter) const noexcept
{
    const auto level = levelOf(parameter.target);
    auto size = jx10::soundSize(level);
    if (level == jx10::Level::patch)
        for (auto number = jx10::documentedPatchSize; number < size; ++number)
            if (!cellOf({parameter.target, static_cast<int>(number)}).value)
                size = jx10::documentedPatchSize;
    return static_cast<std::size_t>(parameter.number) < size;
}

// RQ-MID-006, DEC-MID-003: tells whether the current value will leave, alone or in a whole sound
bool SessionCore::isWaiting(ParameterId parameter) const noexcept
{
    return queue.contains(keyOf(parameter)) || (isInWhole(parameter) && queue.contains(wholeKeyOf(parameter.target)));
}

// RQ-MID-004, RQ-MID-006, RQ-MID-009, DEC-MID-003: queues a value, unless it cannot be sent or already waits
void SessionCore::queueChange(ParameterId parameter)
{
    if (isOutputOpen && !chosenEncoder().unavailability(parameter) && !isWaiting(parameter))
        queue.add(keyOf(parameter));
}

// RQ-TON-004, RQ-PAT-002, RQ-PAT-003, RQ-PAT-005: values that the user sets together, told at once
SoundChange SessionCore::writeAndQueue(Target target, const std::vector<jx10::ParameterChange>& values)
{
    SoundChange change{target, Origin::user, {}};
    for (const auto& [number, value] : values)
    {
        write({target, number}, value);
        queueChange({target, number});
        change.numbers.push_back(number);
    }
    return change;
}

// RQ-PAT-002, RQ-PAT-003, DEC-PRM-003: the ROM family must describe this parameter
int SessionCore::patchNumber(std::string_view identifier) const
{
    return parameters.find(identifier)->sysexNumber;
}

// RQ-MID-006, DEC-MID-003: a whole sound replaces the waiting values that it holds
void SessionCore::removeHeldByWhole(Target target)
{
    const auto whole = wholeKeyOf(target);
    queue.removeIf([&](const midi::Key& key)
                   { return key.target == whole.target && key != whole && isInWhole(parameterOf(key)); });
}

// RQ-TON-002, RQ-MID-006, DEC-MID-003
void SessionCore::queueWhole(Target target)
{
    removeHeldByWhole(target);
    queue.add(wholeKeyOf(target));
}

// RQ-TON-002, RQ-MID-006: message of a whole sound, with the values of this moment. The values that it holds are always known:
// only 33H and 34H can become unknown. One of them can wait alone and be held now, if the other became known in the meantime.
std::vector<midi::Bytes> SessionCore::takeWhole(Target target)
{
    removeHeldByWhole(target);
    jx10::Bytes values;
    beingSent.clear();
    for (ParameterId parameter{target, 0}; holds(parameter) && isInWhole(parameter); ++parameter.number)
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

// RQ-MID-007: values of an IPR message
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
    return {change};
}

// RQ-MID-007, RQ-MID-013: whole Tone or Patch of an APR message; the values that it does not hold become unknown (RQ-SYX-004)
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
    return {change};
}

// RQ-MID-013: a PGR message says which sound was loaded, not its values. With a Patch, the JX-10 loads both Tones too
// (FACT-VEC-158, FACT-VEC-203).
std::vector<SoundChange> SessionCore::apply(const jx10::ProgramMessage& message, Moment)
{
    if (message.address.channel != channel)
        return {};
    const auto target = targetOf(message.address);
    soundOf(target).program = message.number;
    if (target == Target::patch)
        return doubtWholeSound();
    soundOf(target).isUnconfirmed = true;
    return {{target, Origin::synth, {}}};
}

} // namespace superjx::editor
