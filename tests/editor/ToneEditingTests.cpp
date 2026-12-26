// SPDX-License-Identifier: AGPL-3.0-or-later
#include "CoreBench.hpp"
#include "SoundMessages.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <optional>
#include <string_view>
#include <variant>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::tests;

namespace
{

using Messages = std::vector<midi::Bytes>;

constexpr ParameterId cutoffB{Target::toneB, cutoffA.number};
constexpr int lastToneNumber = static_cast<int>(toneSize) - 1;

/// Core whose output is open and whose Tones are different: 1 in Tone A, 2 in Tone B (RQ-TON-002).
struct TwoTones : OpenBench
{
    /// Receives both Tones (RQ-TON-002).
    TwoTones()
    {
        receive(apr(Target::toneA, 1));
        receive(apr(Target::toneB, 2));
        REQUIRE(apply().size() == 2);
    }

    /// Tells whether a whole Tone has this value everywhere (RQ-TON-002).
    [[nodiscard]] bool isFilledWith(Target tone, int value) const
    {
        for (const int number : numbersUpTo(lastToneNumber))
            if (core.value({tone, number}) != value)
                return false;
        return true;
    }
};

/// The 10 characters of a Tone name, as messages (RQ-TON-004).
Messages nameMessages(Target tone, std::string_view name)
{
    Messages messages;
    for (int number = 0; const char character : name)
        messages.push_back(ipr({tone, number++}, character));
    return messages;
}

} // namespace

SCENARIO("A Tone is copied to the other one", "[RQ-TON-002][RQ-MID-006][DEC-MID-003]")
{
    GIVEN("two different Tones")
    {
        TwoTones bench;
        const auto source = GENERATE(Target::toneA, Target::toneB);
        const auto target = otherTone(source);
        const int copied = source == Target::toneA ? 1 : 2;

        WHEN("one is copied")
        {
            const auto changes = bench.core.copyTone(source);
            THEN("both are equal, the source is unchanged, and one APR message leaves for the other one")
            {
                CHECK(changes == std::vector{SoundChange{target, Origin::user, numbersUpTo(lastToneNumber)}});
                CHECK(bench.isFilledWith(source, copied));
                CHECK(bench.isFilledWith(target, copied));
                CHECK(bench.sendAll() == Messages{apr(target, copied)});
            }
        }
        WHEN("it is copied while changes wait for both Tones")
        {
            bench.userSets({target, cutoffA.number}, 50);
            bench.userSets({target, nameA.number}, 65);
            bench.userSets({source, resonanceA.number}, copied);
            REQUIRE_FALSE(bench.core.copyTone(source).empty());
            THEN("only the APR message leaves for the copy, and the change of the source is not lost")
            {
                CHECK(bench.sendAll() == Messages{ipr({source, resonanceA.number}, copied), apr(target, copied)});
            }
        }
        WHEN("it is copied twice before the sending")
        {
            REQUIRE_FALSE(bench.core.copyTone(source).empty());
            REQUIRE_FALSE(bench.core.copyTone(source).empty());
            THEN("one message leaves")
            {
                CHECK(bench.sendAll() == Messages{apr(target, copied)});
            }
        }
    }
    GIVEN("the Patch")
    {
        OpenBench bench;
        THEN("it cannot be copied")
        {
            CHECK(bench.core.copyTone(Target::patch).empty());
            CHECK(bench.sendAll().empty());
        }
    }
}

