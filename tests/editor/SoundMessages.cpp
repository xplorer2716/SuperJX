// SPDX-License-Identifier: AGPL-3.0-or-later
#include "SoundMessages.hpp"

#include "jx10/SysEx.hpp"

#include <cstdint>

namespace superjx::tests
{

// RQ-MID-012, RQ-SYX-001
midi::Bytes ipr(editor::ParameterId parameter, int value, int channel)
{
    return jx10::encode(jx10::ParameterMessage{editor::addressOf(parameter.target, channel), {{parameter.number, value}}});
}

// RQ-MID-012, RQ-SYX-003, RQ-SYX-004
midi::Bytes apr(editor::Target target, int value, int channel)
{
    const auto size = target == editor::Target::patch ? patchSize : toneSize;
    return jx10::encode(
        jx10::SoundMessage{editor::addressOf(target, channel), jx10::Bytes(size, static_cast<std::uint8_t>(value))});
}

// RQ-MID-012, RQ-SYX-004, FACT-VEC-205
midi::Bytes documentedPatchApr(int value)
{
    constexpr std::size_t documentedSize = 51;
    return jx10::encode(jx10::SoundMessage{editor::addressOf(editor::Target::patch, 0),
                                           jx10::Bytes(documentedSize, static_cast<std::uint8_t>(value))});
}

// RQ-MID-012, RQ-SYX-005
midi::Bytes pgr(editor::Target target, int number, int channel)
{
    return jx10::encode(jx10::ProgramMessage{editor::addressOf(target, channel), number});
}

} // namespace superjx::tests
