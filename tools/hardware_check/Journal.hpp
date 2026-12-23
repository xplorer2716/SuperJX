// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi/Ports.hpp"
#include "midi/SendQueue.hpp"

#include <chrono>
#include <cstddef>
#include <functional>
#include <mutex>
#include <optional>
#include <span>
#include <vector>

namespace superjx::hardware_check
{

/// Time after a sending during which a received message may be its repetition by the synthesizer.
inline constexpr std::chrono::milliseconds repetitionWindow{500};

/// What happened to a message.
enum class Event
{
    sending,
    sendingFailed,
    received
};

/// One message that went through a port.
struct Entry
{
    midi::TimePoint time;
    Event event = Event::sending;
    midi::Bytes bytes;
    bool isPossibleRepetition = false; ///< Only for a received message.

    bool operator==(const Entry&) const = default;
};

/// Messages in the order in which they went through the ports. Any thread can use it.
class Journal
{
public:
    /// The clock can be called by any thread.
    explicit Journal(std::function<midi::TimePoint()> now);

    /// Called just before a message is sent.
    void sending(std::span<const std::uint8_t> bytes);

    /// Called when the sending of this message returns.
    void sendingEnded(std::span<const std::uint8_t> bytes, bool hasLeft);

    void received(std::span<const std::uint8_t> bytes);

    /// Gives the entries added since the last call.
    [[nodiscard]] std::vector<Entry> take();

    /// Number of messages that have left since the beginning.
    [[nodiscard]] std::size_t leftCount() const;

private:
    void add(Event event, std::span<const std::uint8_t> bytes, bool isPossibleRepetition = false);

    const std::function<midi::TimePoint()> clock;
    mutable std::mutex mutex; // Protects all that follows
    std::vector<Entry> entries;
    std::optional<midi::TimePoint> lastSending;
    std::size_t left = 0;
};

} // namespace superjx::hardware_check
