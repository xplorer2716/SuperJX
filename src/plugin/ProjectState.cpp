// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ProjectState.hpp"

#include "jx10/Protocol.hpp"
#include "jx10/SysEx.hpp"
#include "plugin/JsonText.hpp"

#include <array>
#include <optional>
#include <utility>
#include <vector>

namespace superjx::plugin
{

namespace
{

using editor::Target;

constexpr int formatNumber = 1;
constexpr auto romKey = "rom";
constexpr auto midiKey = "midi";
constexpr std::array soundKeys{std::pair{Target::toneA, "toneA"}, std::pair{Target::toneB, "toneB"},
                               std::pair{Target::patch, "patch"}};
/// What stands for a value that is unknown (RQ-DAW-006).
constexpr std::string_view unknownValue = "--";
constexpr std::string_view hexDigits = "0123456789ABCDEF";
constexpr std::size_t digitsPerValue = 2;

/// Values in hexadecimal, two digits for each (RQ-DAW-006, DEC-DAW-006).
std::string toHex(const std::vector<std::optional<int>>& values)
{
    std::string text;
    for (const auto& value : values)
    {
        if (!value)
        {
            text += unknownValue;
            continue;
        }
        const auto number = static_cast<std::size_t>(*value);
        text += hexDigits[number / hexDigits.size()];
        text += hexDigits[number % hexDigits.size()];
    }
    return text;
}

/// Tells whether a value can be unknown: those that some whole Patches do not hold (RQ-SYX-004).
bool canBeUnknown(Target target, std::size_t number)
{
    return target == Target::patch && number >= jx10::documentedPatchSize;
}

/// Values of a text in hexadecimal; nothing unless it holds this number of data bytes (RQ-DAW-006, RQ-DAW-012).
std::optional<std::vector<std::optional<int>>> fromHex(std::string_view text, Target target, std::size_t count)
{
    if (text.size() != count * digitsPerValue)
        return std::nullopt;
    std::vector<std::optional<int>> values;
    for (std::size_t number = 0; number < count; ++number)
    {
        const auto digits = text.substr(number * digitsPerValue, digitsPerValue);
        if (digits == unknownValue && canBeUnknown(target, number))
        {
            values.emplace_back();
            continue;
        }
        const auto high = hexDigits.find(digits.front());
        const auto low = hexDigits.find(digits.back());
        if (high == std::string_view::npos || low == std::string_view::npos)
            return std::nullopt;
        const auto value = static_cast<int>(high * hexDigits.size() + low);
        if (!jx10::isDataValue(value))
            return std::nullopt;
        values.emplace_back(value);
    }
    return values;
}

} // namespace

// RQ-DAW-006, RQ-DAW-007, DEC-DAW-006
std::string toJson(const ProjectState& state, const jx10::ParameterSet& descriptions)
{
    auto* const object = new juce::DynamicObject();
    const juce::var root{object};
    object->setProperty(jsonFormatKey, formatNumber);
    object->setProperty(romKey, juce::String::fromUTF8(descriptions.rom().c_str()));
    for (const auto& [target, key] : soundKeys)
        object->setProperty(key, juce::String(toHex(state.sound[static_cast<std::size_t>(target)])));
    object->setProperty(midiKey, juce::JSON::fromString(juce::String::fromUTF8(toJson(state.settings).c_str())));
    return juce::JSON::toString(root).toStdString();
}

// RQ-DAW-006, RQ-DAW-007, RQ-DAW-012, DEC-DAW-006
std::variant<ProjectState, SettingsRefusal> projectStateFromJson(std::string_view text, const jx10::ParameterSet& descriptions)
{
    const auto read = jsonObject(text, formatNumber);
    if (const auto* refusal = std::get_if<JsonRefusal>(&read))
        return SettingsRefusal{refusal->reason};
    const auto root = std::get<juce::var>(read);
    if (!root[romKey].isString() || root[romKey].toString().toStdString() != descriptions.rom())
        return SettingsRefusal{"the sound is that of another ROM"};

    ProjectState state;
    for (const auto& [target, key] : soundKeys)
    {
        const auto size = descriptions.startingValues(editor::levelOf(target)).size();
        auto values = root[key].isString() ? fromHex(root[key].toString().toStdString(), target, size) : std::nullopt;
        if (!values)
            return SettingsRefusal{wrongValue(key)};
        state.sound[static_cast<std::size_t>(target)] = std::move(*values);
    }
    if (root[midiKey].getDynamicObject() == nullptr)
        return SettingsRefusal{wrongValue(midiKey)};
    auto settings = midiSettingsFromJson(juce::JSON::toString(root[midiKey]).toStdString());
    if (auto* refusal = std::get_if<SettingsRefusal>(&settings))
        return std::move(*refusal);
    state.settings = std::get<MidiSettings>(std::move(settings));
    return state;
}

} // namespace superjx::plugin
