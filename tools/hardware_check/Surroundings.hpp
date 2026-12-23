// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi/SendQueue.hpp"

#include <optional>
#include <string>

namespace superjx::hardware_check
{

/// Where the user reads and types. Nothing here waits for the user, so that the message thread is never blocked.
class Terminal
{
public:
    Terminal() = default;
    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;
    virtual ~Terminal() = default;

    virtual void show(const std::string& line) = 0;

    /// Oldest line typed and not yet taken, or nothing.
    [[nodiscard]] virtual std::optional<std::string> takeLine() = 0;

    /// Tells that no other line will be typed; those not yet taken remain.
    [[nodiscard]] virtual bool isClosed() const = 0;
};

/// Work of the message thread, and its time.
class MessageLoop
{
public:
    MessageLoop() = default;
    MessageLoop(const MessageLoop&) = delete;
    MessageLoop& operator=(const MessageLoop&) = delete;
    virtual ~MessageLoop() = default;

    /// Can be called by any thread.
    [[nodiscard]] virtual midi::TimePoint now() const = 0;

    /// Does what waits for the message thread, such as the changes of the list of ports, for about this time.
    virtual void run(midi::Duration duration) = 0;
};

} // namespace superjx::hardware_check
