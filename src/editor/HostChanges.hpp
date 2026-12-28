// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/Change.hpp"

#include <variant>
#include <vector>

namespace superjx::editor
{

/// Value of one parameter of the sound, from 0 to 127.
struct HostValue
{
    ParameterId parameter;
    int value = 0;
};

/// Bend range of the Patch: 2, 3, 4, 7 or 12 semitones.
struct BendRange
{
    int semitones = 0;
};

/// What the host has changed: a value, or a choice that the JX-10 holds in two values.
using HostChange = std::variant<HostValue, KeyMode, BendRange>;

/// Gives the changes made by the host.
class HostChanges
{
public:
    HostChanges() = default;
    HostChanges(const HostChanges&) = delete;
    HostChanges& operator=(const HostChanges&) = delete;
    virtual ~HostChanges() = default;

    /// Takes the changes made since the last call, the newest value only for each parameter. It is called by the sending
    /// thread or by the message thread, never by both at once, with a lock held: it must not wait, throw nor call the session.
    [[nodiscard]] virtual std::vector<HostChange> take() = 0;
};

} // namespace superjx::editor
