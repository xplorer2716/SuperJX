// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/MidiSettings.hpp"

#include "plugin/JsonText.hpp"

#include <juce_core/juce_core.h>

#include <chrono>

namespace superjx::plugin
{

namespace
{

using editor::Transport;
using Milliseconds = std::chrono::milliseconds;

constexpr int formatNumber = 1;
constexpr auto inputKey = "input";
constexpr auto outputKey = "output";
constexpr auto channelKey = "channel";
constexpr auto transportKey = "transport";
constexpr auto delayKey = "delayMs";
constexpr auto lossKey = "confirmLoss";
constexpr auto sysExName = "sysEx";
constexpr auto nrpnName = "nrpn";
constexpr int firstChannel = 1;
constexpr int lastChannel = 16;
/// A shorter pause than the initial one can freeze a JX-10 (RQ-MID-005, FACT-GBM-023).
constexpr auto shortestDelay = std::chrono::duration_cast<Milliseconds>(midi::defaultDelay);
constexpr Milliseconds longestDelay{1000};

} // namespace

// RQ-STA-003, RQ-SYC-006, DEC-STA-004, DEC-SYC-005
std::string toJson(const MidiSettings& settings)
{
    auto* const object = new juce::DynamicObject();
    const juce::var root{object};
    object->setProperty(jsonFormatKey, formatNumber);
    object->setProperty(inputKey, portToJson(settings.input));
    object->setProperty(outputKey, portToJson(settings.output));
    object->setProperty(channelKey, settings.channel);
    object->setProperty(transportKey, settings.transport == Transport::sysEx ? sysExName : nrpnName);
    object->setProperty(delayKey, static_cast<int>(std::chrono::duration_cast<Milliseconds>(settings.delay).count()));
    object->setProperty(lossKey, settings.confirmsLoss);
    return juce::JSON::toString(root).toStdString();
}

// RQ-STA-003, RQ-STA-004, RQ-SYC-006, DEC-STA-004, DEC-SYC-005
std::variant<MidiSettings, SettingsRefusal> midiSettingsFromJson(std::string_view text)
{
    const auto read = jsonObject(text, formatNumber);
    if (const auto* refusal = std::get_if<JsonRefusal>(&read))
        return SettingsRefusal{refusal->reason};
    const auto root = std::get<juce::var>(read);

    MidiSettings settings;
    if (!portFromJson(root, inputKey, settings.input))
        return SettingsRefusal{wrongValue(inputKey)};
    if (!portFromJson(root, outputKey, settings.output))
        return SettingsRefusal{wrongValue(outputKey)};
    const auto channel = numberOf(root, channelKey, firstChannel, lastChannel);
    if (!channel)
        return SettingsRefusal{wrongValue(channelKey)};
    settings.channel = *channel;
    const auto transport = root[transportKey];
    if (!transport.isString() || (transport.toString() != sysExName && transport.toString() != nrpnName))
        return SettingsRefusal{wrongValue(transportKey)};
    settings.transport = transport.toString() == sysExName ? Transport::sysEx : Transport::nrpn;
    const auto delay = numberOf(root, delayKey, static_cast<int>(shortestDelay.count()), static_cast<int>(longestDelay.count()));
    if (!delay)
        return SettingsRefusal{wrongValue(delayKey)};
    settings.delay = Milliseconds{*delay};
    if (root.hasProperty(lossKey)) // a text of an earlier version has none
    {
        if (!root[lossKey].isBool())
            return SettingsRefusal{wrongValue(lossKey)};
        settings.confirmsLoss = root[lossKey];
    }
    return settings;
}

} // namespace superjx::plugin
