// SPDX-License-Identifier: AGPL-3.0-or-later
#include "CoreBench.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <chrono>
#include <optional>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::tests;

namespace
{

using Messages = std::vector<midi::Bytes>;

constexpr int soundValue = 5;
constexpr int editedValue = 64;
constexpr int patchA3 = 2;
constexpr int tone18 = 17;
constexpr int numberOfToneB = 9;

/// Parameters of the Patch that hold the numbers of the Tones (FACT-VEC-226, FACT-VEC-234).
constexpr ParameterId upperTone{Target::patch, 0x1D};
constexpr ParameterId lowerTone{Target::patch, 0x26};

/// Program change of a Patch on a channel from 0 to 15 (FACT-HWT-200).
midi::Bytes programChange(int number, int channel = 0)
{
    return {static_cast<std::uint8_t>(0xC0 | channel), static_cast<std::uint8_t>(number)};
}

/// Core with an open output and the whole sound of a Patch, as the JX-10 sends it (FACT-HWT-005).
struct LoadedBench : OpenBench
{
    // RQ-SYC-004
    LoadedBench() { load(0); }

    /// Receives what the JX-10 sends when it loads a Patch, whose Tones have the numbers of the Patch 2 (FACT-HWT-200).
    void load(int patch)
    {
        for (const auto& [target, number] : {std::pair{Target::patch, patch}, {Target::toneA, 10}, {Target::toneB, numberOfToneB}})
        {
            receive(pgr(target, number));
            receive(apr(target, soundValue));
        }
        (void)apply();
    }

    /// The three numbers: Patch, Tone A, Tone B (RQ-SYC-001).
    [[nodiscard]] std::vector<std::optional<int>> numbers() const
    {
        return {core.program(Target::patch), core.program(Target::toneA), core.program(Target::toneB)};
    }

    /// Parts whose values are unconfirmed: Patch, Tone A, Tone B (RQ-MID-013).
    [[nodiscard]] std::vector<bool> unconfirmed() const
    {
        return {core.isUnconfirmed(Target::patch), core.isUnconfirmed(Target::toneA), core.isUnconfirmed(Target::toneB)};
    }

    /// What the choice of a Patch, of a Tone A and of a Tone B would lose (RQ-SYC-005).
    [[nodiscard]] std::vector<bool> losses() const
    {
        return {core.wouldLoseEdits(Target::patch), core.wouldLoseEdits(Target::toneA), core.wouldLoseEdits(Target::toneB)};
    }
};

/// Time left to the JX-10 for its whole answer to a Patch chosen in the window (RQ-SYC-007).
constexpr std::chrono::milliseconds answerLimit{500};
constexpr std::chrono::milliseconds instant{1};

/// Core that has just sent the program change of a Patch chosen in the window (RQ-SYC-007).
struct AskingBench : LoadedBench
{
    // RQ-SYC-007
    AskingBench() { choose(patchA3); }

    /// Chooses a Patch and sends its program change, whose time starts the limit (RQ-SYC-007).
    void choose(int number)
    {
        REQUIRE_FALSE(core.choosePatch(number).empty());
        REQUIRE(startSending() == Messages{programChange(number)});
        endSending();
        REQUIRE(core.next(now).messages.empty());
    }

    /// Receives the beginning of the answer: all but the values of Tone B (FACT-HWT-204).
    void receiveCutAnswer(int number)
    {
        for (const auto& message : {pgr(Target::patch, number), apr(Target::patch, soundValue), pgr(Target::toneA, 10),
                                    apr(Target::toneA, soundValue), pgr(Target::toneB, numberOfToneB)})
            receive(message);
        (void)apply();
    }

    /// Messages that leave when the limit is reached (RQ-SYC-007).
    [[nodiscard]] Messages sentAtLimit()
    {
        now += answerLimit;
        auto messages = core.next(now).messages;
        if (!messages.empty())
            endSending();
        return messages;
    }
};

using Numbers = std::vector<std::optional<int>>;
using Flags = std::vector<bool>;

} // namespace

