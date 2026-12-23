// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "SoundMessages.hpp"
#include "editor/SessionCore.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <cstdint>
#include <numeric>
#include <utility>
#include <vector>

namespace superjx::tests
{

inline constexpr midi::TimePoint start{std::chrono::hours(1)};
// Longer than the pause after any message of these tests
inline constexpr std::chrono::seconds step{1};

/// Core with its message thread, its input and its sending thread played by the test (RQ-MID-012).
struct Bench
{
    int requests = 0;
    midi::TimePoint now = start;
    editor::SessionCore core{jx10::ParameterSet::vecoven3(), [this] { ++requests; }};
    std::uint64_t inputOpening = core.changeInput();

    /// Changes a value; false if it is refused (RQ-TON-001).
    bool changes(editor::ParameterId parameter, int value, editor::Origin origin) { return !core.change(parameter, value, origin).empty(); }

    /// Changes a value as the user does (RQ-TON-001).
    void userSets(editor::ParameterId parameter, int value) { REQUIRE(changes(parameter, value, editor::Origin::user)); }

    /// Receives a message on the current input, without applying it (RQ-MID-007).
    void receive(const midi::Bytes& message) { core.receive(inputOpening, message); }

    /// Applies what was received, and gives the notifications (RQ-MID-007).
    std::vector<editor::SoundChange> apply()
    {
        std::vector<editor::SoundChange> all;
        for (auto count = core.startDispatch(); count > 0; --count)
            for (auto& change : core.applyNext())
                all.push_back(std::move(change));
        return all;
    }

    /// Receives a whole sound whose bytes are all equal, which confirms it (RQ-MID-013).
    void confirmSound(int value)
    {
        for (const auto target : {editor::Target::patch, editor::Target::toneA, editor::Target::toneB})
            receive(apr(target, value));
        REQUIRE(apply().size() == editor::targetCount);
    }

    /// Takes the next messages, still being sent (RQ-MID-005).
    std::vector<midi::Bytes> startSending()
    {
        now += step;
        return core.next(now).messages;
    }

    /// Ends the current sending (RQ-MID-005).
    void endSending() { core.sent(now, now, 1); }

    /// Sends all that waits, and gives the messages (RQ-MID-005).
    std::vector<midi::Bytes> sendAll()
    {
        std::vector<midi::Bytes> all;
        for (auto messages = startSending(); !messages.empty(); messages = startSending())
        {
            endSending();
            all.insert(all.end(), messages.begin(), messages.end());
        }
        return all;
    }
};

/// Core whose output is open (RQ-MID-001).
struct OpenBench : Bench
{
    /// Opens the output (RQ-MID-001).
    OpenBench() { core.startOutput(); }
};

/// Every number of a target, from 0 (RQ-MID-007).
inline std::vector<int> numbersUpTo(int last)
{
    std::vector<int> numbers(static_cast<std::size_t>(last) + 1);
    std::iota(numbers.begin(), numbers.end(), 0);
    return numbers;
}

} // namespace superjx::tests
