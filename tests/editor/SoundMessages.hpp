// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/Change.hpp"
#include "midi/Ports.hpp"

#include <cstddef>

namespace superjx::tests
{

// Values used by several tests, with their SysEx numbers
inline constexpr editor::ParameterId cutoffA{editor::Target::toneA, 0x22};
inline constexpr editor::ParameterId resonanceA{editor::Target::toneA, 0x23};
inline constexpr editor::ParameterId resonanceB{editor::Target::toneB, 0x23};
inline constexpr editor::ParameterId nameA{editor::Target::toneA, 0x00};
inline constexpr editor::ParameterId portamentoTime{editor::Target::patch, 0x16};

// Values of the starting sound (RQ-MID-014)
inline constexpr int startingCutoff = 127;
inline constexpr int startingResonance = 0;

inline constexpr std::size_t toneSize = 59;
inline constexpr std::size_t patchSize = 53;

/// IPR message with one value, on a channel from 0 to 15.
[[nodiscard]] midi::Bytes ipr(editor::ParameterId parameter, int value, int channel = 0);

/// APR message whose bytes are all equal.
[[nodiscard]] midi::Bytes apr(editor::Target target, int value, int channel = 0);

/// APR message of a Patch as the documents describe it, without 33H and 34H, whose bytes are all equal.
[[nodiscard]] midi::Bytes documentedPatchApr(int value);

/// PGR message.
[[nodiscard]] midi::Bytes pgr(editor::Target target, int number, int channel = 0);

} // namespace superjx::tests
