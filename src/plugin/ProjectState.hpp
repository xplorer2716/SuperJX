// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/Change.hpp"
#include "jx10/ParameterSet.hpp"
#include "plugin/MidiSettings.hpp"

#include <string>
#include <string_view>
#include <variant>

namespace superjx::plugin
{

/// What a host saves in its project.
struct ProjectState
{
    editor::SoundValues sound;
    MidiSettings settings;

    bool operator==(const ProjectState&) const = default;
};

/// JSON text of a state, with the number of its format and the ROM family of the descriptions.
[[nodiscard]] std::string toJson(const ProjectState& state, const jx10::ParameterSet& descriptions);

/// State of a JSON text, whose sound can be the one of a session with these descriptions, or the first fault found in it:
/// nothing is taken from a text that has one.
[[nodiscard]] std::variant<ProjectState, SettingsRefusal> projectStateFromJson(std::string_view text,
                                                                               const jx10::ParameterSet& descriptions);

} // namespace superjx::plugin
