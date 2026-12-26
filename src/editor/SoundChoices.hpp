// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/Change.hpp"
#include "editor/HostChanges.hpp"
#include "jx10/ParameterSet.hpp"

#include <string>
#include <vector>

namespace superjx::editor
{

/// What a host or a controller can change in the sound: a parameter, or a choice that the JX-10 holds in two. Its position
/// counts from 0: a value of a continuous parameter from its lowest one, or a step in the order of what is shown.
struct SoundChoice
{
    Target target = Target::toneA;
    const jx10::Parameter* described = nullptr;
    /// Second parameter that holds the last steps of the same choice, or null.
    const jx10::Parameter* extension = nullptr;

    /// Permanent identifier, different for each Tone.
    [[nodiscard]] std::string identifier() const;

    /// Name, with the letter of the Tone.
    [[nodiscard]] std::string name() const;

    /// Names of the steps in the order of what they show; empty for a continuous parameter.
    [[nodiscard]] std::vector<std::string> stepNames() const;

    /// Change of the sound for a position.
    [[nodiscard]] HostChange changeAt(int position) const;

    /// Change of the sound for a value of a controller, from 0 to 127.
    [[nodiscard]] HostChange changeFor(int controllerValue) const;

    /// Tells whether this SysEx number of the target is a part of the choice.
    [[nodiscard]] bool holds(int number) const noexcept;
};

/// All the choices, in an order that never changes: Tone A, Tone B, then the Patch, without the Tone numbers. The descriptions
/// must live longer.
[[nodiscard]] std::vector<SoundChoice> soundChoices(const jx10::ParameterSet& descriptions);

/// Lowest and highest controllers that can be assigned: those above are channel mode messages.
inline constexpr int lowestController = 0;
inline constexpr int highestController = 119;

/// Controller that changes a choice.
struct ControllerAssignment
{
    SoundChoice choice;
    int controller = 0;
};

} // namespace superjx::editor
