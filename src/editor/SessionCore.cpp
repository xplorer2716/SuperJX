// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/SessionCore.hpp"

#include "jx10/Protocol.hpp"

#include <algorithm>
#include <type_traits>
#include <utility>
#include <variant>

namespace superjx::editor
{

namespace
{

/// Number of values of a target: up to the highest number described, so that no message can hold a number too high
/// (RQ-MID-007, RQ-PRM-001). The numbers without a description are kept too (RQ-SYX-007).
std::size_t valueCount(const jx10::ParameterSet& descriptions, Target target)
{
    const auto level = levelOf(target);
    const auto& name = descriptions.nameField(level);
    int highest = name.firstSysexNumber + name.length - 1;
    for (const auto& parameter : descriptions.parameters())
        if (parameter.level == level)
            highest = std::max(highest, parameter.sysexNumber);
    return static_cast<std::size_t>(highest) + 1;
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

// RQ-MID-009, DEC-MID-006
SessionCore::SessionCore(const jx10::ParameterSet& descriptions, std::function<void()> dispatchRequest)
    : requestDispatch(std::move(dispatchRequest)), nrpnEncoder(descriptions)
{
    for (const auto target : {Target::toneA, Target::toneB, Target::patch})
        soundOf(target).cells.resize(valueCount(descriptions, target));
}

// RQ-TON-001, RQ-MID-004, RQ-MID-006, RQ-MID-008, RQ-MID-009, DEC-MID-004
bool SessionCore::change(ParameterId parameter, int value, Origin origin)
{
    const std::lock_guard lock(mutex);
    if (origin == Origin::synth || !holds(parameter) || !jx10::isDataValue(value))
        return false;
    write(parameter, value);
    if (isOutputOpen && isSent(origin) && !chosenEncoder().unavailability(parameter))
        queue.add(keyOf(parameter));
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

// RQ-MID-002, RQ-MID-004 to RQ-MID-006, DEC-MID-003, DEC-MID-005: a waiting change that the transport cannot carry leaves by
// SysEx. Only known values with valid numbers are queued, so that the encoders cannot throw.
midi::NextMessages SessionCore::next(midi::TimePoint now)
{
    const std::lock_guard lock(mutex);
    const auto key = queue.take(now);
    if (!key)
        return {{}, queue.nextTime()};
    const auto parameter = parameterOf(*key);
    beingSent = parameter;
    const auto& chosen = chosenEncoder();
    const Encoder& encoder = chosen.unavailability(parameter) ? sysExEncoder : chosen;
    return {encoder.encode(parameter, *cellOf(parameter).value, channel), std::nullopt};
}

// RQ-MID-005, DEC-MID-007: called after each answer of next()
void SessionCore::sent(midi::TimePoint start, midi::TimePoint returned, std::size_t byteCount)
{
    const std::lock_guard lock(mutex);
    queue.messageSent(start, returned, byteCount);
    cellOf(*beingSent).changedOrSentAt = ++lastMoment;
    beingSent.reset();
}

// RQ-MID-010, DEC-MID-006, DEC-MID-007: the value has not left, so that a received one can replace it
void SessionCore::failed(const midi::PortFailure& failure)
{
    std::unique_lock lock(mutex);
    beingSent.reset();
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
    return queue.contains(keyOf(parameter)) || beingSent == parameter || cellOf(parameter).changedOrSentAt > receivedAt;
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
