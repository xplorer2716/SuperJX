// SPDX-License-Identifier: AGPL-3.0-or-later
#include "jx10/SysEx.hpp"

#include "jx10/Protocol.hpp"

#include <algorithm>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>

namespace superjx::jx10
{

namespace
{

// Bytes common to all the messages of the JX-10 (FACT-VEC-204 to FACT-VEC-210)
constexpr std::uint8_t messageStart = 0xF0;
constexpr std::uint8_t messageEnd = 0xF7;
constexpr std::uint8_t rolandId = 0x41;
constexpr std::uint8_t jx10Format = 0x24;
constexpr std::uint8_t toneLevel = 0x20;
constexpr std::uint8_t patchLevel = 0x30;

/// Kind of message (RQ-SYX-001, RQ-SYX-005).
enum class Operation : std::uint8_t
{
    program = 0x34,
    parameter = 0x36
};

/// Place of each byte before the data (FACT-VEC-247).
enum Place : std::size_t
{
    startPlace,
    idPlace,
    operationPlace,
    channelPlace,
    formatPlace,
    levelPlace,
    groupPlace,
    headerSize
};

constexpr int highestChannel = 15;
constexpr int highestToneNumber = 99; // FACT-VEC-206
constexpr std::size_t bytesPerChange = 2;
constexpr std::uint8_t noOperation = 0x00;
constexpr std::size_t shortProgramSize = 2; // Number, unused byte (FACT-VEC-206)
constexpr std::size_t longProgramSize = 3;  // Zero, number, unused byte (FACT-MKE-084, FACT-SXJ-001)

/// Highest program number of a level: a Patch number may use the whole byte (RQ-SYX-005).
constexpr int highestProgram(Level level)
{
    return level == Level::tone ? highestToneNumber : maxDataValue;
}

/// Byte that holds a number, which must not be above a limit (RQ-PRM-005, RQ-SYX-008).
std::uint8_t checkedByte(int number, int highest)
{
    if (number < 0 || number > highest)
        throw std::out_of_range("SysEx number " + std::to_string(number) + " is not between 0 and " + std::to_string(highest));
    return static_cast<std::uint8_t>(number);
}

/// Start of a message (RQ-SYX-001).
Bytes header(Operation operation, const Address& address)
{
    return {messageStart,
            rolandId,
            static_cast<std::uint8_t>(operation),
            checkedByte(address.channel, highestChannel),
            jx10Format,
            address.level == Level::tone ? toneLevel : patchLevel,
            static_cast<std::uint8_t>(address.level == Level::tone ? address.group : Group::upper)};
}

/// Writes each kind of message (RQ-SYX-001, RQ-SYX-005).
struct Encoder
{
    /// IPR message (RQ-SYX-001).
    Bytes operator()(const ParameterMessage& message) const
    {
        auto bytes = header(Operation::parameter, message.address);
        for (const auto& change : message.changes)
        {
            bytes.push_back(checkedByte(change.number, maxDataValue));
            bytes.push_back(checkedByte(change.value, maxDataValue));
        }
        bytes.push_back(messageEnd);
        return bytes;
    }

    /// PGR message of 11 bytes (RQ-SYX-005).
    Bytes operator()(const ProgramMessage& message) const
    {
        auto bytes = header(Operation::program, message.address);
        const auto number = checkedByte(message.number, highestProgram(message.address.level));
        bytes.insert(bytes.end(), {noOperation, number, noOperation, messageEnd});
        return bytes;
    }
};

/// Tells whether the bytes that are there belong to a message of the JX-10 (RQ-SYX-008).
bool hasKnownFormat(std::span<const std::uint8_t> bytes)
{
    const auto isOneOf = [bytes](Place place, std::initializer_list<std::uint8_t> values) {
        return place >= bytes.size() || std::ranges::find(values, bytes[place]) != values.end();
    };
    const bool isPatch = bytes.size() > levelPlace && bytes[levelPlace] == patchLevel;
    constexpr auto upper = static_cast<std::uint8_t>(Group::upper);
    constexpr auto lower = static_cast<std::uint8_t>(Group::lower);
    return !bytes.empty()
           && isOneOf(startPlace, {messageStart})
           && isOneOf(idPlace, {rolandId})
           && isOneOf(operationPlace, {static_cast<std::uint8_t>(Operation::program), static_cast<std::uint8_t>(Operation::parameter)})
           && isOneOf(formatPlace, {jx10Format})
           && isOneOf(levelPlace, {toneLevel, patchLevel})
           && (isPatch ? isOneOf(groupPlace, {upper}) : isOneOf(groupPlace, {upper, lower}));
}

/// Tells whether a kind of message can have this number of data bytes (RQ-SYX-002, RQ-SYX-005, RQ-SYX-008).
bool hasKnownLength(Operation operation, std::size_t dataSize)
{
    if (operation == Operation::program)
        return dataSize == shortProgramSize || dataSize == longProgramSize;
    return dataSize > 0 && dataSize % bytesPerChange == 0;
}

/// Changes of an IPR message, in their order (RQ-SYX-002).
Message parameterMessage(const Address& address, std::span<const std::uint8_t> data)
{
    ParameterMessage message{address, {}};
    for (std::size_t i = 0; i < data.size(); i += bytesPerChange)
        message.changes.push_back({data[i], data[i + 1]});
    return message;
}

/// Number of a PGR message with one of its two lengths; the last byte is not used (RQ-SYX-005).
std::variant<Message, Refusal> programMessage(const Address& address, std::span<const std::uint8_t> data)
{
    const bool isLong = data.size() == longProgramSize;
    const int number = data[isLong ? 1 : 0];
    if ((isLong && data[0] != noOperation) || number > highestProgram(address.level))
        return Refusal::value;
    return ProgramMessage{address, number};
}

} // namespace

// RQ-SYX-001, RQ-SYX-005
Bytes encode(const Message& message)
{
    return std::visit(Encoder{}, message);
}

// RQ-SYX-002, RQ-SYX-005, RQ-SYX-008: the reasons are looked for in the order format, length, value.
std::variant<Message, Refusal> decode(std::span<const std::uint8_t> bytes)
{
    if (!hasKnownFormat(bytes))
        return Refusal::format;
    if (bytes.size() <= headerSize || bytes.back() != messageEnd)
        return Refusal::length;
    const auto operation = static_cast<Operation>(bytes[operationPlace]);
    const auto data = bytes.subspan(headerSize, bytes.size() - headerSize - 1);
    if (!hasKnownLength(operation, data.size()))
        return Refusal::length;
    if (bytes[channelPlace] > highestChannel || std::ranges::any_of(data, [](int value) { return !isDataValue(value); }))
        return Refusal::value;

    const Address address{bytes[channelPlace],
                          bytes[levelPlace] == toneLevel ? Level::tone : Level::patch,
                          static_cast<Group>(bytes[groupPlace])};
    return operation == Operation::program ? programMessage(address, data) : parameterMessage(address, data);
}

// RQ-SYX-009: a start before the end of a message means that this message was cut.
std::vector<Bytes> splitMessages(std::span<const std::uint8_t> stream)
{
    std::vector<Bytes> messages;
    Bytes current;
    for (const auto byte : stream)
    {
        if (byte == messageStart)
            current.assign(1, byte);
        else if (!current.empty())
            current.push_back(byte);
        if (byte == messageEnd && !current.empty())
            messages.push_back(std::exchange(current, {}));
    }
    return messages;
}

} // namespace superjx::jx10
