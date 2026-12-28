// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace superjx::jx10
{

/// Highest value that a MIDI data byte can hold.
inline constexpr int maxDataValue = 0x7F;

/// Tells whether a value fits in a MIDI data byte.
[[nodiscard]] bool isDataValue(int value) noexcept;

} // namespace superjx::jx10