SCENARIO("The last value sent after a copy is the current one", "[RQ-TON-002][RQ-MID-006][RQ-MID-007][DEC-MID-003][DEC-MID-007]")
{
    GIVEN("a copy of Tone A to Tone B")
    {
        TwoTones bench;
        REQUIRE_FALSE(bench.core.copyTone(Target::toneA).empty());

        WHEN("the Resonance of B changes while the copy waits")
        {
            bench.userSets(resonanceB, 80);
            const auto messages = bench.sendAll();
            THEN("one APR message leaves, with the new value")
            {
                REQUIRE(messages.size() == 1);
                const auto sound = std::get<jx10::SoundMessage>(std::get<jx10::Message>(jx10::decode(messages.front())));
                CHECK(sound.address == addressOf(Target::toneB, 0));
                CHECK(sound.valueOf(resonanceB.number) == 80);
                CHECK(sound.valueOf(cutoffB.number) == 1);
            }
        }
        WHEN("the Resonance of B changes while the copy is being sent")
        {
            const auto copy = bench.startSending();
            bench.userSets(resonanceB, 80);
            bench.endSending();
            THEN("its message follows")
            {
                CHECK(copy == Messages{apr(Target::toneB, 1)});
                CHECK(bench.sendAll() == Messages{ipr(resonanceB, 80)});
            }
        }
        WHEN("a value of B is received before, during and after the sending of the copy")
        {
            bench.receive(ipr(resonanceB, 90));
            const auto whileWaiting = bench.apply();
            REQUIRE(bench.startSending().size() == 1);
            bench.receive(ipr(resonanceB, 91));
            const auto whileSending = bench.apply();
            bench.receive(ipr(resonanceB, 92));
            bench.endSending();
            const auto receivedBeforeTheEnd = bench.apply();
            bench.receive(ipr(resonanceB, 93));
            const auto after = bench.apply();
            THEN("only the last one is applied")
            {
                CHECK(whileWaiting.empty());
                CHECK(whileSending.empty());
                CHECK(receivedBeforeTheEnd.empty());
                CHECK(after.size() == 1);
                CHECK(bench.core.value(resonanceB) == 93);
            }
        }
        WHEN("NRPN and another channel are chosen while the copy waits") // RQ-MID-004
        {
            const bool isDropped = bench.core.chooseTransport(Transport::nrpn);
            REQUIRE(bench.core.chooseChannel(3));
            THEN("it does not leave, which is told, and is kept")
            {
                CHECK(isDropped);
                CHECK(bench.sendAll().empty());
                CHECK(bench.isFilledWith(Target::toneB, 1));
            }
        }
        WHEN("the output stops, then starts again")
        {
            bench.core.stopOutput();
            bench.core.startOutput();
            THEN("nothing leaves and the copy is kept")
            {
                CHECK(bench.sendAll().empty());
                CHECK(bench.isFilledWith(Target::toneB, 1));
            }
        }
    }
}

SCENARIO("A copy is kept when it cannot be sent", "[RQ-TON-002][RQ-MID-004][RQ-MID-009][DEC-MID-005]")
{
    GIVEN("NRPN chosen, and a change of Tone B that waits")
    {
        TwoTones bench;
        (void)bench.core.chooseTransport(Transport::nrpn);
        bench.userSets(cutoffB, 50);

        WHEN("Tone A is copied to Tone B")
        {
            REQUIRE_FALSE(bench.core.copyTone(Target::toneA).empty());
            THEN("the copy is kept, its sending is unavailable, and what waited leaves with the current value")
            {
                CHECK(bench.isFilledWith(Target::toneB, 1));
                CHECK(bench.core.wholeUnavailability() == Unavailability::wholeByNrpn);
                CHECK(bench.sendAll() == Messages{{0xB0, 99, 1}, {0xB0, 98, 23}, {0xB0, 6, 1}});
            }
        }
    }
    GIVEN("SysEx chosen and no output")
    {
        Bench bench;
        bench.userSets(cutoffA, 50);
        WHEN("Tone A is copied, then an output starts")
        {
            REQUIRE_FALSE(bench.core.copyTone(Target::toneA).empty());
            bench.core.startOutput();
            THEN("the copy is kept and nothing leaves")
            {
                CHECK(bench.core.value(cutoffB) == 50);
                CHECK(bench.core.wholeUnavailability() == std::nullopt);
                CHECK(bench.sendAll().empty());
            }
        }
    }
}

