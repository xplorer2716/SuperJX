// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/JsonText.hpp"

#include <limits>

namespace superjx::plugin
{

namespace
{

constexpr int firstFormat = 1;
constexpr auto identifierKey = "identifier";
constexpr auto nameKey = "name";

/// Text of JUCE from UTF-8 (RQ-STA-003).
juce::String toJuce(const std::string& text)
{
    return juce::String::fromUTF8(text.c_str());
}

/// Tells whether one object, and nothing else, makes the text: JUCE ignores what follows the first one (RQ-STA-004).
bool isOneObject(std::string_view text)
{
    constexpr std::string_view spaces = " \t\r\n";
    const auto start = text.find_first_not_of(spaces);
    if (start == std::string_view::npos || text[start] != '{')
        return false;
    int depth = 0;
    bool isInString = false;
    for (auto place = start; place < text.size(); ++place)
    {
        const char character = text[place];
        if (isInString)
        {
            if (character == '\\')
                ++place;
            else
                isInString = character != '"';
        }
        else if (character == '"')
            isInString = true;
        else if (character == '{')
            ++depth;
        else if (character == '}' && --depth == 0)
            return text.find_first_not_of(spaces, place + 1) == std::string_view::npos;
    }
    return false;
}

} // namespace

// RQ-STA-004, RQ-DAW-012, DEC-STA-004, DEC-DAW-006
std::variant<juce::var, JsonRefusal> jsonObject(std::string_view text, int latestFormat)
{
    const auto size = static_cast<int>(text.size());
    juce::var root;
    if (!juce::CharPointer_UTF8::isValidString(text.data(), size) || !isOneObject(text) ||
        juce::JSON::parse(juce::String::fromUTF8(text.data(), size), root).failed() || root.getDynamicObject() == nullptr)
        return JsonRefusal{"the text is not valid JSON"};
    const auto format = numberOf(root, jsonFormatKey, firstFormat, std::numeric_limits<int>::max());
    if (!format)
        return JsonRefusal{wrongValue(jsonFormatKey)};
    if (*format > latestFormat)
        return JsonRefusal{"the format is that of a later version of SuperJX"};
    return root;
}

// Whole number of a property, if it is one and is in a range (RQ-STA-004, RQ-DAW-012).
std::optional<int> numberOf(const juce::var& root, const char* key, int lowest, int highest)
{
    const auto value = root[key];
    if (!(value.isInt() || value.isInt64()))
        return std::nullopt;
    const auto number = static_cast<juce::int64>(value);
    if (number < lowest || number > highest)
        return std::nullopt;
    return static_cast<int>(number);
}

// RQ-STA-003, RQ-DAW-007
juce::var portToJson(const std::optional<midi::PortInfo>& port)
{
    if (!port)
        return {};
    auto* const object = new juce::DynamicObject();
    object->setProperty(identifierKey, toJuce(port->identifier));
    object->setProperty(nameKey, toJuce(port->name));
    return object;
}

// RQ-STA-003, RQ-STA-004, RQ-DAW-007
bool portFromJson(const juce::var& root, const char* key, std::optional<midi::PortInfo>& port)
{
    const auto* const object = root.getDynamicObject();
    if (object == nullptr || !object->hasProperty(key))
        return false;
    const auto value = root[key];
    if (value.isVoid())
        return true;
    const auto identifier = value[identifierKey];
    const auto name = value[nameKey];
    if (!identifier.isString() || !name.isString() || identifier.toString().isEmpty())
        return false;
    port = midi::PortInfo{identifier.toString().toStdString(), name.toString().toStdString()};
    return true;
}

// RQ-STA-004, RQ-DAW-012
std::string wrongValue(const char* key)
{
    return std::string{"the value of \""} + key + "\" is missing or wrong";
}

} // namespace superjx::plugin
