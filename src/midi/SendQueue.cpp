// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi/SendQueue.hpp"

#include <algorithm>

namespace superjx::midi
{

namespace
{

// 10 bits at 31250 baud (RQ-MID-005)
constexpr std::chrono::microseconds byteDuration{320};

} // namespace

// RQ-MID-005
void SendQueue::setDelay(Duration delay) noexcept
{
    pause = delay;
}

// RQ-STA-016
Duration SendQueue::delay() const noexcept
{
    return pause;
}

// RQ-MID-006, DEC-MID-003
void SendQueue::add(Key key)
{
    if (!contains(key))
        waiting.push_back(key);
}

// RQ-MID-006, DEC-MID-003: a whole Tone or Patch replaces the waiting keys that it contains
void SendQueue::removeIf(const std::function<bool(const Key&)>& isRemoved)
{
    std::erase_if(waiting, isRemoved);
}

// RQ-MID-006
bool SendQueue::contains(Key key) const noexcept
{
    return std::find(waiting.begin(), waiting.end(), key) != waiting.end();
}

// RQ-MID-005, RQ-MID-012, DEC-MID-003: the time is an argument, so that tests need no waiting
std::optional<Key> SendQueue::take(TimePoint now)
{
    const auto next = nextTime();
    if (!next || now < *next)
        return std::nullopt;
    const auto key = waiting.front();
    waiting.pop_front();
    return key;
}

// RQ-MID-005: a driver may return before the last byte has left, or long after
void SendQueue::messageSent(TimePoint start, TimePoint returned, std::size_t byteCount) noexcept
{
    const auto cableEnd = start + byteDuration * static_cast<Duration::rep>(byteCount);
    lastEnd = std::max<TimePoint>(returned, cableEnd);
}

// RQ-MID-005
std::optional<TimePoint> SendQueue::nextTime() const noexcept
{
    if (waiting.empty())
        return std::nullopt;
    // Before any sending: the origin of the clock, always past. TimePoint::min() would overflow in "next - now".
    return lastEnd ? *lastEnd + pause : TimePoint{};
}

} // namespace superjx::midi