SCENARIO("The link gives the same value to both Tones", "[RQ-TON-003][RQ-MID-003][RQ-MID-008][DEC-MID-003][DEC-MID-004]")
{
    GIVEN("two different Tones and the link on")
    {
        TwoTones bench;
        const bool wasLinked = bench.core.isLinked();
        bench.core.setLink(true);

        THEN("it was off at first, and turning it on changes and sends nothing")
        {
            CHECK_FALSE(wasLinked);
            CHECK(bench.core.isLinked());
            CHECK(bench.isFilledWith(Target::toneA, 1));
            CHECK(bench.isFilledWith(Target::toneB, 2));
            CHECK(bench.sendAll().empty());
        }
        WHEN("the Resonance of one Tone changes with SysEx")
        {
            const auto changed = GENERATE(resonanceA, resonanceB);
            const ParameterId twin{otherTone(changed.target), changed.number};
            const auto changes = bench.core.change(changed, 80, Origin::user);
            THEN("both are 80, both are told, and one message leaves for each group")
            {
                CHECK(changes == std::vector{SoundChange{changed.target, Origin::user, {changed.number}},
                                             SoundChange{twin.target, Origin::user, {twin.number}}});
                CHECK(bench.core.value(resonanceA) == 80);
                CHECK(bench.core.value(resonanceB) == 80);
                CHECK(bench.sendAll() == Messages{ipr(changed, 80), ipr(twin, 80)});
            }
        }
        WHEN("the Resonance of one Tone changes twice with NRPN")
        {
            (void)bench.core.chooseTransport(Transport::nrpn);
            const auto changed = GENERATE(resonanceA, resonanceB);
            bench.userSets(changed, 70);
            bench.userSets(changed, 80);
            THEN("one change leaves, with the number 280")
            {
                CHECK(bench.sendAll() == Messages{{0xB0, 99, 2}, {0xB0, 98, 24}, {0xB0, 6, 80}});
            }
            AND_WHEN("a value of each Tone was received before the end of this sending")
            {
                REQUIRE(bench.startSending().size() == 3);
                bench.receive(ipr(resonanceA, 5));
                bench.receive(ipr(resonanceB, 5));
                const auto whileSending = bench.apply();
                bench.receive(ipr(resonanceA, 6));
                bench.receive(ipr(resonanceB, 6));
                bench.endSending();
                THEN("both are ignored, since the sent one reaches the synthesizer last")
                {
                    CHECK(whileSending.empty());
                    CHECK(bench.apply().empty());
                    CHECK(bench.core.value(resonanceA) == 80);
                    CHECK(bench.core.value(resonanceB) == 80);
                }
            }
        }
        WHEN("the values that wait for both Tones become different with NRPN")
        {
            (void)bench.core.chooseTransport(Transport::nrpn);
            bench.userSets(resonanceA, 80);
            REQUIRE(bench.changes(resonanceB, 81, Origin::host));
            THEN("each one leaves for its own Tone")
            {
                CHECK(bench.sendAll()
                      == Messages{{0xB0, 99, 0}, {0xB0, 98, 24}, {0xB0, 6, 80}, {0xB0, 99, 1}, {0xB0, 98, 24}, {0xB0, 6, 81}});
            }
        }
        WHEN("the Resonance of A is received, or set by the host or a project")
        {
            const auto origin = GENERATE(Origin::synth, Origin::host, Origin::project);
            if (origin == Origin::synth)
            {
                bench.receive(ipr(resonanceA, 80));
                REQUIRE(bench.apply().size() == 1);
            }
            else
                REQUIRE(bench.core.change(resonanceA, 80, origin).size() == 1);
            THEN("that of B is unchanged, and only the host value is sent, to A")
            {
                CHECK(bench.core.value(resonanceA) == 80);
                CHECK(bench.core.value(resonanceB) == 2);
                CHECK(bench.sendAll() == (origin == Origin::host ? Messages{ipr(resonanceA, 80)} : Messages{}));
            }
        }
        WHEN("a Patch parameter, a Tone name, an undescribed byte or a refused value is given")
        {
            constexpr ParameterId undescribed{Target::toneA, 0x17};
            const auto patchChanges = bench.core.change(portamentoTime, 64, Origin::user);
            const auto nameChanges = bench.core.setName(Target::toneA, "PAD");
            const auto byteChanges = bench.core.change(undescribed, 5, Origin::user);
            const auto refused = bench.core.change(resonanceA, 128, Origin::user);
            THEN("the link has no effect")
            {
                CHECK(patchChanges.size() == 1);
                CHECK(nameChanges.size() == 1);
                CHECK(byteChanges.size() == 1);
                CHECK(refused.empty());
                CHECK(bench.isFilledWith(Target::toneB, 2));
            }
        }
        WHEN("the link is turned off, then the Resonance of A changes")
        {
            bench.core.setLink(false);
            bench.userSets(resonanceA, 80);
            THEN("only A changes")
            {
                CHECK(bench.core.value(resonanceB) == 2);
                CHECK(bench.sendAll() == Messages{ipr(resonanceA, 80)});
            }
        }
        WHEN("the Resonance of A changes while a copy to B waits")
        {
            REQUIRE_FALSE(bench.core.copyTone(Target::toneA).empty());
            bench.userSets(resonanceA, 80);
            const auto messages = bench.sendAll();
            THEN("the APR message holds the value of B, and only A has its own message")
            {
                REQUIRE(messages.size() == 2);
                const auto sound = std::get<jx10::SoundMessage>(std::get<jx10::Message>(jx10::decode(messages.front())));
                CHECK(sound.valueOf(resonanceB.number) == 80);
                CHECK(messages.back() == ipr(resonanceA, 80));
            }
        }
    }
    GIVEN("the link off and the same value waiting for both Tones with NRPN")
    {
        TwoTones bench;
        (void)bench.core.chooseTransport(Transport::nrpn);
        bench.userSets(resonanceA, 80);
        bench.userSets(resonanceB, 80);
        THEN("two changes leave")
        {
            CHECK(bench.sendAll()
                  == Messages{{0xB0, 99, 0}, {0xB0, 98, 24}, {0xB0, 6, 80}, {0xB0, 99, 1}, {0xB0, 98, 24}, {0xB0, 6, 80}});
        }
    }
}

