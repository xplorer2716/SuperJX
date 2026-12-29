// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <chrono>
#include <cstddef>
#include <deque>
#include <functional>
#include <optional>

namespace superjx::midi
{

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;
using Duration = Clock::duration;

/// Pause after a message that suits a JX-10.
inline constexpr Duration defaultDelay = std::chrono::milliseconds(20);

/// Shortest pause that can be chosen: 1 or 2 ms can freeze a JX-10 (FACT-GBM-023).
inline constexpr std::chrono::milliseconds shortestDelay{10};

/// What waits to be sent; the meaning of both numbers belongs to the user of the queue.
struct Key
{
    int target = 0;
    int item = 0;

    bool operator==(const Key&) const = default;
};

/// Keys that wait to be sent, each one once, with a pause after each message. It has no thread, no lock and no clock.
class SendQueue
{
public:
    /// Applies to the message already sent too.
    void setDelay(Duration delay) noexcept;
    [[nodiscard]] Duration delay() const noexcept;

    /// Adds a key at the end; a key that already waits keeps its place.
    void add(Key key);

    void removeIf(const std::function<bool(const Key&)>& isRemoved);
    [[nodiscard]] bool contains(Key key) const noexcept;

    /// Removes and gives the first key, or nothing if none waits or if the pause is not over. If a message is sent for
    /// this key, messageSent() must be called before the next take(): the queue does not know what is being sent.
    [[nodiscard]] std::optional<Key> take(TimePoint now);

    /// Tells when a message was sent: it ends when the sending returned, or later if its bytes last longer on the cable.
    void messageSent(TimePoint start, TimePoint returned, std::size_t byteCount) noexcept;

    /// Time from which take() gives a key, or nothing if none waits.
    [[nodiscard]] std::optional<TimePoint> nextTime() const noexcept;

private:
    std::deque<Key> waiting;
    Duration pause = defaultDelay;
    std::optional<TimePoint> lastEnd;
};

} // namespace superjx::midi
