// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "jx10/ParameterSet.hpp"
#include "midi/Ports.hpp"
#include "plugin/MidiSettings.hpp"

#include <juce_core/juce_core.h>

#include <map>
#include <optional>
#include <string>
#include <variant>

namespace superjx::plugin
{

/// Settings of the controller input of the standalone application. A project never holds them.
struct ControllerSettings
{
    std::optional<midi::PortInfo> port;
    std::optional<int> playingChannel; ///< From 1 to 16; nothing to follow the control channel.
    bool releasesNotes = false;        ///< "All notes off" before what would lose the end of a held note.
    std::map<std::string, int> assignments; ///< Controller of each assigned choice of the sound, by its identifier.

    bool operator==(const ControllerSettings&) const = default;
};

/// JSON value of the settings.
[[nodiscard]] juce::var toVar(const ControllerSettings& settings);

/// Settings of a JSON value, or the first fault found in it. An assignment must be that of a choice of these descriptions.
[[nodiscard]] std::variant<ControllerSettings, SettingsRefusal> controllerSettingsFrom(const juce::var& value,
                                                                                       const jx10::ParameterSet& descriptions);

} // namespace superjx::plugin
