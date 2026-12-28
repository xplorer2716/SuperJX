// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ControllerSettings.hpp"

#include "editor/SoundChoices.hpp"
#include "plugin/JsonText.hpp"

#include <algorithm>

namespace superjx::plugin
{

namespace
{

constexpr auto portKey = "port";
constexpr auto playingChannelKey = "playingChannel";
constexpr auto releasesNotesKey = "releasesNotes";
constexpr auto assignmentsKey = "assignments";

} // namespace

// RQ-STA-003, DEC-STA-013
juce::var toVar(const ControllerSettings& settings)
{
    auto* const object = new juce::DynamicObject();
    const juce::var root{object};
    object->setProperty(portKey, portToJson(settings.port));
    object->setProperty(playingChannelKey, settings.playingChannel ? juce::var(*settings.playingChannel) : juce::var());
    object->setProperty(releasesNotesKey, settings.releasesNotes);
    auto* const assignments = new juce::DynamicObject();
    object->setProperty(assignmentsKey, assignments);
    for (const auto& [identifier, controller] : settings.assignments)
        assignments->setProperty(juce::Identifier(juce::String::fromUTF8(identifier.c_str())), controller);
    return root;
}

// RQ-STA-003, RQ-STA-004, RQ-STA-009, DEC-STA-013
std::variant<ControllerSettings, SettingsRefusal> controllerSettingsFrom(const juce::var& value, const jx10::ParameterSet& descriptions)
{
    ControllerSettings settings;
    if (!portFromJson(value, portKey, settings.port))
        return SettingsRefusal{wrongValue(portKey)};
    if (!value[playingChannelKey].isVoid())
    {
        settings.playingChannel = numberOf(value, playingChannelKey, editor::lowestChannel, editor::highestChannel);
        if (!settings.playingChannel)
            return SettingsRefusal{wrongValue(playingChannelKey)};
    }
    if (!value[releasesNotesKey].isBool())
        return SettingsRefusal{wrongValue(releasesNotesKey)};
    settings.releasesNotes = static_cast<bool>(value[releasesNotesKey]);
    const auto assignments = value[assignmentsKey];
    if (assignments.getDynamicObject() == nullptr)
        return SettingsRefusal{wrongValue(assignmentsKey)};
    const auto choices = editor::soundChoices(descriptions);
    for (const auto& [name, ignored] : assignments.getDynamicObject()->getProperties())
    {
        const auto identifier = name.toString().toStdString();
        const auto controller = numberOf(assignments, identifier.c_str(), editor::lowestController, editor::highestController);
        if (!controller || std::ranges::find(choices, identifier, &editor::SoundChoice::identifier) == choices.end())
            return SettingsRefusal{wrongValue(identifier.c_str())};
        settings.assignments[identifier] = *controller;
    }
    return settings;
}

} // namespace superjx::plugin
