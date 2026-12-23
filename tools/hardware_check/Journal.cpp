// SPDX-License-Identifier: AGPL-3.0-or-later
#include "hardware_check/Journal.hpp"

#include <utility>

namespace superjx::hardware_check
{

// RQ-MID-007
Journal::Journal(std::function<midi::TimePoint()> now) : clock(std::move(now)) {}

// RQ-MID-008, DEC-MID-007: noted before the message leaves, since its repetition can arrive before the sending returns
void Journal::sending(std::span<const std::uint8_t> bytes)
{
    const std::lock_guard lock(mutex);
    add(Event::sending, bytes);
    lastSending = entries.back().time;
}

// RQ-MID-008, RQ-MID-010, DEC-MID-007
void Journal::sendingEnded(std::span<const std::uint8_t> bytes, bool hasLeft)
{
    const std::lock_guard lock(mutex);
    lastSending = clock();
    if (hasLeft)
        ++left;
    else
        add(Event::sendingFailed, bytes);
}

// RQ-MID-007, RQ-MID-008, DEC-MID-007
void Journal::received(std::span<const std::uint8_t> bytes)
{
    const std::lock_guard lock(mutex);
    add(Event::received, bytes, lastSending && clock() - *lastSending <= repetitionWindow);
}

// RQ-MID-007
std::vector<Entry> Journal::take()
{
    const std::lock_guard lock(mutex);
    return std::exchange(entries, {});
}

// RQ-MID-010
std::size_t Journal::leftCount() const
{
    const std::lock_guard lock(mutex);
    return left;
}

// RQ-MID-007: called with the lock held
void Journal::add(Event event, std::span<const std::uint8_t> bytes, bool isPossibleRepetition)
{
    entries.push_back({clock(), event, midi::Bytes(bytes.begin(), bytes.end()), isPossibleRepetition});
}

} // namespace superjx::hardware_check
