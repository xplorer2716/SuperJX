// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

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

/// Reason that names a missing or wrong value.
[[nodiscard]] std::string wrongValue(const char* key);

} // namespace superjx::plugin
