// SPDX-License-Identifier: AGPL-3.0-or-later
#include "SoundMessages.hpp"
#include "editor/SessionCore.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::tests;
using superjx::midi::TimePoint;

namespace
{

using Messages = std::vector<midi::Bytes>;

constexpr ParameterId lastPatchNumberOfApr{Target::patch, 0x32};
constexpr ParameterId keyModeExtension{Target::patch, 0x33};
constexpr ParameterId bendRangeExtension{Target::patch, 0x34};

// First number that a Tone does not have
constexpr ParameterId outsideTone{Target::toneA, 0x3B};

constexpr TimePoint start{std::chrono::hours(1)};
// Longer than the pause after any message of these tests
constexpr std::chrono::seconds step{1};

/// One Tone of a bulk dump (RQ-SYX-006).
const midi::Bytes bulkTone =
    jx10::encode(jx10::BulkToneMessage{0, jx10::Memory::internal, 0, jx10::Bytes(toneSize, 80)});

/// Core with its message thread, its input and its sending thread played by the test (RQ-MID-012).
struct Bench
{
    int requests = 0;
    TimePoint now = start;
    SessionCore core{jx10::ParameterSet::vecoven3(), [this] { ++requests; }};
    std::uint64_t inputOpening = core.changeInput();

    /// Changes a value as the user does (RQ-TON-001).
    void userSets(ParameterId parameter, int value) { REQUIRE(core.change(parameter, value, Origin::user)); }

    /// Receives a message on the current input, without applying it (RQ-MID-007).
    void receive(const midi::Bytes& message) { core.receive(inputOpening, message); }

    /// Applies what was received, and gives the notifications (RQ-MID-007).
    std::vector<SoundChange> apply()
    {
        std::vector<SoundChange> changes;
        for (auto count = core.startDispatch(); count > 0; --count)
            for (auto& change : core.applyNext())
                changes.push_back(std::move(change));
        return changes;
    }

    /// Receives a whole sound whose bytes are all equal, which confirms it (RQ-MID-013).
    void confirmSound(int value)
    {
        for (const auto target : {Target::patch, Target::toneA, Target::toneB})
            receive(apr(target, value));
        REQUIRE(apply().size() == targetCount);
    }

    /// Takes the next messages, still being sent (RQ-MID-005).
    Messages startSending()
    {
        now += step;
        return core.next(now).messages;
    }

    /// Ends the current sending (RQ-MID-005).
    void endSending() { core.sent(now, now, 1); }

