// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi/Ports.hpp"

#include <juce_core/juce_core.h>

#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace superjx::plugin
{

/// Key of the format number of a text.
inline constexpr auto jsonFormatKey = "format";

/// Why a text cannot be read, in English.
struct JsonRefusal
{
    std::string reason;
};

/// Object that makes the whole text, whose format is at most the given one.
[[nodiscard]] std::variant<juce::var, JsonRefusal> jsonObject(std::string_view text, int latestFormat);

/// Whole number of a property, if it is one and is in a range.
[[nodiscard]] std::optional<int> numberOf(const juce::var& root, const char* key, int lowest, int highest);

/// Port as a JSON value; null for none.
[[nodiscard]] juce::var portToJson(const std::optional<midi::PortInfo>& port);

/// Reads the port of a property, null for none; false if it is neither a port nor null.
[[nodiscard]] bool portFromJson(const juce::var& root, const char* key, std::optional<midi::PortInfo>& port);

/// Reason that names a missing or wrong value.
[[nodiscard]] std::string wrongValue(const char* key);

} // namespace superjx::plugin
