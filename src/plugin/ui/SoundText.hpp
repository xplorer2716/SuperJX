// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/EditorSession.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace superjx::plugin::ui
{

/// Name of a Tone or of the Patch, with its final spaces. A character that is unknown is a space.
[[nodiscard]] std::string nameOf(const editor::EditorSession& session, const jx10::ParameterSet& descriptions,
                                 editor::Target target);

/// Number of a Patch, by its bank and its place, or of a Tone, counted from 0, as the JX-10 shows it; "--" if it is not known.
[[nodiscard]] std::string numberText(editor::Target target, std::optional<int> number);

/// Reason written beside what only SysEx can carry.
inline constexpr auto unavailableWithNrpn = "NOT AVAILABLE WITH NRPN";

/// Tells whether the chosen transport can send the name of a Tone or of the Patch.
[[nodiscard]] bool isNameAvailable(const editor::EditorSession& session, const jx10::ParameterSet& descriptions,
                                   editor::Target target);

/// Tells whether a change replaces a whole Tone or Patch, and not only values or the name of it.
[[nodiscard]] bool isWholeSound(const editor::SoundChange& change, const jx10::ParameterSet& descriptions);

/// Short name of what a change concerns: A, B or P, and A+B for a change that the link gives to both Tones.
[[nodiscard]] std::string_view labelOf(editor::Target target, bool isLinked);

/// Line of the main display for the last edited value: what it concerns and the name on the left, the value on the right.
[[nodiscard]] std::string editedLine(std::string_view target, std::string_view name, std::string_view value);

} // namespace superjx::plugin::ui
