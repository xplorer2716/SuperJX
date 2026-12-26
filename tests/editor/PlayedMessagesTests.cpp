// SPDX-License-Identifier: AGPL-3.0-or-later
#include "CoreBench.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <chrono>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::tests;

namespace
{

using Messages = std::vector<midi::Bytes>;

const midi::Bytes noteOn{0x90, 60, 100};
constexpr std::uint8_t clockByte = 0xF8;
constexpr std::uint8_t startByte = 0xFA;
constexpr std::uint8_t stopByte = 0xFC;

/// Core with an open output and an open controller input (RQ-STA-001).
struct PlayedBench : OpenBench
{
    std::uint64_t controllerOpening = core.startController();
    int wakes = 0;

    /// Opens the output with a sending thread that counts its calls (DEC-STA-008).
    PlayedBench() { core.startOutput([this] { ++wakes; }); }

    /// Receives messages on the controller input (RQ-STA-005).
    void play(const Messages& messages)
    {
        for (const auto& message : messages)
            core.receiveController(controllerOpening, message);
    }

    /// Next messages, sent at once, without any time passing (RQ-STA-015).
    Messages sendNow()
    {
        auto messages = core.next(now).messages;
        if (!messages.empty())
            endSending();
        return messages;
    }
};

/// "All notes off" on a channel from 0 to 15 (RQ-STA-012).
midi::Bytes allNotesOff(int channel)
{
    return {static_cast<std::uint8_t>(0xB0 | channel), 123, 0};
}

} // namespace

