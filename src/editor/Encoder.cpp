// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/Encoder.hpp"

#include <cstdint>
#include <utility>

namespace superjx::editor
{

namespace
{

constexpr int controlChange = 0xB0;

// Controllers that hold the two halves of an NRPN number: Tone, then control number (foot of the table of FACT-CCT-001)
constexpr int nrpnToneController = 99;
constexpr int nrpnNumberController = 98;

// ASSUMPTION, to be validated on the hardware (RQ-MID-003): no document says that the value is in controller 6 rather than
// 38, nor that the JX-10 receives the NRPN messages on its control channel, which the encoder is given
constexpr int nrpnValueController = 6;

// Values of controller 99 (RQ-MID-003, FACT-NRS-002)
constexpr int nrpnToneA = 0;
constexpr int nrpnToneB = 1;
constexpr int nrpnBothTones = 2;

/// Control change message (RQ-MID-003).
midi::Bytes controller(int channel, int number, int value)
{
    return {static_cast<std::uint8_t>(controlChange | channel), static_cast<std::uint8_t>(number),
            static_cast<std::uint8_t>(value)};
}

/// NRPN change, made of three controllers (RQ-MID-003).
std::vector<midi::Bytes> nrpnChange(int channel, int tone, int number, int value)
{
    return {controller(channel, nrpnToneController, tone), controller(channel, nrpnNumberController, number),
            controller(channel, nrpnValueController, value)};
}

} // namespace

// RQ-MID-002, RQ-MID-004: SysEx reaches every value
std::optional<Unavailability> SysExEncoder::unavailability(ParameterId) const noexcept
{
    return std::nullopt;
}

// RQ-MID-002, RQ-SYX-001
std::vector<midi::Bytes> SysExEncoder::encode(ParameterId parameter, int value, int channel) const
{
    return {jx10::encode(jx10::ParameterMessage{addressOf(parameter.target, channel), {{parameter.number, value}}})};
}

// RQ-MID-004, DEC-MID-005
std::optional<Unavailability> SysExEncoder::wholeUnavailability() const noexcept
{
    return std::nullopt;
}

// RQ-TON-003: a SysEx message has one group only
std::vector<midi::Bytes> SysExEncoder::encodeForBothTones(int, int, int) const
{
    return {};
}

// RQ-TON-002, RQ-SYX-003, RQ-SYX-004
std::vector<midi::Bytes> SysExEncoder::encodeWhole(Target target, jx10::Bytes values, int channel) const
{
    return {jx10::encode(jx10::SoundMessage{addressOf(target, channel), std::move(values)})};
}

// RQ-MID-003
NrpnEncoder::NrpnEncoder(const jx10::ParameterSet& descriptions) noexcept : parameters(descriptions) {}

// RQ-MID-004, DEC-MID-005: the NRPN table holds no name and no Patch parameter (FACT-NRS-002 to FACT-NRS-045)
std::optional<Unavailability> NrpnEncoder::unavailability(ParameterId parameter) const noexcept
{
    if (parameter.target == Target::patch)
        return Unavailability::patchByNrpn;
    if (!controlNumber(parameter))
        return Unavailability::noNrpnNumber;
    return std::nullopt;
}

// RQ-MID-002, RQ-MID-003
std::vector<midi::Bytes> NrpnEncoder::encode(ParameterId parameter, int value, int channel) const
{
    return nrpnChange(channel, parameter.target == Target::toneB ? nrpnToneB : nrpnToneA, controlNumber(parameter).value(), value);
}

// RQ-MID-004, DEC-MID-005
std::optional<Unavailability> NrpnEncoder::wholeUnavailability() const noexcept
{
    return Unavailability::wholeByNrpn;
}

// RQ-TON-003, RQ-MID-003: the A+B numbers
std::vector<midi::Bytes> NrpnEncoder::encodeForBothTones(int number, int value, int channel) const
{
    const auto control = controlNumber({Target::toneA, number});
    return control ? nrpnChange(channel, nrpnBothTones, *control, value) : std::vector<midi::Bytes>{};
}

// RQ-MID-003: control number of a value, if it has one
std::optional<int> NrpnEncoder::controlNumber(ParameterId parameter) const noexcept
{
    const auto* description = parameters.findBySysex(levelOf(parameter.target), parameter.number);
    return description == nullptr ? std::nullopt : description->controlNumber;
}

} // namespace superjx::editor