SCENARIO("A Tone is named", "[RQ-TON-004][RQ-MID-004][RQ-SYX-001]")
{
    GIVEN("two Tones and an open output")
    {
        TwoTones bench;

        WHEN("Tone B is named \"PAD\"")
        {
            const auto changes = bench.core.setName(Target::toneB, "PAD");
            THEN("its name is completed with seven spaces, told once and sent, and Tone A keeps its own")
            {
                CHECK(changes == std::vector{SoundChange{Target::toneB, Origin::user, numbersUpTo(9)}});
                CHECK(bench.sendAll() == nameMessages(Target::toneB, "PAD       "));
                CHECK(bench.core.value({Target::toneB, 0}) == 'P');
                CHECK(bench.core.value({Target::toneB, 9}) == ' ');
                CHECK(bench.core.value({Target::toneB, 10}) == 2);
                CHECK(bench.isFilledWith(Target::toneA, 1));
            }
        }
        WHEN("a name with \"\xC3\xA9\" or of 11 characters is given")
        {
            const auto* const name = GENERATE("\xC3\xA9", "ELEVEN CHAR");
            const auto changes = bench.core.setName(Target::toneA, name);
            THEN("it is refused, and the earlier name is kept")
            {
                CHECK(changes.empty());
                CHECK(bench.isFilledWith(Target::toneA, 1));
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("Tone A is named while NRPN is chosen")
        {
            (void)bench.core.chooseTransport(Transport::nrpn);
            REQUIRE_FALSE(bench.core.setName(Target::toneA, "PAD").empty());
            THEN("the name is kept and not sent")
            {
                CHECK(bench.core.value(nameA) == 'P');
                CHECK(bench.sendAll().empty());
            }
        }
    }
}

SCENARIO("A command of the user is not undone by an older received value", "[RQ-TON-002][RQ-TON-003][RQ-TON-004][RQ-MID-007][DEC-MID-007]")
{
    GIVEN("no output, and values of Tone B received but not yet applied")
    {
        constexpr ParameterId nameB{Target::toneB, nameA.number};
        Bench bench;
        bench.userSets(resonanceA, 60);
        bench.receive(ipr(resonanceB, 90));
        bench.receive(ipr(nameB, 'Z'));

        WHEN("Tone A is copied to Tone B, then they are applied")
        {
            REQUIRE_FALSE(bench.core.copyTone(Target::toneA).empty());
            THEN("the copy is kept")
            {
                CHECK(bench.apply().empty());
                CHECK(bench.core.value(resonanceB) == 60);
                CHECK(bench.core.value(nameB) == bench.core.value(nameA));
            }
        }
        WHEN("Tone B is named, then they are applied")
        {
            REQUIRE_FALSE(bench.core.setName(Target::toneB, "PAD").empty());
            THEN("the name is kept, and only the other value is applied")
            {
                CHECK(bench.apply().size() == 1);
                CHECK(bench.core.value(nameB) == 'P');
                CHECK(bench.core.value(resonanceB) == 90);
            }
        }
        WHEN("the linked Resonance of Tone A changes, then they are applied")
        {
            bench.core.setLink(true);
            bench.userSets(resonanceA, 70);
            THEN("the linked value is kept, and only the other one is applied")
            {
                CHECK(bench.apply().size() == 1);
                CHECK(bench.core.value(resonanceB) == 70);
                CHECK(bench.core.value(nameB) == 'Z');
            }
        }
    }
}