SCENARIO("Played messages leave on the playing channel", "[RQ-STA-005][DEC-STA-007][DEC-STA-008]")
{
    GIVEN("a controller input and control channel 5")
    {
        PlayedBench bench;
        REQUIRE(bench.core.chooseChannel(5));
        WHEN("each kind of channel message arrives on channel 1")
        {
            bench.play({noteOn, {0x80, 60, 0}, {0xA0, 60, 5}, {0xB0, 1, 50}, {0xD0, 7}, {0xE0, 1, 2}});
            THEN("each one leaves on channel 5, unchanged, in their order, and the sending thread is woken each time")
            {
                CHECK(bench.wakes == 6);
                CHECK(bench.sendAll() == Messages{{0x94, 60, 100}, {0x84, 60, 0}, {0xA4, 60, 5}, {0xB4, 1, 50}, {0xD4, 7}, {0xE4, 1, 2}});
            }
        }
        WHEN("the control channel becomes 6")
        {
            REQUIRE(bench.core.chooseChannel(6));
            bench.play({noteOn});
            THEN("the next note follows it")
            {
                CHECK(bench.sendAll() == Messages{{0x95, 60, 100}});
            }
        }
        WHEN("playing channel 3 is chosen, then a parameter changes")
        {
            REQUIRE(bench.core.choosePlayingChannel(3));
            bench.play({noteOn});
            bench.userSets(cutoffA, 64);
            THEN("the note leaves on channel 3, and the parameter on the control channel")
            {
                CHECK(bench.core.playingChannel() == 3);
                CHECK(bench.sendAll() == Messages{{0x92, 60, 100}, ipr(cutoffA, 64, 4)});
            }
        }
        WHEN("a channel out of range is chosen")
        {
            THEN("it is refused")
            {
                CHECK_FALSE(bench.core.choosePlayingChannel(GENERATE(0, 17)));
                CHECK(bench.core.playingChannel() == std::nullopt);
            }
        }
        WHEN("a text that is not one message arrives")
        {
            bench.play({{}, {60, 100}, {0x90, 60}, {0x90, 60, 100, 0x90}, {0x90, 60, 0x80}, {0xF4}, {0xF5}, {0xF7}, {0xF9}, {0xFD}, {0xF2, 1}});
            THEN("nothing leaves, since an output takes it for a failure")
            {
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("the input is closed, then a late message of it arrives")
        {
            bench.core.stopController();
            bench.play({noteOn});
            THEN("it does not leave")
            {
                CHECK(bench.sendAll().empty());
            }
        }
    }
    GIVEN("a controller input without an output")
    {
        Bench bench;
        const auto opening = bench.core.startController();
        bench.core.receiveController(opening, noteOn);
        WHEN("an output is opened")
        {
            bench.core.startOutput();
            THEN("nothing was kept")
            {
                CHECK(bench.sendAll().empty());
            }
        }
    }
}

SCENARIO("System messages leave unchanged", "[RQ-STA-011]")
{
    GIVEN("a controller input on control channel 5")
    {
        PlayedBench bench;
        REQUIRE(bench.core.chooseChannel(5));
        WHEN("start, 24 clocks and stop arrive")
        {
            Messages all{{startByte}};
            all.insert(all.end(), 24, {clockByte});
            all.push_back({stopByte});
            bench.play(all);
            THEN("the same messages leave in the same order")
            {
                CHECK(bench.sendAll() == all);
            }
        }
        WHEN("the other system messages arrive")
        {
            const Messages all{{0xF1, 5}, {0xF2, 1, 2}, {0xF3, 9}, {0xF6}, {0xFB}, {0xFE}, {0xFF}};
            bench.play(all);
            THEN("they leave too")
            {
                CHECK(bench.sendAll() == all);
            }
        }
    }
}

SCENARIO("A played message waits for the message being sent only", "[RQ-STA-015][RQ-MID-005][DEC-STA-007]")
{
    GIVEN("parameter changes that wait")
    {
        PlayedBench bench;
        bench.userSets(cutoffA, 64);
        bench.userSets(resonanceB, 65);
        bench.now += step;

        WHEN("notes arrive during the first one")
        {
            REQUIRE(bench.core.next(bench.now).messages == Messages{ipr(cutoffA, 64)});
            bench.play({noteOn, {clockByte}});
            bench.endSending();
            THEN("they leave at its end, without the pause, and the next change keeps its pause")
            {
                const auto end = bench.now;
                CHECK(bench.sendNow() == Messages{noteOn});
                CHECK(bench.sendNow() == Messages{{clockByte}});
                CHECK(bench.core.next(end + midi::defaultDelay / 2).messages.empty());
                CHECK(bench.core.next(end + midi::defaultDelay + std::chrono::milliseconds(1)).messages == Messages{ipr(resonanceB, 65)});
            }
        }
        WHEN("a clock arrives more often than the pause")
        {
            std::size_t changeCount = 0;
            for (int count = 0; count < 20; ++count)
            {
                bench.now += std::chrono::milliseconds(15);
                bench.play({{clockByte}});
                CHECK(bench.sendNow() == Messages{{clockByte}});
                changeCount += bench.sendNow().empty() ? 0U : 1U;
            }
            THEN("the changes leave all the same")
            {
                CHECK(changeCount == 2);
            }
        }
    }
    GIVEN("NRPN chosen")
    {
        PlayedBench bench;
        (void)bench.core.chooseTransport(Transport::nrpn);
        bench.userSets(cutoffA, 64);
        const auto change = bench.startSending();
        WHEN("a note arrives during the three controllers of a change")
        {
            bench.play({noteOn});
            bench.endSending();
            THEN("it leaves after the third one")
            {
                CHECK(change.size() == 3);
                CHECK(bench.sendNow() == Messages{noteOn});
            }
        }
    }
}

SCENARIO("A program change selects a Patch and doubts the sound", "[RQ-STA-006][DEC-STA-011]")
{
    GIVEN("a confirmed sound, control channel 5 and playing channel 3")
    {
        PlayedBench bench;
        bench.confirmSound(1);
        REQUIRE(bench.core.chooseChannel(5));
        REQUIRE(bench.core.choosePlayingChannel(3));
        WHEN("program change 12 arrives on channel 1")
        {
            bench.play({{0xC0, 12}});
            const auto changes = bench.apply();
            THEN("it leaves on channel 5, and the values are kept and unconfirmed until those of the JX-10 arrive")
            {
                CHECK(bench.sendAll() == Messages{{0xC4, 12}});
                CHECK(changes.size() == targetCount);
                for (const auto target : {Target::patch, Target::toneA, Target::toneB})
                    CHECK(bench.core.isUnconfirmed(target));
                CHECK(bench.core.value(cutoffA) == 1);
                for (const auto target : {Target::patch, Target::toneA, Target::toneB})
                    bench.receive(apr(target, 2, 4));
                (void)bench.apply();
                CHECK_FALSE(bench.core.isUnconfirmed(Target::patch));
                CHECK(bench.core.value(cutoffA) == 2);
            }
        }
        WHEN("it arrives while changes and a whole Tone wait, then another change is made")
        {
            bench.userSets(portamentoTime, 7);
            (void)bench.core.copyTone(Target::toneA);
            bench.play({{0xC0, 12}});
            bench.userSets(resonanceB, 9);
            THEN("what waited never leaves, and what follows does")
            {
                CHECK(bench.sendAll() == Messages{{0xC4, 12}, ipr(resonanceB, 9, 4)});
            }
        }
    }
    GIVEN("a confirmed sound without an open output")
    {
        Bench bench;
        bench.confirmSound(1);
        bench.core.receiveController(bench.core.startController(), midi::Bytes{0xC0, 12});
        THEN("nothing is unconfirmed")
        {
            CHECK(bench.apply().empty());
            CHECK_FALSE(bench.core.isUnconfirmed(Target::patch));
        }
    }
}

SCENARIO("The held notes are released before what would lose their end", "[RQ-STA-012]")
{
    GIVEN("a controller input on playing channel 5, with the option on or off")
    {
        PlayedBench bench;
        const bool isOn = GENERATE(true, false);
        REQUIRE(bench.core.choosePlayingChannel(5));
        bench.core.setNoteRelease(isOn);
        CHECK(bench.core.releasesNotes() == isOn);
        const auto released = [isOn](Messages after)
        {
            if (isOn)
                after.insert(after.begin(), allNotesOff(4));
            return after;
        };
        WHEN("the input is closed")
        {
            bench.core.stopController();
            THEN("\"all notes off\" leaves on the playing channel, if the option is on")
            {
                CHECK(bench.sendAll() == released({}));
            }
        }
        WHEN("a program change arrives")
        {
            bench.play({{0xC0, 12}});
            THEN("it leaves before it")
            {
                CHECK(bench.sendAll() == released({{0xC0, 12}}));
            }
        }
        WHEN("another playing channel is chosen, or the same one")
        {
            REQUIRE(bench.core.choosePlayingChannel(5));
            const auto forTheSame = bench.sendAll();
            REQUIRE(bench.core.choosePlayingChannel(6));
            bench.play({noteOn});
            THEN("it leaves on the earlier channel, once")
            {
                CHECK(forTheSame.empty());
                CHECK(bench.sendAll() == released({{0x95, 60, 100}}));
            }
        }
        WHEN("the control channel changes")
        {
            REQUIRE(bench.core.chooseChannel(9));
            THEN("nothing leaves, since the playing channel does not follow it")
            {
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("the playing channel follows the control channel, which then changes")
        {
            REQUIRE(bench.core.chooseChannel(5));
            REQUIRE(bench.core.choosePlayingChannel(std::nullopt));
            const auto whenItFollows = bench.sendAll();
            REQUIRE(bench.core.chooseChannel(9));
            THEN("it leaves at the change of the channel that is used only")
            {
                CHECK(whenItFollows.empty());
                CHECK(bench.sendAll() == released({}));
            }
        }
    }
    GIVEN("the option on, without a controller input")
    {
        OpenBench bench;
        bench.core.setNoteRelease(true);
        REQUIRE(bench.core.choosePlayingChannel(6));
        THEN("nothing leaves")
        {
            CHECK(bench.sendAll().empty());
        }
    }
}

SCENARIO("A blocked output does not keep played messages for ever", "[RQ-STA-005][DEC-STA-007]")
{
    GIVEN("a line that is full")
    {
        PlayedBench bench;
        for (std::size_t count = 0; count < maximumPlayedCount; ++count)
            bench.play({{clockByte}});
        WHEN("one more note arrives")
        {
            bench.play({noteOn});
            THEN("the line is emptied, and the notes are released before it")
            {
                CHECK(bench.sendAll() == Messages{allNotesOff(0), noteOn});
            }
        }
    }
    GIVEN("a note that waits when the output fails")
    {
        PlayedBench bench;
        bench.play({noteOn, noteOn});
        REQUIRE_FALSE(bench.startSending().empty());
        bench.core.failed({});
        bench.play({noteOn});
        THEN("nothing waits for another output")
        {
            CHECK(bench.core.next(bench.now).messages.empty());
        }
    }
}
