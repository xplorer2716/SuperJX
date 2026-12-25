// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/MidiSettings.hpp"

#include <juce_core/juce_core.h>

#include <chrono>
#include <limits>

namespace superjx::plugin
{

namespace
{

using editor::Transport;
using Milliseconds = std::chrono::milliseconds;

constexpr int formatNumber = 1;
constexpr auto formatKey = "format";
constexpr auto inputKey = "input";
constexpr auto outputKey = "output";
constexpr auto identifierKey = "identifier";
constexpr auto nameKey = "name";
constexpr auto channelKey = "channel";
constexpr auto transportKey = "transport";
constexpr auto delayKey = "delayMs";
constexpr auto sysExName = "sysEx";
constexpr auto nrpnName = "nrpn";
constexpr int firstChannel = 1;
constexpr int lastChannel = 16;
/// A shorter pause than the initial one can freeze a JX-10 (RQ-MID-005, FACT-GBM-023).
constexpr auto shortestDelay = std::chrono::duration_cast<Milliseconds>(midi::defaultDelay);
constexpr Milliseconds longestDelay{1000};

/// Text of JUCE from UTF-8 (RQ-STA-003).
juce::String toJuce(const std::string& text)
{
    return juce::String::fromUTF8(text.c_str());
}

/// Port as a JSON value; null for none (RQ-STA-003).
juce::var valueOf(const std::optional<midi::PortInfo>& port)
{
    if (!port)
        return {};
    auto* const object = new juce::DynamicObject();
    object->setProperty(identifierKey, toJuce(port->identifier));
    object->setProperty(nameKey, toJuce(port->name));
    return object;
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

/// Refusal of one value of the settings (RQ-STA-004).
SettingsRefusal wrong(const char* key)
{
    return {std::string{"the value of \""} + key + "\" is missing or wrong"};
}

/// Whole number of a property, if it is one and is in a range (RQ-STA-004).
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

/// Reads the port of a side, null for none; false if it is neither a port nor null (RQ-STA-003, RQ-STA-004).
bool readPort(const juce::var& root, const char* key, std::optional<midi::PortInfo>& port)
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

} // namespace

// RQ-STA-003, DEC-STA-004
std::string toJson(const MidiSettings& settings)
{
    auto* const object = new juce::DynamicObject();
    const juce::var root{object};
    object->setProperty(formatKey, formatNumber);
    object->setProperty(inputKey, valueOf(settings.input));
    object->setProperty(outputKey, valueOf(settings.output));
    object->setProperty(channelKey, settings.channel);
    object->setProperty(transportKey, settings.transport == Transport::sysEx ? sysExName : nrpnName);
    object->setProperty(delayKey, static_cast<int>(std::chrono::duration_cast<Milliseconds>(settings.delay).count()));
    return juce::JSON::toString(root).toStdString();
}

// RQ-STA-003, RQ-STA-004, DEC-STA-004
std::variant<MidiSettings, SettingsRefusal> midiSettingsFromJson(std::string_view text)
{
    const auto size = static_cast<int>(text.size());
    juce::var root;
    if (!juce::CharPointer_UTF8::isValidString(text.data(), size) || !isOneObject(text) ||
        juce::JSON::parse(juce::String::fromUTF8(text.data(), size), root).failed() || root.getDynamicObject() == nullptr)
        return SettingsRefusal{"the text is not valid JSON"};

    const auto format = numberOf(root, formatKey, formatNumber, std::numeric_limits<int>::max());
    if (!format)
        return wrong(formatKey);
    if (*format > formatNumber)
        return SettingsRefusal{"the format is that of a later version of SuperJX"};

    MidiSettings settings;
    if (!readPort(root, inputKey, settings.input))
        return wrong(inputKey);
    if (!readPort(root, outputKey, settings.output))
        return wrong(outputKey);
    const auto channel = numberOf(root, channelKey, firstChannel, lastChannel);
    if (!channel)
        return wrong(channelKey);
    settings.channel = *channel;
    const auto transport = root[transportKey];
    if (!transport.isString() || (transport.toString() != sysExName && transport.toString() != nrpnName))
        return wrong(transportKey);
    settings.transport = transport.toString() == sysExName ? Transport::sysEx : Transport::nrpn;
    const auto delay = numberOf(root, delayKey, static_cast<int>(shortestDelay.count()), static_cast<int>(longestDelay.count()));
    if (!delay)
        return wrong(delayKey);
    settings.delay = Milliseconds{*delay};
    return settings;
}

} // namespace superjx::plugin
