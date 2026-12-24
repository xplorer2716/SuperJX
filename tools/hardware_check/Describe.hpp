// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/Change.hpp"
#include "jx10/ParameterSet.hpp"

#include <cstdint>
#include <span>
#include <string>

namespace superjx::hardware_check
{

[[nodiscard]] std::string nameOf(editor::Target target);

/// Bytes in hexadecimal, with a space between two of them.
[[nodiscard]] std::string hexOf(std::span<const std::uint8_t> bytes);

/// Raw value of a parameter, with its name and the way the JX-10 shows it.
[[nodiscard]] std::string valueText(const jx10::Parameter& parameter, int value);

/// Meaning of a message in a few words; a message that is not from the JX-10 is said to be another one.
[[nodiscard]] std::string describe(std::span<const std::uint8_t> bytes, const jx10::ParameterSet& descriptions);

} // namespace superjx::hardware_check
