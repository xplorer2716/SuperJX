// SPDX-License-Identifier: AGPL-3.0-or-later
#include "hardware_check/Describe.hpp"

#include "jx10/SysEx.hpp"

#include <cstddef>
#include <string_view>
#include <variant>

namespace superjx::hardware_check
{

namespace
{

constexpr auto otherMessage = "other MIDI message";

constexpr int controlChange = 0xB0;
constexpr int statusMask = 0xF0;
constexpr int channelMask = 0x0F;
constexpr std::size_t controlChangeSize = 3;

/// Two hexadecimal digits (RQ-MID-007).
std::string hexOf(int byte)
{
    constexpr std::string_view digits = "0123456789ABCDEF";
    constexpr int base = 16;
    return {digits[static_cast<std::size_t>(byte / base)], digits[static_cast<std::size_t>(byte % base)]};
}

/// Channel as the JX-10 numbers it (RQ-MID-001).
std::string channelText(int channel)
{
    return "channel " + std::to_string(channel + 1);
}

/// Target and channel of a message (RQ-MID-007).
std::string placeText(const jx10::Address& address)
{
    return nameOf(editor::targetOf(address)) + ", " + channelText(address.channel);
}

/// Explains each kind of message of the JX-10 (RQ-MID-007, RQ-SYX-002 to RQ-SYX-006).
struct Explainer
{
    const jx10::ParameterSet& descriptions;

    // RQ-SYX-002
    std::string operator()(const jx10::ParameterMessage& message) const
    {
        auto text = "IPR, " + placeText(message.address);
        std::string_view separator = ": ";
        for (const auto& change : message.changes)
        {
            const auto* parameter = descriptions.findBySysex(message.address.level, change.number);
            text += separator;
            text += parameter != nullptr ? valueText(*parameter, change.value)
                                         : "number " + hexOf(change.number) + "H = " + std::to_string(change.value);
            separator = ", ";
        }
        return text;
    }

    // RQ-SYX-005
    std::string operator()(const jx10::ProgramMessage& message) const
    {
        return "PGR (program change), " + placeText(message.address) + ": number " + std::to_string(message.number)
               + " counted from 0";
    }

    // RQ-SYX-003, RQ-SYX-004
    std::string operator()(const jx10::SoundMessage& message) const { return "APR (whole sound), " + placeText(message.address); }

    // RQ-SYX-006
    std::string operator()(const jx10::BulkToneMessage& message) const
    {
        return "BLD (bulk dump of one Tone), " + channelText(message.channel);
    }
};

} // namespace

// RQ-MID-007: Tone A is the Upper one (FACT-NRS-002)
std::string nameOf(editor::Target target)
{
    switch (target)
    {
        case editor::Target::toneA: return "Tone A (Upper)";
        case editor::Target::toneB: return "Tone B (Lower)";
        case editor::Target::patch: break;
    }
    return "Patch";
}

// RQ-MID-007
std::string hexOf(std::span<const std::uint8_t> bytes)
{
    std::string text;
    for (const int byte : bytes)
        text += (text.empty() ? "" : " ") + hexOf(byte);
    return text;
}

// RQ-MID-007
std::string valueText(const jx10::Parameter& parameter, int value)
{
    return parameter.name + " = " + std::to_string(value) + " (shown as " + parameter.displayText(value) + ")";
}

// RQ-MID-003, RQ-MID-007
std::string describe(std::span<const std::uint8_t> bytes, const jx10::ParameterSet& descriptions)
{
    if (bytes.size() == controlChangeSize && (bytes[0] & statusMask) == controlChange)
        return "controller " + std::to_string(bytes[1]) + " = " + std::to_string(bytes[2]) + ", " + channelText(bytes[0] & channelMask);
    const auto decoded = jx10::decode(bytes);
    if (const auto* message = std::get_if<jx10::Message>(&decoded))
        return std::visit(Explainer{descriptions}, *message);
    return otherMessage;
}

} // namespace superjx::hardware_check
