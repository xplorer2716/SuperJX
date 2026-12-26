// SPDX-License-Identifier: AGPL-3.0-or-later
#include "CoreBench.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::tests;

namespace
{

using Messages = std::vector<midi::Bytes>;

constexpr ParameterId cutoffB{Target::toneB, cutoffA.number};
constexpr ParameterId keyModeExtension{Target::patch, 0x33};
constexpr ParameterId bendRangeExtension{Target::patch, 0x34};

/// Core with an open output and an open controller input (RQ-STA-001).
struct ControllerBench : OpenBench
{
    std::uint64_t controllerOpening = core.startController();

    /// Receives messages on the controller input, applies them, and gives the notifications (RQ-STA-020, RQ-STA-021).
    std::vector<SoundChange> control(const Messages& messages)
    {
        for (const auto& message : messages)
            core.receiveController(controllerOpening, message);
        return apply();
    }
};

} // namespace

SCENARIO("The SysEx parameter messages of a controller change the sound", "[RQ-STA-020][DEC-STA-010]")
{
    GIVEN("an open output and a controller input")
    {
        ControllerBench bench;
        WHEN("an IPR message sets \"LPF Cutoff\" of Tone A to 64")
        {
            const auto changes = bench.control({ipr(cutoffA, 64)});
            THEN("it changes, it is told, and one IPR message leaves")
            {
                CHECK(changes == std::vector<SoundChange>{{Target::toneA, Origin::controller, {cutoffA.number}}});
                CHECK(bench.core.value(cutoffA) == 64);
                CHECK(bench.sendAll() == Messages{ipr(cutoffA, 64)});
            }
        }
        WHEN("it arrives with the A+B link on")
        {
            bench.core.setLink(true);
            (void)bench.control({ipr(cutoffA, 64)});
            THEN("Tone B is unchanged and nothing is sent for it")
            {
                CHECK(bench.core.value(cutoffB) == startingCutoff);
                CHECK(bench.sendAll() == Messages{ipr(cutoffA, 64)});
            }
        }
        WHEN("it arrives with NRPN chosen, then a Patch parameter")
        {
            (void)bench.core.chooseTransport(Transport::nrpn);
            (void)bench.control({ipr(cutoffA, 64), ipr(portamentoTime, 65)});
            THEN("the first one leaves as NRPN, and the other one is kept only")
            {
                CHECK(bench.sendAll() == Messages{{0xB0, 99, 0}, {0xB0, 98, 23}, {0xB0, 6, 64}});
                CHECK(bench.core.value(portamentoTime) == 65);
            }
        }
        WHEN("a note, then an IPR message arrive")
        {
            (void)bench.control({{0x90, 60, 100}, ipr(cutoffA, 64)});
            THEN("both leave")
            {
                CHECK(bench.sendAll() == Messages{{0x90, 60, 100}, ipr(cutoffA, 64)});
            }
        }
        WHEN("a whole Tone arrives")
        {
            const auto changes = bench.control({apr(Target::toneA, 5)});
            THEN("it has these values, still unconfirmed, and is sent whole, once")
            {
                REQUIRE(changes.size() == 1);
                CHECK(changes.front().origin == Origin::controller);
                CHECK(changes.front().numbers == numbersUpTo(static_cast<int>(toneSize) - 1));
                CHECK(bench.core.value(cutoffA) == 5);
                CHECK(bench.core.isUnconfirmed(Target::toneA));
                CHECK(bench.sendAll() == Messages{apr(Target::toneA, 5)});
            }
        }
        WHEN("a Patch of 51 bytes arrives, whose two last values are known or not")
        {
            const bool isKnown = GENERATE(true, false);
            if (isKnown)
            {
                bench.receive(apr(Target::patch, 3));
                (void)bench.apply();
            }
            else
            {
                bench.receive(documentedPatchApr(3));
                (void)bench.apply();
                REQUIRE_FALSE(bench.core.value(keyModeExtension));
            }
            (void)bench.control({documentedPatchApr(5)});
            THEN("they are kept, or become 0, and the Patch is sent whole")
            {
                CHECK(bench.core.value(portamentoTime) == 5);
                CHECK(bench.core.value(keyModeExtension) == (isKnown ? 3 : 0));
                CHECK(bench.core.value(bendRangeExtension) == (isKnown ? 3 : 0));
                const auto sent = bench.sendAll();
                REQUIRE(sent.size() == 1);
                CHECK(sent.front().size() == apr(Target::patch, 0).size());
            }
        }
        WHEN("another control channel, a program number, a bulk dump or an unknown message arrives")
        {
            const auto bulk = jx10::encode(jx10::BulkToneMessage{0, jx10::Memory::internal, 1, jx10::Bytes(toneSize, 5)});
            const auto changes = bench.control({ipr(cutoffA, 64, 1), apr(Target::toneA, 5, 1), pgr(Target::toneA, 4), bulk, {0xF0, 0x7E, 1, 0xF7}});
            THEN("nothing leaves and nothing changes")
            {
                CHECK(changes.empty());
                CHECK(bench.sendAll().empty());
                CHECK(bench.core.value(cutoffA) == startingCutoff);
                CHECK(bench.core.program(Target::toneA) == std::nullopt);
            }
        }
        WHEN("an IPR message has a number that the sound does not have, alone or before another one")
        {
            const auto target = GENERATE(Target::toneA, Target::patch);
            const int number = GENERATE(0x60, 0x7F);
            const ParameterId known{target, 0x16};
            const auto mixed = jx10::encode(jx10::ParameterMessage{addressOf(target, 0), {{number, 5}, {known.number, 6}}});
            const auto alone = bench.control({ipr({target, number}, 5)});
            const auto together = bench.control({mixed});
            THEN("this number is ignored, and the other one is taken")
            {
                CHECK(alone.empty());
                CHECK(together == std::vector<SoundChange>{{target, Origin::controller, {known.number}}});
                CHECK(bench.sendAll() == Messages{ipr(known, 6)});
            }
        }
        WHEN("a change waits for the message thread when a program change arrives, and another one follows")
        {
            (void)bench.control({ipr(cutoffA, 64), {0xC0, 12}, ipr(resonanceB, 9)});
            THEN("the first one belongs to the earlier Patch, and is dropped")
            {
                CHECK(bench.core.value(cutoffA) == startingCutoff);
                CHECK(bench.sendAll() == Messages{{0xC0, 12}, ipr(resonanceB, 9)});
            }
        }
    }
    GIVEN("no open output")
    {
        Bench bench;
        const auto opening = bench.core.startController();
        bench.core.receiveController(opening, ipr(cutoffA, 64));
        (void)bench.apply();
        THEN("the change is kept all the same")
        {
            CHECK(bench.core.value(cutoffA) == 64);
        }
    }
}

