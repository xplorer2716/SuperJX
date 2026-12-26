// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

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

/// First four bits of a control change; the others are the channel.
inline constexpr int controlChange = 0xB0;

} // namespace superjx::editor
