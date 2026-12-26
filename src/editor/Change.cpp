// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/Change.hpp"

namespace superjx::editor
{

// RQ-TON-001, RQ-MID-007
jx10::Level levelOf(Target target) noexcept
{
    return target == Target::patch ? jx10::Level::patch : jx10::Level::tone;
}

// RQ-TON-001, RQ-SYX-001: a Patch always uses the upper group
jx10::Address addressOf(Target target, int channel) noexcept
{
    return {channel, levelOf(target), target == Target::toneB ? jx10::Group::lower : jx10::Group::upper};
}

// RQ-TON-002, RQ-TON-003
Target otherTone(Target tone) noexcept
{
    return tone == Target::toneA ? Target::toneB : Target::toneA;
}

// RQ-MID-007
Target targetOf(const jx10::Address& address) noexcept
{
    if (address.level == jx10::Level::patch)
        return Target::patch;
    return address.group == jx10::Group::lower ? Target::toneB : Target::toneA;
}

// RQ-MID-008, RQ-STA-020, DEC-MID-004, DEC-STA-010
bool isSent(Origin origin) noexcept
{
    return origin == Origin::user || origin == Origin::host || origin == Origin::controller;
}

} // namespace superjx::editor
