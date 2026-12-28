// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "jx10/SysEx.hpp"

#include <array>
#include <cstddef>
#include <optional>
#include <vector>

namespace superjx::editor
{

/// Part of the sound being edited.
enum class Target
{
    toneA,
    toneB,
    patch
};

inline constexpr std::size_t targetCount = 3;

/// One value of the sound: its SysEx number in its target, whether a parameter, a character of a name or an undescribed byte.
struct ParameterId
{
    Target target = Target::toneA;
    int number = 0;

    bool operator==(const ParameterId&) const = default;
};

/// All the values of a sound, by target, then by SysEx number; nothing for an unknown one.
using SoundValues = std::array<std::vector<std::optional<int>>, targetCount>;

/// Who changed a value.
enum class Origin
{
    user,
    host,
    synth,
    project,
    controller ///< A message of the controller input that names its Tone.
};

/// Tells whether each change with this origin is sent. A value of the synthesizer never is, and a project is sent as a whole
/// sound.
[[nodiscard]] bool isSent(Origin origin) noexcept;

/// How the two Tones share the keyboard.
enum class KeyMode
{
    dual,
    split,
    wholeUpper,
    wholeLower,
    xFade,
    tVoice
};

/// What an observer is told after a change; the new values are read in the session.
struct SoundChange
{
    Target target = Target::toneA;
    Origin origin = Origin::user;
    /// Values set by the change, those that became unknown included; empty if only the program number changed.
    std::vector<int> numbers;

    bool operator==(const SoundChange&) const = default;
};

/// Level of the JX-10 memory that holds a target.
[[nodiscard]] jx10::Level levelOf(Target target) noexcept;

/// Where the messages for a target go, on a channel from 0 to 15.
[[nodiscard]] jx10::Address addressOf(Target target, int channel) noexcept;

/// The other Tone; only for a Tone.
[[nodiscard]] Target otherTone(Target tone) noexcept;

/// Target of a received message.
[[nodiscard]] Target targetOf(const jx10::Address& address) noexcept;

} // namespace superjx::editor