SCENARIO("The NRPN messages of a controller change the sound", "[RQ-STA-021][RQ-STA-005][DEC-STA-009]")
{
    GIVEN("a controller input, control channel 5 and playing channel 3")
    {
        ControllerBench bench;
        REQUIRE(bench.core.chooseChannel(5));
        REQUIRE(bench.core.choosePlayingChannel(3));
        WHEN("\"LPF Cutoff\" arrives on channel 1, with NRPN chosen")
        {
            (void)bench.core.chooseTransport(Transport::nrpn);
            const int tone = GENERATE(0, 1);
            const auto changes = bench.control({{0xB0, 99, static_cast<std::uint8_t>(tone)}, {0xB0, 98, 23}, {0xB0, 6, 64}});
            THEN("this Tone changes, and one NRPN message leaves on the control channel")
            {
                CHECK(changes.size() == 1);
                CHECK(bench.core.value(tone == 0 ? cutoffA : cutoffB) == 64);
                CHECK(bench.core.value(tone == 0 ? cutoffB : cutoffA) == startingCutoff);
                CHECK(bench.sendAll() == Messages{{0xB4, 99, static_cast<std::uint8_t>(tone)}, {0xB4, 98, 23}, {0xB4, 6, 64}});
            }
        }
        WHEN("it arrives for both Tones with SysEx chosen, then a value alone")
        {
            (void)bench.control({{0xB0, 99, 2}, {0xB0, 98, 23}, {0xB0, 6, 64}});
            const auto first = bench.sendAll();
            (void)bench.control({{0xB0, 6, 65}});
            THEN("both change each time, by SysEx")
            {
                CHECK(first == Messages{ipr(cutoffA, 64, 4), ipr(cutoffB, 64, 4)});
                CHECK(bench.sendAll() == Messages{ipr(cutoffA, 65, 4), ipr(cutoffB, 65, 4)});
            }
        }
        WHEN("the bend range arrives by RPN, then its value again")
        {
            const auto changes = bench.control({{0xB0, 101, 0}, {0xB0, 100, 0}, {0xB0, 6, 2}, {0xB0, 6, 12}});
            const auto first = bench.startSending();
            bench.endSending();
            THEN("the number leaves with each value, in one answer, on the playing channel")
            {
                CHECK(changes.empty());
                CHECK(first == Messages{{0xB2, 101, 0}, {0xB2, 100, 0}, {0xB2, 6, 2}});
                CHECK(bench.sendAll() == Messages{{0xB2, 101, 0}, {0xB2, 100, 0}, {0xB2, 6, 12}});
            }
        }
        WHEN("a value arrives without any number since the input was opened")
        {
            (void)bench.control({{0xB0, 99, 0}, {0xB0, 98, 23}});
            bench.core.stopController();
            bench.controllerOpening = bench.core.startController();
            (void)bench.control({{0xB0, 6, 64}});
            THEN("nothing leaves")
            {
                CHECK(bench.sendAll().empty());
                CHECK(bench.core.value(cutoffA) == startingCutoff);
            }
        }
    }
}
