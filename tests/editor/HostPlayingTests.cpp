// SPDX-License-Identifier: AGPL-3.0-or-later
#include "CoreBench.hpp"
#include "editor/HostPlaying.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <utility>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::tests;
using namespace std::chrono_literals;

namespace
{

using Messages = std::vector<midi::Bytes>;

/// Host whose notes are chosen by the test (RQ-DAW-018).
class SimulatedPlayer final : public HostPlaying
{
public:
    Messages waiting;
    bool hasCalled = true;
    bool isIncomplete = false;

    // DEC-DAW-013
    bool isCalled() const noexcept override { return hasCalled; }

    // RQ-DAW-018, RQ-DAW-020
    HostPlayed take() override { return {std::exchange(waiting, {}), std::exchange(isIncomplete, false)}; }

    // RQ-DAW-018
    void forget() noexcept override { waiting.clear(); }
};

/// Core whose host plays, with an open output (RQ-DAW-018).
struct PlayerBench
{
    SimulatedPlayer player;
    SessionCore core{jx10::ParameterSet::vecoven3(), [] {}, nullptr, &player};
    midi::TimePoint now = start;

    PlayerBench() { core.startOutput([] {}); }

    /// Plays a message now (RQ-DAW-018).
    void plays(const midi::Bytes& message) { player.waiting.push_back(message); }

    /// All that leaves now, one message after the other (RQ-DAW-018).
    Messages sendAll()
    {
        Messages all;
        for (auto messages = core.next(now).messages; !messages.empty(); messages = core.next(now).messages)
        {
            core.sent(now, now, 1);
            all.insert(all.end(), messages.begin(), messages.end());
        }
        return all;
    }
};

} // namespace

SCENARIO("What the host plays goes to the JX-10", "[RQ-DAW-018][DEC-DAW-013]")
{
    GIVEN("an open output and control channel 5")
    {
        PlayerBench bench;
        REQUIRE(bench.core.chooseChannel(5));
        WHEN("the host plays a note, a controller, the pedal, a pitch bend and an aftertouch on channel 1")
        {
            for (const auto& message : Messages{{0x90, 60, 100}, {0xB0, 1, 50}, {0xB0, 64, 127}, {0xE0, 0, 80}, {0xD0, 30}, {0x80, 60, 64}})
                bench.plays(message);
            THEN("they leave in the same order on channel 5")
            {
                CHECK(bench.sendAll() == Messages{{0x94, 60, 100}, {0xB4, 1, 50}, {0xB4, 64, 127}, {0xE4, 0, 80}, {0xD4, 30}, {0x84, 60, 64}});
            }
        }
        WHEN("a parameter changes, then a note arrives")
        {
            REQUIRE_FALSE(bench.core.change(resonanceA, 80, Origin::user).empty());
            bench.plays({0x90, 60, 100});
            THEN("the note leaves first")
            {
                CHECK(bench.sendAll() == Messages{{0x94, 60, 100}, ipr(resonanceA, 80, 4)});
            }
        }
    }
    GIVEN("notes played without an open output")
    {
        SimulatedPlayer player;
        SessionCore core{jx10::ParameterSet::vecoven3(), [] {}, nullptr, &player};
        player.waiting.push_back({0x90, 60, 100});
        CHECK(core.next(start).messages.empty());
        WHEN("an output is opened")
        {
            core.startOutput([] {});
            THEN("they do not leave")
            {
                CHECK(core.next(start).messages.empty());
                CHECK(player.waiting.empty());
            }
        }
    }
}

SCENARIO("A note of the host leaves at once", "[RQ-DAW-020][DEC-DAW-013]")
{
    GIVEN("a chord given by the host")
    {
        PlayerBench bench;
        bench.plays({0x90, 60, 100});
        bench.plays({0x90, 64, 100});
        THEN("both notes leave at once, and the thread asks again after 1 ms at most")
        {
            CHECK(bench.sendAll() == Messages{{0x90, 60, 100}, {0x90, 64, 100}});
            const auto next = bench.core.next(start).askAgainAt;
            REQUIRE(next.has_value());
            CHECK(*next <= start + 1ms);
        }
    }
    GIVEN("a program that no host calls")
    {
        PlayerBench bench;
        bench.player.hasCalled = false;
        THEN("the thread is not kept busy")
        {
            CHECK_FALSE(bench.core.next(start).askAgainAt.has_value());
        }
    }
}

SCENARIO("The notes held by the host are ended", "[RQ-DAW-019]")
{
    GIVEN("two notes held, one ended, and the pedal down")
    {
        PlayerBench bench;
        for (const auto& message : Messages{{0x90, 60, 100}, {0x90, 62, 100}, {0x90, 64, 100}, {0xB0, 64, 127}, {0x90, 62, 0}})
            bench.plays(message);
        REQUIRE(bench.sendAll().size() == 5);
        const Messages ends{{0x80, 60, 64}, {0x80, 64, 64}, {0xB0, 64, 0}};
        WHEN("the output is about to be closed")
        {
            bench.core.finishOutput({});
            THEN("the ends of both held notes and that of the pedal leave")
            {
                CHECK(bench.sendAll() == ends);
            }
        }
        WHEN("another channel is chosen")
        {
            REQUIRE(bench.core.chooseChannel(2));
            THEN("the ends leave on the earlier channel, once")
            {
                CHECK(bench.sendAll() == ends);
                bench.core.finishOutput({});
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("the same channel is chosen again")
        {
            REQUIRE(bench.core.chooseChannel(1));
            THEN("nothing leaves")
            {
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("messages of the host are lost")
        {
            bench.player.isIncomplete = true;
            bench.plays({0x90, 70, 100});
            THEN("the ends leave before the next note")
            {
                auto expected = ends;
                expected.push_back({0x90, 70, 100});
                CHECK(bench.sendAll() == expected);
            }
        }
        WHEN("a Patch is chosen in the window")
        {
            REQUIRE_FALSE(bench.core.choosePatch(2).empty());
            THEN("its program change alone leaves")
            {
                CHECK(bench.sendAll() == Messages{{0xC0, 2}});
            }
        }
    }
}
