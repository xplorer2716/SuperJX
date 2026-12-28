// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/EditorSession.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace superjx::plugin
{

/// MIDI settings that the user chooses, and that are kept between two runs. A side without port has none.
struct MidiSettings
{
    std::optional<midi::PortInfo> input;
    std::optional<midi::PortInfo> output;
    int channel = 1;
    editor::Transport transport = editor::Transport::sysEx;
    midi::Duration delay = midi::defaultDelay;
    bool confirmsLoss = true; ///< Asks before a choice of a Patch or of a Tone that loses edits.

    bool operator==(const MidiSettings&) const = default;
};

/// Why a text is not MIDI settings, in English.
struct SettingsRefusal
{
    std::string reason;
};

/// JSON text of the settings, with the number of its format.
[[nodiscard]] std::string toJson(const MidiSettings& settings);

/// Settings of a JSON text, or the first fault found in it: nothing is taken from a text that has one.
[[nodiscard]] std::variant<MidiSettings, SettingsRefusal> midiSettingsFromJson(std::string_view text);

} // namespace superjx::plugin
