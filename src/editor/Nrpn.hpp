// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi/Ports.hpp"

#include <cstdint>

namespace superjx::editor
{

// Controllers that make an NRPN change of the JX-10
inline constexpr int nrpnToneController = 99;
inline constexpr int nrpnNumberController = 98;
inline constexpr int nrpnValueController = 6;

// Values of the controller of the Tone
inline constexpr int nrpnToneA = 0;
inline constexpr int nrpnToneB = 1;
inline constexpr int nrpnBothTones = 2;

/// Controller of a MIDI message, without its channel.
struct ControllerValue
{
    int number = 0;
    int value = 0;

    bool operator==(const ControllerValue&) const = default;
};

/// First four bits of a control change; the others are the channel.
inline constexpr int controlChange = 0xB0;

/// Control change message, on a channel from 0 to 15.
[[nodiscard]] inline midi::Bytes controllerMessage(int channel, ControllerValue controller)
{
    return {static_cast<std::uint8_t>(controlChange | channel), static_cast<std::uint8_t>(controller.number),
            static_cast<std::uint8_t>(controller.value)};
}

} // namespace superjx::editor