    /// Sends all that waits, and gives the messages (RQ-MID-005).
    Messages sendAll()
    {
        Messages all;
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
std::vector<int> numbersUpTo(int last)
{
    std::vector<int> numbers(static_cast<std::size_t>(last) + 1);
    std::iota(numbers.begin(), numbers.end(), 0);
    return numbers;
}

} // namespace

SCENARIO("Only the last value of a parameter changed many times is sent", "[RQ-MID-005][RQ-MID-006][DEC-MID-003]")
{
    GIVEN("\"LPF Cutoff\" of Tone A changed 100 times during one delay")
    {
        OpenBench bench;
        bench.userSets(cutoffA, 0);
        const auto first = bench.core.next(start).messages;
        bench.core.sent(start, start, first.front().size());
        for (int value = 1; value < 100; ++value)
            bench.userSets(cutoffA, value);

        WHEN("the queue is sent")
        {
            const auto early = bench.core.next(start + midi::defaultDelay);
            const auto rest = bench.sendAll();
            THEN("two messages leave, the second one after the pause and with the last value")
            {
                CHECK(first == Messages{ipr(cutoffA, 0)});
                CHECK(early.messages.empty());
                CHECK(early.askAgainAt.has_value());
                CHECK(rest == Messages{ipr(cutoffA, 99)});
            }
        }
        WHEN("the delay becomes longer")
        {
            constexpr std::chrono::minutes longDelay{1};
            bench.core.setDelay(longDelay);
            THEN("the second message waits for it")
            {
                CHECK(bench.startSending().empty());
                CHECK(bench.core.next(start + 2 * longDelay).messages == Messages{ipr(cutoffA, 99)});
            }
        }
    }
}

SCENARIO("A change of a Tone goes to this Tone only", "[RQ-TON-001][RQ-MID-008][DEC-MID-004]")
{
    GIVEN("both Tones with a known Resonance")
    {
        OpenBench bench;
        bench.receive(ipr(resonanceA, 10));
        bench.receive(ipr(resonanceB, 20));
        REQUIRE(bench.apply().size() == 2);

        WHEN("the Resonance of Tone B becomes 80")
        {
            const auto origin = GENERATE(Origin::user, Origin::host);
            REQUIRE(bench.core.change(resonanceB, 80, origin));
            THEN("Tone A is unchanged and one message for the group 02 is sent")
            {
                CHECK(bench.core.value(resonanceA) == 10);
                CHECK(bench.core.value(resonanceB) == 80);
                CHECK(bench.sendAll() == Messages{{0xF0, 0x41, 0x36, 0x00, 0x24, 0x20, 0x02, 0x23, 0x50, 0xF7}});
            }
        }
        WHEN("it becomes 80 with the origin of a project, which is not sent parameter by parameter")
        {
            REQUIRE(bench.core.change(resonanceB, 80, Origin::project));
            THEN("the value is kept and nothing is sent")
            {
                CHECK(bench.core.value(resonanceB) == 80);
                CHECK(bench.sendAll().empty());
            }
        }
    }
}

SCENARIO("A change with the origin of the synthesizer is refused", "[RQ-MID-008][DEC-MID-004][DEC-MID-006]")
{
    GIVEN("a value of the user, already sent")
    {
        OpenBench bench;
        bench.userSets(resonanceA, 60);
        REQUIRE(bench.sendAll().size() == 1);

        WHEN("this parameter and an unknown one are changed with the origin of the synthesizer")
        {
            const bool isKnownAccepted = bench.core.change(resonanceA, 90, Origin::synth);
            const bool isUnknownAccepted = bench.core.change(resonanceB, 90, Origin::synth);
            THEN("both are refused and nothing changes, since a received value comes by the input")
            {
                CHECK_FALSE(isKnownAccepted);
                CHECK_FALSE(isUnknownAccepted);
                CHECK(bench.core.value(resonanceA) == 60);
                CHECK(bench.core.value(resonanceB) == startingResonance);
                CHECK(bench.sendAll().empty());
            }
        }
    }
}

SCENARIO("A value that no message can hold is refused", "[RQ-MID-009][RQ-SYX-008]")
{
    GIVEN("an open output and a known value")
    {
        OpenBench bench;
        bench.receive(ipr(cutoffA, 10));
        REQUIRE(bench.apply().size() == 1);

        WHEN("a number or a value outside the sound is given")
        {
            THEN("it is refused, the value is kept and nothing is sent")
            {
                CHECK_FALSE(bench.core.change(cutoffA, -1, Origin::user));
                CHECK_FALSE(bench.core.change(cutoffA, 128, Origin::user));
                CHECK_FALSE(bench.core.change({Target::toneA, -1}, 0, Origin::user));
                CHECK_FALSE(bench.core.change(outsideTone, 0, Origin::user));
                CHECK_FALSE(bench.core.change({Target::patch, 0x35}, 0, Origin::user));
                CHECK(bench.core.value(outsideTone) == std::nullopt);
                CHECK(bench.core.value(cutoffA) == 10);
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("the first and the last numbers of a Tone and of the Patch are given")
        {
            bench.userSets({Target::toneB, 0x00}, 1);
            bench.userSets({Target::toneB, 0x3A}, 2);
            bench.userSets({Target::patch, 0x00}, 3);
            bench.userSets(bendRangeExtension, 127);
            THEN("they are sent")
            {
                CHECK(bench.sendAll().size() == 4);
            }
        }
    }
}

SCENARIO("The control channel goes from 1 to 16", "[RQ-MID-001]")
{
    GIVEN("a change that waits")
    {
        OpenBench bench;
        bench.userSets(cutoffA, 64);

        WHEN("a channel outside these limits is chosen")
        {
            const auto channel = GENERATE(lowestChannel - 1, highestChannel + 1);
            const bool isAccepted = bench.core.chooseChannel(channel);
            THEN("it is refused, and channel 1 is still used")
            {
                CHECK_FALSE(isAccepted);
                CHECK(bench.sendAll() == Messages{ipr(cutoffA, 64, 0)});
            }
        }
        WHEN("channel 16 is chosen")
        {
            REQUIRE(bench.core.chooseChannel(highestChannel));
            THEN("the messages carry it")
            {
                CHECK(bench.sendAll() == Messages{ipr(cutoffA, 64, 15)});
            }
        }
    }
}

SCENARIO("A waiting Tone change leaves with the new settings", "[RQ-MID-001][RQ-MID-002][RQ-MID-006][DEC-MID-003]")
{
    GIVEN("changes of Tone A that wait, one of which NRPN cannot carry")
    {
        OpenBench bench;
        bench.userSets(cutoffA, 64);
        bench.userSets(nameA, 'P');

        WHEN("NRPN is chosen")
        {
            bench.core.chooseTransport(Transport::nrpn);
            THEN("each one leaves once, by NRPN if it can and by SysEx otherwise")
            {
                CHECK(bench.sendAll() == Messages{{0xB0, 99, 0}, {0xB0, 98, 23}, {0xB0, 6, 64}, ipr(nameA, 'P')});
            }
        }
        WHEN("another channel is chosen")
        {
            REQUIRE(bench.core.chooseChannel(5));
            THEN("each one leaves once, on this channel")
            {
                CHECK(bench.sendAll() == Messages{ipr(cutoffA, 64, 4), ipr(nameA, 'P', 4)});
            }
        }
        WHEN("NRPN, another channel, then SysEx again are chosen")
        {
            bench.core.chooseTransport(Transport::nrpn);
            REQUIRE(bench.core.chooseChannel(5));
            bench.core.chooseTransport(Transport::sysEx);
            THEN("each one leaves once, by SysEx on the new channel")
            {
                CHECK(bench.sendAll() == Messages{ipr(cutoffA, 64, 4), ipr(nameA, 'P', 4)});
            }
        }
    }
}

SCENARIO("NRPN carries the changes of the Tones", "[RQ-MID-002][RQ-MID-003][RQ-TON-001][DEC-MID-005]")
{
    GIVEN("NRPN chosen")
    {
        OpenBench bench;
        bench.core.chooseTransport(Transport::nrpn);

        WHEN("\"LPF Cutoff\" becomes 64 in Tone A, then in Tone B")
        {
            bench.userSets(cutoffA, 64);
            bench.userSets({Target::toneB, cutoffA.number}, 64);
            const auto toneA = bench.startSending();
            bench.endSending();
            const auto toneB = bench.startSending();
            THEN("each change is one answer of three controllers, without SysEx")
            {
                CHECK(toneA == Messages{{0xB0, 99, 0}, {0xB0, 98, 23}, {0xB0, 6, 64}});
                CHECK(toneB == Messages{{0xB0, 99, 1}, {0xB0, 98, 23}, {0xB0, 6, 64}});
            }
        }
    }
}

SCENARIO("What NRPN cannot carry is reported, kept and not sent", "[RQ-MID-004][RQ-MID-002][DEC-MID-005]")
{
    GIVEN("NRPN chosen")
    {
        OpenBench bench;
        bench.core.chooseTransport(Transport::nrpn);

        WHEN("the availability of the parameters is asked")
        {
            THEN("\"Portamento time\" and the names are unavailable with the reason, and \"LPF Cutoff\" is available")
            {
                CHECK(bench.core.unavailability(portamentoTime) == Unavailability::patchByNrpn);
                CHECK(bench.core.unavailability(nameA) == Unavailability::noNrpnNumber);
                CHECK(bench.core.unavailability(cutoffA) == std::nullopt);
            }
        }
        WHEN("\"Portamento time\" and a character of a name change, then SysEx is chosen")
        {
            bench.userSets(portamentoTime, 64);
            bench.userSets(nameA, 'P');
            const auto withNrpn = bench.sendAll();
            bench.core.chooseTransport(Transport::sysEx);
            THEN("the values are kept, nothing is sent and both are available again")
            {
                CHECK(withNrpn.empty());
                CHECK(bench.sendAll().empty());
                CHECK(bench.core.value(portamentoTime) == 64);
                CHECK(bench.core.value(nameA) == 'P');
                CHECK(bench.core.unavailability(portamentoTime) == std::nullopt);
                CHECK(bench.core.unavailability(nameA) == std::nullopt);
            }
        }
    }
    GIVEN("a Patch change that waits when NRPN is chosen")
    {
        OpenBench bench;
        bench.userSets(portamentoTime, 64);
        bench.core.chooseTransport(Transport::nrpn);

        WHEN("the queue is sent")
        {
            THEN("it leaves as SysEx")
            {
                CHECK(bench.sendAll() == Messages{ipr(portamentoTime, 64)});
            }
        }
        WHEN("the parameter changes again before")
        {
            bench.userSets(portamentoTime, 65);
            THEN("it leaves once with the value it has then")
            {
                CHECK(bench.sendAll() == Messages{ipr(portamentoTime, 65)});
            }
        }
    }
    GIVEN("a number that the sound does not have")
    {
        THEN("it is unavailable with both transports")
        {
            Bench bench;
            const auto transport = GENERATE(Transport::sysEx, Transport::nrpn);
            bench.core.chooseTransport(transport);
            CHECK(bench.core.unavailability(outsideTone) == Unavailability::unknownNumber);
        }
    }
}

SCENARIO("Changes made without an output are kept and not sent", "[RQ-MID-009]")
{
    GIVEN("50 parameters changed without an output")
    {
        constexpr int firstNumber = 1;
        constexpr int changeCount = 50;
        Bench bench;
        for (int number = firstNumber; number < firstNumber + changeCount; ++number)
            bench.userSets({Target::toneB, number}, number);

        WHEN("an output is opened, then another parameter changes")
        {
            bench.core.startOutput();
            const auto old = bench.sendAll();
            bench.userSets(cutoffA, 64);
            THEN("the 50 values are kept, and only the new change is sent")
            {
                for (int number = firstNumber; number < firstNumber + changeCount; ++number)
                    CHECK(bench.core.value({Target::toneB, number}) == number);
                CHECK(old.empty());
                CHECK(bench.sendAll() == Messages{ipr(cutoffA, 64)});
            }
        }
    }
}

SCENARIO("The end of an output drops what waits", "[RQ-MID-001][RQ-MID-009]")
{
    GIVEN("two changes that wait, one of which is being sent")
    {
        OpenBench bench;
        bench.userSets(cutoffA, 1);
        bench.userSets(resonanceA, 2);
        REQUIRE(bench.startSending() == Messages{ipr(cutoffA, 1)});

        WHEN("the output stops during the sending, then another one starts")
        {
            bench.core.stopOutput();
            bench.userSets(resonanceB, 3);
            bench.endSending();
            bench.core.startOutput();
            THEN("nothing leaves and the values are kept")
            {
                CHECK(bench.sendAll().empty());
                CHECK(bench.core.value(cutoffA) == 1);
                CHECK(bench.core.value(resonanceA) == 2);
                CHECK(bench.core.value(resonanceB) == 3);
            }
        }
    }
}

SCENARIO("An IPR message changes only the parameters that it holds", "[RQ-MID-007][RQ-MID-008][RQ-TON-001][DEC-MID-006]")
{
    GIVEN("both Tones filled by APR messages")
    {
        OpenBench bench;
        bench.receive(apr(Target::toneA, 1));
        bench.receive(apr(Target::toneB, 2));
        REQUIRE(bench.apply().size() == 2);

        WHEN("an IPR message for the Resonance of Tone B is received")
        {
            bench.receive(ipr(resonanceB, 80));
            const auto before = bench.core.value(resonanceB);
            const auto changes = bench.apply();
            THEN("nothing changes before it is applied, then this parameter only, with one notification and nothing to send")
            {
                CHECK(before == 2);
                CHECK(changes == std::vector{SoundChange{Target::toneB, Origin::synth, {resonanceB.number}}});
                for (int number = 0; number < static_cast<int>(toneSize); ++number)
                {
                    CHECK(bench.core.value({Target::toneA, number}) == 1);
                    CHECK(bench.core.value({Target::toneB, number}) == (number == resonanceB.number ? 80 : 2));
                }
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("an IPR message with three pairs, one of which has an unknown number, is received")
        {
            const std::vector<jx10::ParameterChange> pairs{{outsideTone.number, 5}, {cutoffA.number, 6}, {resonanceA.number, 7}};
            bench.receive(jx10::encode(jx10::ParameterMessage{addressOf(Target::toneA, 0), pairs}));
            const auto changes = bench.apply();
            THEN("the other pairs are applied, with one notification")
            {
                CHECK(changes == std::vector{SoundChange{Target::toneA, Origin::synth, {cutoffA.number, resonanceA.number}}});
                CHECK(bench.core.value(cutoffA) == 6);
                CHECK(bench.core.value(resonanceA) == 7);
                CHECK(bench.core.value(outsideTone) == std::nullopt);
            }
        }
    }
}

SCENARIO("An APR message replaces a whole Tone", "[RQ-MID-007][RQ-MID-008][DEC-MID-004]")
{
    GIVEN("an open output")
    {
        OpenBench bench;

        WHEN("an APR message for Tone A is received")
        {
            bench.receive(apr(Target::toneA, 42));
            const auto changes = bench.apply();
            THEN("its 59 values are known, one notification is given and nothing is sent")
            {
                CHECK(changes == std::vector{SoundChange{Target::toneA, Origin::synth, numbersUpTo(0x3A)}});
                for (int number = 0; number < static_cast<int>(toneSize); ++number)
                    CHECK(bench.core.value({Target::toneA, number}) == 42);
                CHECK(bench.core.value(resonanceB) == startingResonance);
                CHECK(bench.sendAll().empty());
            }
        }
    }
}

SCENARIO("A received message that is not for the session changes nothing", "[RQ-MID-007][RQ-MID-008][RQ-SYX-008]")
{
    GIVEN("Tone A filled by an APR message, on channel 1")
    {
        OpenBench bench;
        bench.receive(apr(Target::toneA, 1));
        REQUIRE(bench.apply().size() == 1);
        bench.requests = 0;

        WHEN("messages for another control channel are received")
        {
            constexpr int otherChannel = 1;
            bench.receive(ipr(cutoffA, 80, otherChannel));
            bench.receive(apr(Target::toneA, 80, otherChannel));
            bench.receive(pgr(Target::toneA, 80, otherChannel));
            const auto changes = bench.apply();
            THEN("nothing changes and nothing is told")
            {
                CHECK(changes.empty());
                CHECK(bench.core.value(cutoffA) == 1);
                CHECK(bench.core.program(Target::toneA) == std::nullopt);
                CHECK_FALSE(bench.core.isUnconfirmed(Target::toneA));
            }
        }
        WHEN("an unknown number and a cut message are received")
        {
            bench.receive(ipr(outsideTone, 80));
            auto cut = apr(Target::toneA, 80);
            cut.erase(cut.end() - 2);
            bench.receive(cut);
            const auto changes = bench.apply();
            THEN("nothing changes and nothing is told")
            {
                CHECK(changes.empty());
                CHECK(bench.core.value(cutoffA) == 1);
            }
        }
        WHEN("an active sensing, a note, a controller, an empty and a malformed message, and a bulk dump are received")
        {
            for (const auto& message : Messages{{0xFE}, {0x90, 60, 100}, {0xB0, 6, 80}, {}, {0xF0, 0x41, 0xF7}, bulkTone})
                bench.receive(message);
            THEN("the message thread is not even asked for")
            {
                CHECK(bench.requests == 0);
                CHECK(bench.core.startDispatch() == 0);
            }
        }
        WHEN("the control channel becomes the one of the messages")
        {
            REQUIRE(bench.core.chooseChannel(2));
            bench.receive(ipr(cutoffA, 80, 1));
            THEN("they are applied")
            {
                CHECK(bench.apply().size() == 1);
                CHECK(bench.core.value(cutoffA) == 80);
            }
        }
    }
}

SCENARIO("A program change of a Tone leaves its values unconfirmed", "[RQ-MID-013][RQ-MID-007]")
{
    GIVEN("a known sound that is confirmed")
    {
        OpenBench bench;
        const auto target = GENERATE(Target::toneA, Target::toneB);
        const auto other = target == Target::toneA ? Target::toneB : Target::toneA;
        const ParameterId parameter{target, cutoffA.number};
        bench.confirmSound(1);
        REQUIRE_FALSE(bench.core.isUnconfirmed(target));

        WHEN("a PGR message is received alone")
        {
            bench.receive(pgr(target, 12));
            const auto changes = bench.apply();
            THEN("the number is known, the values are kept and unconfirmed for this Tone, with one notification")
            {
                CHECK(changes == std::vector{SoundChange{target, Origin::synth, {}}});
                CHECK(bench.core.program(target) == 12);
                CHECK(bench.core.value(parameter) == 1);
                CHECK(bench.core.isUnconfirmed(target));
                CHECK_FALSE(bench.core.isUnconfirmed(other));
                CHECK_FALSE(bench.core.isUnconfirmed(Target::patch));
                CHECK(bench.sendAll().empty());
            }
            AND_WHEN("other messages arrive, then its APR message")
            {
                bench.receive(ipr(parameter, 2));
                bench.receive(apr(other, 3));
                REQUIRE(bench.apply().size() == 2);
                const bool isStillUnconfirmed = bench.core.isUnconfirmed(target);
                bench.receive(apr(target, 4));
                REQUIRE(bench.apply().size() == 1);
                THEN("only the APR message confirms the values")
                {
                    CHECK(isStillUnconfirmed);
                    CHECK_FALSE(bench.core.isUnconfirmed(target));
                    CHECK(bench.core.value(parameter) == 4);
                    CHECK(bench.core.program(target) == 12);
                }
            }
        }
    }
}

SCENARIO("A program change of a Patch leaves the whole sound unconfirmed", "[RQ-MID-013][RQ-MID-007]")
{
    GIVEN("a known sound")
    {
        const std::vector targets{Target::patch, Target::toneA, Target::toneB};
        OpenBench bench;
        bench.confirmSound(1);

        WHEN("a PGR message for the Patch is received")
        {
            bench.receive(pgr(Target::patch, 12));
            const auto changes = bench.apply();
            THEN("the three targets are unconfirmed, each one told once, and only the number of the Patch is known")
            {
                CHECK(changes == std::vector{SoundChange{Target::patch, Origin::synth, {}},
                                             SoundChange{Target::toneA, Origin::synth, {}},
                                             SoundChange{Target::toneB, Origin::synth, {}}});
                for (const auto target : targets)
                {
                    CHECK(bench.core.isUnconfirmed(target));
                    CHECK(bench.core.value({target, cutoffA.number}) == 1);
                }
                CHECK(bench.core.program(Target::patch) == 12);
                CHECK(bench.core.program(Target::toneA) == std::nullopt);
                CHECK(bench.core.program(Target::toneB) == std::nullopt);
                CHECK(bench.sendAll().empty());
            }
            AND_WHEN("one of the three APR messages arrives")
            {
                const auto confirmed = GENERATE(Target::patch, Target::toneA, Target::toneB);
                bench.receive(apr(confirmed, 2));
                REQUIRE(bench.apply().size() == 1);
                THEN("it confirms its own target only")
                {
                    for (const auto target : targets)
                        CHECK(bench.core.isUnconfirmed(target) == (target != confirmed));
                }
            }
        }
    }
}

SCENARIO("The Patch values outside the APR message become unknown", "[RQ-MID-007][RQ-SYX-004][DEC-MID-007]")
{
    GIVEN("known values of 33H and 34H, already sent")
    {
        OpenBench bench;
        bench.userSets(keyModeExtension, 1);
        bench.userSets(bendRangeExtension, 1);
        REQUIRE(bench.sendAll().size() == 2);

        WHEN("a Patch APR message is received")
        {
            bench.receive(apr(Target::patch, 5));
            const auto changes = bench.apply();
            THEN("32H is known, 33H and 34H are not, and they are told and not sent")
            {
                CHECK(changes == std::vector{SoundChange{Target::patch, Origin::synth, numbersUpTo(bendRangeExtension.number)}});
                CHECK(bench.core.value(lastPatchNumberOfApr) == 5);
                CHECK(bench.core.value(keyModeExtension) == std::nullopt);
                CHECK(bench.core.value(bendRangeExtension) == std::nullopt);
                CHECK(bench.sendAll().empty());
            }
            AND_WHEN("33H is set")
            {
                bench.userSets(keyModeExtension, 2);
                THEN("it is known and sent, and 34H is not")
                {
                    CHECK(bench.core.value(keyModeExtension) == 2);
                    CHECK(bench.core.value(bendRangeExtension) == std::nullopt);
                    CHECK(bench.sendAll() == Messages{ipr(keyModeExtension, 2)});
                }
            }
        }
        WHEN("33H still waits when a Patch APR message is received")
        {
            bench.userSets(keyModeExtension, 2);
            bench.receive(apr(Target::patch, 5));
            REQUIRE(bench.apply().size() == 1);
            THEN("it stays known, since it is sent afterwards, and 34H becomes unknown")
            {
                CHECK(bench.core.value(keyModeExtension) == 2);
                CHECK(bench.core.value(bendRangeExtension) == std::nullopt);
                CHECK(bench.sendAll() == Messages{ipr(keyModeExtension, 2)});
            }
        }
    }
}

SCENARIO("A new session holds the starting sound", "[RQ-MID-014][RQ-MID-009][RQ-MID-013][DEC-PRM-006]")
{
    GIVEN("a new session")
    {
        Bench bench;
        const auto& descriptions = jx10::ParameterSet::vecoven3();
        const std::vector targets{Target::toneA, Target::toneB, Target::patch};

        THEN("it holds the starting sound, which is unconfirmed, and no program number")
        {
            for (const auto target : targets)
            {
                const auto& values = descriptions.startingValues(levelOf(target));
                for (int number = 0; number < static_cast<int>(values.size()); ++number)
                    CHECK(bench.core.value({target, number}) == values[static_cast<std::size_t>(number)]);
                CHECK(bench.core.isUnconfirmed(target));
                CHECK(bench.core.program(target) == std::nullopt);
            }
            CHECK(bench.core.value(cutoffA) == startingCutoff);
            CHECK(bench.core.value(resonanceB) == startingResonance);
            CHECK(bench.requests == 0);
        }
        WHEN("an output is opened")
        {
            bench.core.startOutput();
            THEN("nothing is sent")
            {
                CHECK(bench.sendAll().empty());
            }
            AND_WHEN("a value changes")
            {
                bench.userSets(cutoffA, 64);
                THEN("it leaves alone, and the sound stays unconfirmed")
                {
                    CHECK(bench.sendAll() == Messages{ipr(cutoffA, 64)});
                    CHECK(bench.core.isUnconfirmed(Target::toneA));
                }
            }
        }
        WHEN("the APR message of Tone A arrives")
        {
            bench.receive(apr(Target::toneA, 5));
            REQUIRE(bench.apply().size() == 1);
            THEN("only Tone A has the received values and is confirmed")
            {
                CHECK(bench.core.value(resonanceA) == 5);
                CHECK(bench.core.value(resonanceB) == startingResonance);
                for (const auto target : targets)
                    CHECK(bench.core.isUnconfirmed(target) == (target != Target::toneA));
            }
        }
    }
}

SCENARIO("A received value does not replace the value to send", "[RQ-MID-006][RQ-MID-007][DEC-MID-007]")
{
    GIVEN("a parameter of a Tone or of the Patch set to 60 by the user, that leaves by SysEx or by NRPN")
    {
        OpenBench bench;
        const auto parameter = GENERATE(resonanceA, resonanceB, portamentoTime);
        const auto transport = GENERATE(Transport::sysEx, Transport::nrpn);
        bench.userSets(parameter, 60);
        bench.core.chooseTransport(transport);
        const auto valueSent = [](const Messages& messages) {
            // The value is the last byte of a controller, and the one before the end of a SysEx message
            return messages.size() == 1 ? messages.back()[messages.back().size() - 2] : messages.back().back();
        };

        WHEN("90 is received while it waits")
        {
            bench.receive(ipr(parameter, 90));
            const auto changes = bench.apply();
            THEN("the session keeps 60, tells nothing, and 60 is sent")
            {
                CHECK(changes.empty());
                CHECK(bench.core.value(parameter) == 60);
                CHECK(valueSent(bench.sendAll()) == 60);
            }
        }
        WHEN("90 is received and applied while 60 is being sent")
        {
            REQUIRE_FALSE(bench.startSending().empty());
            bench.receive(ipr(parameter, 90));
            const auto changes = bench.apply();
            bench.endSending();
            THEN("the session keeps 60")
            {
                CHECK(changes.empty());
                CHECK(bench.core.value(parameter) == 60);
            }
        }
        WHEN("90 is received before or during the sending of 60, but applied after it")
        {
            const bool isReceivedBefore = GENERATE(true, false);
            if (isReceivedBefore)
                bench.receive(ipr(parameter, 90));
            REQUIRE_FALSE(bench.startSending().empty());
            if (!isReceivedBefore)
                bench.receive(ipr(parameter, 90));
            bench.endSending();
            const auto changes = bench.apply();
            THEN("the session keeps 60")
            {
                CHECK(changes.empty());
                CHECK(bench.core.value(parameter) == 60);
            }
        }
        WHEN("90 is received after the sending of 60")
        {
            REQUIRE_FALSE(bench.sendAll().empty());
            bench.receive(ipr(parameter, 90));
            const auto changes = bench.apply();
            THEN("the session takes 90")
            {
                CHECK(changes.size() == 1);
                CHECK(bench.core.value(parameter) == 90);
            }
        }
        WHEN("the sending of 60 fails after the reception of 90")
        {
            REQUIRE_FALSE(bench.startSending().empty());
            bench.receive(ipr(parameter, 90));
            bench.core.failed({});
            const auto changes = bench.apply();
            THEN("the session takes 90, since 60 has not left")
            {
                CHECK(changes.size() == 1);
                CHECK(bench.core.value(parameter) == 90);
            }
        }
    }
}

SCENARIO("A value to send protects its own target only", "[RQ-MID-007][RQ-TON-001][DEC-MID-007]")
{
    GIVEN("a number whose value is being sent for one target")
    {
        const auto target = GENERATE(Target::toneA, Target::toneB, Target::patch);
        OpenBench bench;
        bench.userSets({target, cutoffA.number}, 60);
        REQUIRE_FALSE(bench.startSending().empty());

        WHEN("the same number is received for the three targets, before or after the end of the sending")
        {
            for (const auto received : {Target::toneA, Target::toneB, Target::patch})
                bench.receive(ipr({received, cutoffA.number}, 90));
            const bool isSendingEnded = GENERATE(true, false);
            if (isSendingEnded)
                bench.endSending();
            const auto changes = bench.apply();
            THEN("only the two others change")
            {
                CHECK(changes.size() == 2);
                for (const auto received : {Target::toneA, Target::toneB, Target::patch})
                    CHECK(bench.core.value({received, cutoffA.number}) == (received == target ? 60 : 90));
            }
        }
    }
}

SCENARIO("An older received value does not replace a change that is not sent", "[RQ-MID-007][RQ-MID-009][DEC-MID-007]")
{
    GIVEN("90 received without an output, then 60 set by the user, the host or a project")
    {
        const auto parameter = GENERATE(resonanceA, resonanceB, portamentoTime);
        const auto origin = GENERATE(Origin::user, Origin::host, Origin::project);
        Bench bench;
        bench.receive(ipr(parameter, 90));
        REQUIRE(bench.core.change(parameter, 60, origin));

        WHEN("the received value is applied")
        {
            const auto changes = bench.apply();
            THEN("60 is kept and nothing is told")
            {
                CHECK(changes.empty());
                CHECK(bench.core.value(parameter) == 60);
            }
        }
        WHEN("another value is received after the change")
        {
            bench.receive(ipr(parameter, 91));
            const auto changes = bench.apply();
            THEN("it is taken, since nothing waits")
            {
                CHECK(changes.size() == 1);
                CHECK(bench.core.value(parameter) == 91);
            }
        }
    }
    GIVEN("a Patch parameter received, then set to 60 while NRPN is chosen")
    {
        OpenBench bench;
        bench.core.chooseTransport(Transport::nrpn);
        bench.receive(ipr(portamentoTime, 90));
        bench.userSets(portamentoTime, 60);

        WHEN("the received value is applied")
        {
            const auto changes = bench.apply();
            THEN("60 is kept")
            {
                CHECK(changes.empty());
                CHECK(bench.core.value(portamentoTime) == 60);
            }
        }
    }
    GIVEN("60 set by the user, that waits after an older received value")
    {
        OpenBench bench;
        bench.receive(ipr(resonanceA, 90));
        bench.userSets(resonanceA, 60);

        WHEN("the output stops before they are applied")
        {
            bench.core.stopOutput();
            const auto changes = bench.apply();
            THEN("the older one is ignored")
            {
                CHECK(changes.empty());
                CHECK(bench.core.value(resonanceA) == 60);
            }
            AND_WHEN("another value is received")
            {
                bench.receive(ipr(resonanceA, 91));
                THEN("it is taken, since nothing waits any more")
                {
                    CHECK(bench.apply().size() == 1);
                    CHECK(bench.core.value(resonanceA) == 91);
                }
            }
        }
    }
}

SCENARIO("A received Tone leaves only the values to send unchanged", "[RQ-MID-007][RQ-MID-013][DEC-MID-007]")
{
    GIVEN("a value sent after the reception of a whole Tone, one being sent, one that waits and one sent before")
    {
        constexpr ParameterId sentBefore{Target::toneA, 0x0B};
        constexpr ParameterId sentAfter{Target::toneA, 0x0C};
        OpenBench bench;
        bench.userSets(sentBefore, 1);
        REQUIRE(bench.sendAll().size() == 1);
        bench.receive(pgr(Target::toneA, 12));
        bench.receive(apr(Target::toneA, 42));
        bench.userSets(sentAfter, 2);
        REQUIRE(bench.sendAll().size() == 1);
        bench.userSets(cutoffA, 3);
        REQUIRE(bench.startSending().size() == 1);
        bench.userSets(resonanceA, 4);
        bench.userSets(resonanceB, 5);

        WHEN("the Tone is applied")
        {
            const auto changes = bench.apply();
            THEN("three values are kept, all the others change, and the Tone is confirmed")
            {
                REQUIRE(changes.size() == 2);
                CHECK(changes.back().numbers.size() == toneSize - 3);
                for (int number = 0; number < static_cast<int>(toneSize); ++number)
                {
                    const auto expected = number == sentAfter.number    ? 2
                                          : number == cutoffA.number    ? 3
                                          : number == resonanceA.number ? 4
                                                                        : 42;
                    CHECK(bench.core.value({Target::toneA, number}) == expected);
                }
                CHECK(bench.core.value(resonanceB) == 5);
                CHECK_FALSE(bench.core.isUnconfirmed(Target::toneA));
            }
            THEN("only the values of the user leave")
            {
                bench.endSending();
                CHECK(bench.sendAll() == Messages{ipr(resonanceA, 4), ipr(resonanceB, 5)});
            }
        }
    }
}

SCENARIO("A message of an earlier input is ignored", "[RQ-MID-001][DEC-MID-006]")
{
    GIVEN("a message received and not yet applied")
    {
        OpenBench bench;
        bench.receive(ipr(cutoffA, 80));

        WHEN("the input changes, and a late message of the first one arrives with one of the second")
        {
            const auto secondOpening = bench.core.changeInput();
            bench.receive(ipr(cutoffA, 81));
            bench.core.receive(secondOpening, ipr(resonanceA, 82));
            const auto changes = bench.apply();
            THEN("only the message of the second input is applied")
            {
                CHECK(changes == std::vector{SoundChange{Target::toneA, Origin::synth, {resonanceA.number}}});
                CHECK(bench.core.value(cutoffA) == startingCutoff);
                CHECK(bench.core.value(resonanceA) == 82);
            }
        }
    }
}

SCENARIO("A failure belongs to the output that was open", "[RQ-MID-001][RQ-MID-010]")
{
    const midi::PortFailure failure{{"id-1", "MIDI Interface"}, midi::FailureReason::disconnected};

    GIVEN("an output that fails")
    {
        OpenBench bench;
        bench.userSets(cutoffA, 1);
        REQUIRE_FALSE(bench.startSending().empty());

        WHEN("the message thread asks for the failure")
        {
            bench.core.failed(failure);
            THEN("a dispatch was requested, and the failure is given once")
            {
                CHECK(bench.requests == 1);
                CHECK(bench.core.takeFailure() == failure);
                CHECK(bench.core.takeFailure() == std::nullopt);
            }
        }
        WHEN("the output stops before the message thread asks for the failure")
        {
            bench.core.failed(failure);
            bench.core.stopOutput();
            THEN("nothing is given")
            {
                CHECK(bench.core.takeFailure() == std::nullopt);
            }
        }
        WHEN("it fails while it stops, and the same port is opened again")
        {
            bench.core.stopOutput();
            bench.core.failed(failure);
            bench.core.startOutput();
            const auto old = bench.core.takeFailure();
            bench.core.failed(failure);
            THEN("the old failure is dropped, and a new one is given")
            {
                CHECK(old == std::nullopt);
                CHECK(bench.core.takeFailure() == failure);
            }
        }
    }
}

SCENARIO("One dispatch is requested for all that waits", "[RQ-MID-007][RQ-MID-011][DEC-MID-006]")
{
    GIVEN("two messages received")
    {
        OpenBench bench;
        bench.receive(ipr(cutoffA, 1));
        bench.receive(ipr(cutoffA, 2));

        WHEN("the dispatch starts, and other messages arrive before its end")
        {
            const auto requestsBefore = bench.requests;
            const auto count = bench.core.startDispatch();
            bench.receive(ipr(cutoffA, 3));
            bench.receive(ipr(cutoffA, 4));
            THEN("one request was made for the first two, and one more for the others")
            {
                CHECK(requestsBefore == 1);
                CHECK(count == 2);
                CHECK(bench.requests == 2);
                CHECK(bench.apply().size() == 4);
                CHECK(bench.core.value(cutoffA) == 4);
            }
        }
    }
    GIVEN("an owner that looks at the session when a dispatch is requested")
    {
        std::vector<std::optional<int>> seen;
        SessionCore* watched = nullptr;
        SessionCore core{jx10::ParameterSet::vecoven3(), [&] { seen.push_back(watched->value(cutoffA)); }};
        watched = &core;

        WHEN("a message is received, and an output fails")
        {
            core.receive(core.changeInput(), ipr(cutoffA, 1));
            const auto count = core.startDispatch();
            core.failed({});
            THEN("no lock is held during the requests, and the message is not applied yet")
            {
                CHECK(count == 1);
                CHECK(seen == std::vector<std::optional<int>>{startingCutoff, startingCutoff});
            }
        }
    }
}

SCENARIO("The received messages that wait are limited", "[RQ-MID-007][RQ-MID-013][DEC-MID-006]")
{
    const std::vector unconfirmedSound{SoundChange{Target::patch, Origin::synth, {}},
                                       SoundChange{Target::toneA, Origin::synth, {}},
                                       SoundChange{Target::toneB, Origin::synth, {}}};

    GIVEN("a confirmed sound and a full inbox")
    {
        constexpr int confirmedValue = 9;
        OpenBench bench;
        bench.confirmSound(confirmedValue);
        bench.receive(ipr(resonanceA, 1));
        for (std::size_t index = 1; index < maximumInboxSize; ++index)
            bench.receive(ipr(cutoffA, 2));

        WHEN("it is applied")
        {
            const auto changes = bench.apply();
            THEN("nothing is lost and the sound is not unconfirmed")
            {
                CHECK(changes.size() == maximumInboxSize);
                CHECK(bench.core.value(resonanceA) == 1);
                CHECK_FALSE(bench.core.isUnconfirmed(Target::toneA));
            }
        }
        WHEN("bulk dump messages are received")
        {
            bench.receive(bulkTone);
            THEN("they take no room and nothing is lost")
            {
                CHECK(bench.apply().size() == maximumInboxSize);
                CHECK(bench.core.value(resonanceA) == 1);
            }
        }
        WHEN("two more messages are received, then applied")
        {
            bench.receive(ipr(cutoffA, 3));
            bench.receive(ipr(cutoffA, 4));
            const auto changes = bench.apply();
            THEN("the oldest ones are lost, the last value is right, and the whole sound is told as unconfirmed, once")
            {
                REQUIRE(changes.size() == unconfirmedSound.size() + maximumInboxSize);
                CHECK(std::vector(changes.begin(), changes.begin() + 3) == unconfirmedSound);
                CHECK(bench.core.value(resonanceA) == confirmedValue);
                CHECK(bench.core.value(cutoffA) == 4);
                for (const auto target : {Target::toneA, Target::toneB, Target::patch})
                    CHECK(bench.core.isUnconfirmed(target));
            }
            AND_WHEN("another message is applied")
            {
                bench.receive(ipr(cutoffA, 5));
                THEN("the loss is not told again")
                {
                    CHECK(bench.apply().size() == 1);
                }
            }
        }
        WHEN("the message that makes it overflow is a whole Tone")
        {
            bench.receive(apr(Target::toneB, 5));
            REQUIRE(bench.apply().size() == unconfirmedSound.size() + maximumInboxSize);
            THEN("this Tone is confirmed, since its values are later than the loss")
            {
                CHECK_FALSE(bench.core.isUnconfirmed(Target::toneB));
                CHECK(bench.core.isUnconfirmed(Target::toneA));
                CHECK(bench.core.isUnconfirmed(Target::patch));
            }
        }
        WHEN("messages are lost, and the input changes before they are applied")
        {
            bench.receive(ipr(cutoffA, 3));
            const auto opening = bench.core.changeInput();
            bench.core.receive(opening, ipr(cutoffA, 4));
            const auto changes = bench.apply();
            THEN("the loss is forgotten with the messages of the earlier input")
            {
                CHECK(changes.size() == 1);
                CHECK(bench.core.value(cutoffA) == 4);
                CHECK_FALSE(bench.core.isUnconfirmed(Target::toneA));
            }
        }
    }
    GIVEN("a whole Tone that follows the only lost message")
    {
        OpenBench bench;
        bench.receive(ipr(resonanceA, 1));
        bench.receive(apr(Target::toneB, 5));
        for (std::size_t index = 1; index < maximumInboxSize; ++index)
            bench.receive(ipr(cutoffA, 2));

        WHEN("the messages are applied")
        {
            REQUIRE(bench.apply().size() == unconfirmedSound.size() + maximumInboxSize);
            THEN("the loss is told before this Tone, which stays confirmed")
            {
                CHECK_FALSE(bench.core.isUnconfirmed(Target::toneB));
                CHECK(bench.core.isUnconfirmed(Target::toneA));
            }
        }
    }
}