SCENARIO("A Patch chosen in the window is loaded by the JX-10", "[RQ-SYC-002][DEC-SYC-001]")
{
    GIVEN("a known sound, and control channel 5")
    {
        LoadedBench bench;
        REQUIRE(bench.core.chooseChannel(5));
        WHEN("the Patch A3 is chosen")
        {
            const auto told = bench.core.choosePatch(patchA3);
            THEN("its program change leaves, its number alone is known, and the values are kept but unconfirmed")
            {
                CHECK(told.size() == targetCount);
                CHECK(bench.sendAll() == Messages{programChange(patchA3, 4)});
                CHECK(bench.numbers() == Numbers{patchA3, std::nullopt, std::nullopt});
                CHECK(bench.unconfirmed() == Flags{true, true, true});
                CHECK(bench.core.value(cutoffA) == soundValue);
            }
        }
    }
    GIVEN("a Patch just chosen")
    {
        LoadedBench bench;
        REQUIRE_FALSE(bench.core.choosePatch(patchA3).empty());
        REQUIRE(bench.sendAll().size() == 1);
        WHEN("the answer of the JX-10 arrives")
        {
            bench.load(patchA3);
            THEN("the numbers and the values are confirmed, and nothing is sent back")
            {
                CHECK(bench.numbers() == Numbers{patchA3, 10, numberOfToneB});
                CHECK(bench.unconfirmed() == Flags{false, false, false});
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("it is chosen again")
        {
            REQUIRE_FALSE(bench.core.choosePatch(patchA3).empty());
            THEN("its program change leaves again")
            {
                CHECK(bench.sendAll() == Messages{programChange(patchA3)});
            }
        }
    }
    GIVEN("a change and a whole Tone that wait")
    {
        LoadedBench bench;
        bench.userSets(cutoffA, editedValue);
        REQUIRE_FALSE(bench.core.copyTone(Target::toneA).empty());
        WHEN("a Patch is chosen")
        {
            REQUIRE_FALSE(bench.core.choosePatch(patchA3).empty());
            THEN("the program change leaves alone")
            {
                CHECK(bench.sendAll() == Messages{programChange(patchA3)});
            }
        }
    }
    GIVEN("NRPN chosen")
    {
        LoadedBench bench;
        bench.core.chooseTransport(Transport::nrpn);
        WHEN("a Patch is chosen")
        {
            REQUIRE_FALSE(bench.core.choosePatch(patchA3).empty());
            THEN("its program change leaves")
            {
                CHECK(bench.sendAll() == Messages{programChange(patchA3)});
            }
        }
    }
}

SCENARIO("A Patch that cannot be loaded is refused", "[RQ-SYC-002]")
{
    GIVEN("an open output")
    {
        LoadedBench bench;
        THEN("a number out of A1 to H8 changes nothing")
        {
            const int number = GENERATE(-1, 64);
            CHECK(bench.core.choosePatch(number).empty());
            CHECK(bench.numbers() == Numbers{0, 10, numberOfToneB});
            CHECK(bench.sendAll().empty());
        }
    }
    GIVEN("no open output")
    {
        Bench bench;
        THEN("nothing changes, for a Patch nor for a Tone")
        {
            CHECK(bench.core.choosePatch(patchA3).empty());
            CHECK(bench.core.chooseTone(Target::toneA, tone18).empty());
            CHECK_FALSE(bench.core.program(Target::patch).has_value());
            CHECK_FALSE(bench.core.program(Target::toneA).has_value());
        }
    }
}

SCENARIO("A Tone chosen in the window is loaded by the JX-10", "[RQ-SYC-003][DEC-SYC-002]")
{
    GIVEN("a known sound")
    {
        LoadedBench bench;
        WHEN("the Tone 18 is chosen for one of them")
        {
            const auto [tone, holder, other] =
                GENERATE(std::tuple{Target::toneA, upperTone, Target::toneB}, std::tuple{Target::toneB, lowerTone, Target::toneA});
            const auto numberOfOther = bench.core.program(other);
            REQUIRE_FALSE(bench.core.chooseTone(tone, tone18).empty());
            THEN("the parameter of the Patch leaves alone, and this Tone alone has a new number and is unconfirmed")
            {
                CHECK(bench.sendAll() == Messages{ipr(holder, tone18)});
                CHECK(bench.core.value(holder) == tone18);
                CHECK(bench.core.program(tone) == tone18);
                CHECK(bench.core.isUnconfirmed(tone));
                CHECK(bench.core.program(Target::patch) == 0);
                CHECK(bench.core.program(other) == numberOfOther);
                CHECK_FALSE(bench.core.isUnconfirmed(other));
                CHECK_FALSE(bench.core.isUnconfirmed(Target::patch));
            }
        }
        WHEN("changes wait for each part, then a Tone is chosen for A")
        {
            bench.userSets(cutoffA, editedValue);
            bench.userSets(resonanceB, editedValue);
            bench.userSets(portamentoTime, editedValue);
            REQUIRE_FALSE(bench.core.chooseTone(Target::toneA, tone18).empty());
            THEN("those of A never leave")
            {
                CHECK(bench.sendAll()
                      == Messages{ipr(resonanceB, editedValue), ipr(portamentoTime, editedValue), ipr(upperTone, tone18)});
            }
        }
        WHEN("the link is on, and a Tone is chosen for A")
        {
            bench.core.setLink(true);
            REQUIRE_FALSE(bench.core.chooseTone(Target::toneA, tone18).empty());
            THEN("the number of B stays")
            {
                CHECK(bench.core.program(Target::toneB) == numberOfToneB);
                CHECK(bench.sendAll() == Messages{ipr(upperTone, tone18)});
            }
        }
        THEN("a number out of 1 to 100, or a target that is not a Tone, changes nothing")
        {
            const auto [target, number] = GENERATE(std::pair{Target::toneA, -1}, std::pair{Target::toneA, 100}, std::pair{Target::patch, 1});
            CHECK(bench.core.chooseTone(target, number).empty());
            CHECK(bench.sendAll().empty());
        }
        WHEN("NRPN is chosen")
        {
            bench.core.chooseTransport(Transport::nrpn);
            THEN("no Tone can be chosen")
            {
                CHECK(bench.core.chooseTone(Target::toneA, tone18).empty());
                CHECK(bench.core.program(Target::toneA) == 10);
            }
        }
    }
}

SCENARIO("The numbers follow a choice made elsewhere", "[RQ-SYC-004][RQ-MID-013][RQ-STA-006]")
{
    GIVEN("known numbers")
    {
        LoadedBench bench;
        const auto controller = bench.core.startController();
        WHEN("the PGR message of a Patch arrives alone")
        {
            bench.receive(pgr(Target::patch, 63));
            (void)bench.apply();
            THEN("the numbers of the Tones are not known")
            {
                CHECK(bench.numbers() == Numbers{63, std::nullopt, std::nullopt});
            }
        }
        WHEN("a program change arrives on the controller input")
        {
            const auto [sent, shown] = GENERATE(std::pair{12, std::optional{12}}, std::pair{64, std::optional<int>{}});
            bench.core.receiveController(controller, programChange(sent));
            (void)bench.apply();
            THEN("its number is known if it is one from A1 to H8")
            {
                CHECK(bench.numbers() == Numbers{shown, std::nullopt, std::nullopt});
            }
        }
        WHEN("the controller chooses a Patch of the cartridge after an edit")
        {
            bench.userSets(cutoffA, editedValue);
            bench.core.receiveController(controller, programChange(64));
            (void)bench.apply();
            THEN("the edit would still be lost, since nothing says that a Patch was loaded")
            {
                CHECK(bench.losses() == Flags{true, true, false});
            }
        }
        WHEN("a project replaces the sound")
        {
            (void)bench.core.replaceSound(bench.core.sound());
            THEN("no number is known")
            {
                CHECK(bench.numbers() == Numbers{std::nullopt, std::nullopt, std::nullopt});
            }
        }
    }
}

SCENARIO("The session knows what a choice would lose", "[RQ-SYC-005][DEC-SYC-003]")
{
    GIVEN("a new session")
    {
        const Bench bench;
        THEN("nothing would be lost")
        {
            CHECK_FALSE(bench.core.wouldLoseEdits(Target::patch));
        }
    }
    GIVEN("a sound just loaded")
    {
        LoadedBench bench;
        CHECK(bench.losses() == Flags{false, false, false});
        WHEN("a value of Tone B changes, wherever it comes from")
        {
            const int way = GENERATE(0, 1, 2, 3, 4);
            const auto controller = bench.core.startController();
            CAPTURE(way);
            if (way == 0)
                bench.userSets(resonanceB, editedValue);
            else if (way == 1)
                REQUIRE(bench.changes(resonanceB, editedValue, Origin::host));
            else if (way == 2)
                bench.core.receiveController(controller, ipr(resonanceB, editedValue));
            else if (way == 3)
                bench.receive(ipr(resonanceB, editedValue));
            else
                for (const auto& message : {midi::Bytes{0xB0, 99, 1}, midi::Bytes{0xB0, 98, 23}, midi::Bytes{0xB0, 6, editedValue}})
                    bench.receive(message);
            (void)bench.apply();
            THEN("the choice of a Patch or of a Tone B would lose it")
            {
                CHECK(bench.losses() == Flags{true, false, true});
            }
            AND_WHEN("another Patch is received whole, after what was sent")
            {
                (void)bench.sendAll();
                bench.load(patchA3);
                THEN("nothing would be lost")
                {
                    CHECK(bench.losses() == Flags{false, false, false});
                }
            }
            AND_WHEN("a Patch is chosen")
            {
                REQUIRE_FALSE(bench.core.choosePatch(patchA3).empty());
                THEN("nothing would be lost any more")
                {
                    CHECK(bench.losses() == Flags{false, false, false});
                }
            }
        }
        WHEN("a Tone is chosen for A, and answered")
        {
            bench.userSets(cutoffA, editedValue);
            REQUIRE_FALSE(bench.core.chooseTone(Target::toneA, tone18).empty());
            (void)bench.sendAll();
            bench.receive(pgr(Target::toneA, tone18));
            bench.receive(apr(Target::toneA, soundValue));
            (void)bench.apply();
            THEN("the Patch alone was edited, since it holds the number")
            {
                CHECK(bench.losses() == Flags{true, false, false});
            }
        }
        WHEN("a value is edited after the reception of a whole sound that was not applied yet")
        {
            bench.receive(pgr(Target::toneA, 1));
            bench.receive(apr(Target::toneA, soundValue));
            bench.userSets(cutoffA, editedValue);
            (void)bench.apply();
            THEN("this edit is not forgotten")
            {
                CHECK(bench.losses() == Flags{true, true, false});
            }
        }
        WHEN("a Tone alone is chosen on the panel")
        {
            bench.receive(pgr(Target::toneA, tone18));
            bench.receive(apr(Target::toneA, soundValue));
            (void)bench.apply();
            THEN("the Patch was edited, since it holds the number")
            {
                CHECK(bench.losses() == Flags{true, false, false});
            }
        }
        WHEN("a name is entered")
        {
            REQUIRE_FALSE(bench.core.setName(Target::patch, "MY PATCH").empty());
            THEN("it would be lost with the Patch")
            {
                CHECK(bench.losses() == Flags{true, false, false});
            }
        }
        WHEN("a project replaces the sound")
        {
            (void)bench.core.replaceSound(bench.core.sound());
            THEN("each choice would lose a part of it")
            {
                CHECK(bench.losses() == Flags{true, true, true});
            }
        }
    }
}

SCENARIO("A Patch whose answer is cut is asked a second time", "[RQ-SYC-007][DEC-SYC-006]")
{
    GIVEN("a Patch chosen in the window")
    {
        AskingBench bench;
        WHEN("its answer is cut")
        {
            bench.receiveCutAnswer(patchA3);
            THEN("nothing leaves before the limit, for which the sending thread is told when to ask again")
            {
                const auto limit = bench.now + answerLimit;
                const auto answer = bench.core.next(limit - instant);
                CHECK(answer.messages.empty());
                CHECK(answer.askAgainAt == limit);
            }
            THEN("its program change leaves again at the limit, once only")
            {
                CHECK(bench.sentAtLimit() == Messages{programChange(patchA3)});
                bench.receiveCutAnswer(patchA3);
                CHECK(bench.sendAll().empty());
            }
            THEN("the second answer confirms the whole sound")
            {
                REQUIRE(bench.sentAtLimit().size() == 1);
                bench.load(patchA3);
                CHECK(bench.numbers() == Numbers{patchA3, 10, numberOfToneB});
                CHECK(bench.unconfirmed() == Flags{false, false, false});
                CHECK(bench.losses() == Flags{false, false, false});
            }
        }
        WHEN("its number alone arrives")
        {
            bench.receive(pgr(Target::patch, patchA3));
            (void)bench.apply();
            THEN("its program change leaves again")
            {
                CHECK(bench.sentAtLimit() == Messages{programChange(patchA3)});
            }
        }
        WHEN("its answer is whole")
        {
            bench.load(patchA3);
            THEN("nothing leaves")
            {
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("nothing arrives")
        {
            THEN("nothing leaves, even if a cut answer comes later")
            {
                CHECK(bench.sentAtLimit().empty());
                bench.receiveCutAnswer(patchA3);
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("the rest of the answer still waits for the message thread at the limit")
        {
            bench.receiveCutAnswer(patchA3);
            bench.receive(apr(Target::toneB, soundValue));
            THEN("nothing leaves, then nor once it is applied")
            {
                CHECK(bench.sentAtLimit().empty());
                (void)bench.apply();
                CHECK(bench.sendAll().empty());
            }
        }
    }
}

SCENARIO("An edit made before the answer of the JX-10 is not forgotten", "[RQ-SYC-005][RQ-SYC-007][DEC-SYC-003]")
{
    GIVEN("a Patch just chosen, in the window or by the controller")
    {
        AskingBench bench;
        const bool isChosenHere = GENERATE(true, false);
        CAPTURE(isChosenHere);
        if (!isChosenHere)
        {
            bench.core.receiveController(bench.core.startController(), programChange(patchA3));
            (void)bench.apply();
            REQUIRE(bench.startSending() == Messages{programChange(patchA3)});
            bench.endSending();
        }
        WHEN("a value is edited and sent, then the answer arrives whole")
        {
            bench.userSets(cutoffA, editedValue);
            REQUIRE(bench.core.next(bench.now).messages == Messages{ipr(cutoffA, editedValue)});
            bench.endSending();
            bench.load(patchA3);
            THEN("the next choice would lose it")
            {
                CHECK(bench.losses() == Flags{true, true, false});
            }
        }
        WHEN("a value is edited and sent, then the answer is cut")
        {
            bench.userSets(cutoffA, editedValue);
            REQUIRE(bench.core.next(bench.now).messages == Messages{ipr(cutoffA, editedValue)});
            bench.endSending();
            bench.receiveCutAnswer(patchA3);
            THEN("the Patch is not asked again")
            {
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("a Tone is chosen, then the answer is cut")
        {
            REQUIRE_FALSE(bench.core.chooseTone(Target::toneA, tone18).empty());
            REQUIRE(bench.core.next(bench.now).messages == Messages{ipr(upperTone, tone18)});
            bench.endSending();
            bench.receiveCutAnswer(patchA3);
            THEN("the Patch is not asked again")
            {
                CHECK(bench.sendAll().empty());
            }
        }
    }
}

SCENARIO("A name entered does not stay over that of the next Patch", "[RQ-SYC-004][RQ-MID-007]")
{
    GIVEN("a name given to Tone A")
    {
        LoadedBench bench;
        const auto characters = bench.core.setName(Target::toneA, "NEW NAME").front().numbers;
        const auto isReceivedName = [&bench](int number) { return bench.core.value({Target::toneA, number}) == soundValue; };
        REQUIRE(std::ranges::none_of(characters, isReceivedName));
        WHEN("it is sent, then another Patch is chosen on the panel")
        {
            REQUIRE(bench.sendAll().size() == characters.size());
            bench.load(patchA3);
            THEN("the name received replaces it")
            {
                CHECK(std::ranges::all_of(characters, isReceivedName));
            }
        }
        WHEN("another Patch is chosen in the window before it is sent")
        {
            REQUIRE_FALSE(bench.core.choosePatch(patchA3).empty());
            CHECK(bench.sendAll() == Messages{programChange(patchA3)});
            bench.load(patchA3);
            THEN("the name received replaces it")
            {
                CHECK(std::ranges::all_of(characters, isReceivedName));
            }
        }
    }
}

SCENARIO("A choice of the controller without an output does not keep later edits", "[RQ-SYC-005]")
{
    GIVEN("a Patch chosen by the controller while no output is open, then an edit")
    {
        LoadedBench bench;
        bench.core.stopOutput();
        bench.core.receiveController(bench.core.startController(), programChange(patchA3));
        (void)bench.apply();
        bench.userSets(cutoffA, editedValue);
        WHEN("a whole Patch is received")
        {
            bench.load(patchA3);
            THEN("nothing would be lost")
            {
                CHECK(bench.losses() == Flags{false, false, false});
            }
        }
    }
}

SCENARIO("A Patch is not asked again after another action", "[RQ-SYC-007]")
{
    GIVEN("a Patch chosen in the window, whose answer is cut")
    {
        AskingBench bench;
        bench.receiveCutAnswer(patchA3);
        const auto isAskedAgain = [&]
        {
            const auto messages = bench.sendAll();
            return std::ranges::find(messages, programChange(patchA3)) != messages.end();
        };
        WHEN("a parameter is edited in the window")
        {
            bench.userSets(cutoffA, editedValue);
            THEN("it is not sent again")
            {
                CHECK_FALSE(isAskedAgain());
            }
        }
        WHEN("a parameter is edited on the panel")
        {
            bench.receive(ipr(cutoffA, editedValue));
            (void)bench.apply();
            THEN("it is not sent again")
            {
                CHECK_FALSE(isAskedAgain());
            }
        }
        WHEN("a Tone is chosen")
        {
            REQUIRE_FALSE(bench.core.chooseTone(Target::toneA, tone18).empty());
            THEN("it is not sent again")
            {
                CHECK_FALSE(isAskedAgain());
            }
        }
        WHEN("another Patch is chosen in the window, with a cut answer too")
        {
            bench.choose(patchA3 + 1);
            bench.receiveCutAnswer(patchA3 + 1);
            THEN("only the last one is sent again")
            {
                CHECK(bench.sendAll() == Messages{programChange(patchA3 + 1)});
            }
        }
        WHEN("another Patch is chosen on the panel, with a cut answer too")
        {
            bench.receiveCutAnswer(patchA3 + 1);
            THEN("nothing leaves")
            {
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("another Patch is chosen by the controller, with a cut answer too")
        {
            const auto controller = bench.core.startController();
            bench.core.receiveController(controller, programChange(patchA3 + 1));
            (void)bench.apply();
            REQUIRE(bench.startSending() == Messages{programChange(patchA3 + 1)});
            bench.endSending();
            bench.receiveCutAnswer(patchA3 + 1);
            THEN("nothing leaves")
            {
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("the whole sound is sent")
        {
            REQUIRE(bench.core.sendSound().has_value());
            THEN("it is not sent again")
            {
                CHECK_FALSE(isAskedAgain());
            }
        }
        WHEN("the output is closed, then opened")
        {
            bench.core.stopOutput();
            bench.core.startOutput();
            THEN("nothing leaves")
            {
                CHECK(bench.sendAll().empty());
            }
        }
    }
}
