// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi/Ports.hpp"

#include <vector>

namespace superjx::editor
{

/// What the host has played since the last reading.
struct HostPlayed
{
    std::vector<midi::Bytes> messages; ///< Whole channel messages, in their order.
    bool isIncomplete = false;         ///< Messages were lost before these ones.
};

/// Gives the notes, the controllers, the pitch bend and the aftertouch played by the host.
class HostPlaying
{
public:
    HostPlaying() = default;
    HostPlaying(const HostPlaying&) = delete;
    HostPlaying& operator=(const HostPlaying&) = delete;
    virtual ~HostPlaying() = default;

    // Called with a lock held: they must not wait, throw nor call the session

    /// Tells whether the host has already called the plugin for its audio.
    [[nodiscard]] virtual bool isCalled() const noexcept = 0;

    /// Takes all the messages that wait.
    [[nodiscard]] virtual HostPlayed take() = 0;

    /// Forgets all that waits.
    virtual void forget() noexcept = 0;
};

} // namespace superjx::editor
