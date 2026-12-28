// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi_juce/Messages.hpp"

#include <algorithm>
#include <cstddef>

namespace superjx::midi_juce
{

namespace
{

constexpr std::uint8_t firstStatus = 0x80;
constexpr std::uint8_t sysExStart = 0xF0;
constexpr std::uint8_t sysExEnd = 0xF7;
constexpr std::size_t shortestSysEx = 2;

/// Tells whether the bytes are data, without any status byte (RQ-MID-010).
bool areData(std::span<const std::uint8_t> bytes)
{
    return std::ranges::all_of(bytes, [](std::uint8_t byte) { return byte < firstStatus; });
}

/// Tells whether the bytes are exactly one message (RQ-MID-010).
bool isOneMessage(std::span<const std::uint8_t> bytes)
{
    if (bytes.empty() || bytes.front() < firstStatus || bytes.front() == sysExEnd)
        return false;
    if (bytes.front() == sysExStart)
        return bytes.size() >= shortestSysEx && bytes.back() == sysExEnd && areData(bytes.subspan(1, bytes.size() - shortestSysEx));
    return bytes.size() == static_cast<std::size_t>(juce::MidiMessage::getMessageLengthFromFirstByte(bytes.front()))
           && areData(bytes.subspan(1));
}

} // namespace

// RQ-MID-010, DEC-MID-002: checked here, since JUCE trusts the bytes: it reads outside of a SysEx message of one byte.
std::optional<juce::MidiMessage> toJuceMessage(std::span<const std::uint8_t> bytes)
{
    if (!isOneMessage(bytes))
        return std::nullopt;
    return juce::MidiMessage(bytes.data(), static_cast<int>(bytes.size()));
}

// RQ-MID-010, DEC-MID-002
std::span<const std::uint8_t> bytesOf(const juce::MidiMessage& message)
{
    return {message.getRawData(), static_cast<std::size_t>(message.getRawDataSize())};
}

} // namespace superjx::midi_juce
