// SPDX-License-Identifier: AGPL-3.0-or-later
#include "CheckBench.hpp"
#include "editor/SoundMessages.hpp"
#include "jx10/SysEx.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

using namespace superjx;
using namespace superjx::hardware_check;
using namespace superjx::tests;

namespace
{

using Messages = std::vector<midi::Bytes>;

constexpr editor::ParameterId cutoffB{editor::Target::toneB, cutoffA.number};
const std::vector<int> announcedValues{0, 127, 64};
constexpr std::size_t variantCount = 6;

// Long enough never to be reached by a test that passes
constexpr std::chrono::seconds timeLimit{10};

const Steps noToneB{{"Check Tone B too", "n", {}}};
const Steps noPatches{{"Check the sending of whole Patches", "n", {}}};
const Steps noListening{{"Listen to the JX-10", "n", {}}};

/// Messages of the SysEx step, on a channel from 1 to 16 (RQ-MID-002).
Messages sysExMoves(editor::ParameterId parameter, int channel)
{
    Messages messages;
    for (const int value : announcedValues)
        messages.push_back(ipr(parameter, value, channel - 1));
    return messages;
}

/// Messages of one NRPN way, on a channel from 1 to 16; the Tone is 0 or 1 (RQ-MID-003).
Messages nrpnMoves(std::uint8_t tone, const NrpnVariant& variant)
{
    const auto status = static_cast<std::uint8_t>(0xB0 + variant.channel - 1);
    Messages messages;
    for (const int value : announcedValues)
    {
        messages.push_back({status, 99, tone});
        messages.push_back({status, 98, 23});
        messages.push_back({status, static_cast<std::uint8_t>(variant.valueController), static_cast<std::uint8_t>(value)});
    }
    return messages;
}

/// Messages one after the other (RQ-MID-012).
Messages allOf(const std::vector<Messages>& parts)
{
    Messages all;
    for (const auto& part : parts)
        all.insert(all.end(), part.begin(), part.end());
    return all;
}

/// Ways to send by NRPN with the channels 1, 2 and 3 (RQ-MID-003).
const std::vector<NrpnVariant> everyVariant{{1, 6}, {1, 38}, {2, 6}, {2, 38}, {3, 6}, {3, 38}};

/// Tells whether the report ends with its summary (RQ-MID-010).
bool hasSummary(const CheckBench& bench)
{
    return bench.reported("SUMMARY").size() == 1 && bench.reported("choose the Patch again").size() == 1;
}

} // namespace

SCENARIO("Each NRPN way is tried once, the assumed one first", "[RQ-MID-003]")
{
    GIVEN("three different channels")
    {
        THEN("there are two ways for each one, that of the control channel first")
        {
            CHECK(nrpnVariants({1, 2, 3}) == everyVariant);
        }
    }
    GIVEN("channels of which some are equal")
    {
        THEN("no way comes twice")
        {
            CHECK(nrpnVariants({1, 1, 2}) == std::vector<NrpnVariant>{{1, 6}, {1, 38}, {2, 6}, {2, 38}});
            CHECK(nrpnVariants({5, 5, 5}) == std::vector<NrpnVariant>{{5, 6}, {5, 38}});
        }
    }
}

SCENARIO("The whole check sends changes of the LPF cutoff only", "[RQ-MID-002][RQ-MID-003][DEC-MID-002]")
{
    GIVEN("a user who hears no change, and checks both Tones")
    {
        CheckBench bench;
        const std::vector<std::string> never(variantCount, "n");

        WHEN("the whole check runs")
        {
            const auto ending = bench.run(join({choices(),
                                                toneAnswers("n", never),
                                                {{"Check Tone B too", "y", {}}},
                                                toneAnswers("n", never),
                                                noPatches,
                                                noListening}));
            THEN("only the announced values leave, by IPR messages then by each NRPN way")
            {
                std::vector<Messages> expected{sysExMoves(cutoffA, 1)};
                for (const auto& variant : everyVariant)
                    expected.push_back(nrpnMoves(0, variant));
                expected.push_back(sysExMoves(cutoffB, 1));
                for (const auto& variant : everyVariant)
                    expected.push_back(nrpnMoves(1, variant));
                CHECK(ending == Ending::complete);
                CHECK(bench.sent() == allOf(expected));
                CHECK(bench.terminal.steps.empty());
            }
            THEN("the report says that nothing was heard, with the ways that were tried")
            {
                CHECK(bench.reported("Tone A (Upper), SysEx: no change heard").size() == 1);
                CHECK(bench.reported("Tone B (Lower), SysEx: no change heard").size() == 1);
                CHECK(bench.reported("NRPN: no change heard").size() == 2);
                CHECK(bench.reported("controller 38 on channel 3").size() >= 2);
                CHECK(hasSummary(bench));
            }
        }
    }
}

SCENARIO("The SysEx step moves the cutoff of Tone A on the control channel", "[RQ-MID-001][RQ-MID-002]")
{
    GIVEN("the control channel 5")
    {
        CheckBench bench;

        WHEN("the user hears the SysEx step, then the first NRPN way")
        {
            const auto ending = bench.run(join({choices(5, 2, 3), toneAnswers("y", {"y"}), noToneB, noPatches, noListening}));
            THEN("the announced values leave on this channel, by SysEx then by NRPN")
            {
                CHECK(ending == Ending::complete);
                CHECK(bench.sent() == allOf({sysExMoves(cutoffA, 5), nrpnMoves(0, {5, 6})}));
                CHECK(bench.wasShown("LPF Cutoff = 0 (shown as 00)"));
                CHECK(bench.wasShown("LPF Cutoff = 127 (shown as 99)"));
                CHECK(bench.wasShown("LPF Cutoff = 64 (shown as 50)"));
            }
            THEN("each message of the report has its time, its bytes and its meaning")
            {
                const auto lines = bench.reported("sent      F0 41 36 04 24 20 01 22 7F F7");
                REQUIRE(lines.size() == 1);
                CHECK(lines.front().starts_with("["));
                CHECK(lines.front().ends_with("IPR, Tone A (Upper), channel 5: LPF Cutoff = 127 (shown as 99)"));
                CHECK(bench.reported("sent      B4 63 00").size() == announcedValues.size());
            }
            THEN("the report has its date, the ports, the channels and what was heard")
            {
                CHECK(bench.reported("2026-12-23 12:00:00").size() == 1);
                CHECK(bench.reported("Input: MIDI Interface").size() == 1);
                CHECK(bench.reported("Output: MIDI Interface").size() == 1);
                CHECK(bench.reported("control 5, Upper 2, Lower 3").size() == 1);
                CHECK(bench.reported("Tone A (Upper), SysEx: change heard").size() == 1);
                CHECK(bench.reported("Tone A (Upper), NRPN: change heard with the value in controller 6 on channel 5").size() == 1);
                CHECK(bench.reported("Answer: y").size() == 3);
                CHECK(hasSummary(bench));
            }
        }
    }
}

SCENARIO("The NRPN step stops at the first way that is heard", "[RQ-MID-003]")
{
    GIVEN("a JX-10 that follows one way only")
    {
        const auto heard = GENERATE(range(std::size_t{0}, variantCount));
        CheckBench bench;

        WHEN("the user answers no until this way")
        {
            std::vector<std::string> answers(heard, "n");
            answers.push_back("y");
            const auto ending = bench.run(join({choices(), toneAnswers("y", answers), noToneB, noPatches, noListening}));
            THEN("the ways are tried until this one, which is stated")
            {
                std::vector<Messages> expected{sysExMoves(cutoffA, 1)};
                for (std::size_t i = 0; i <= heard; ++i)
                    expected.push_back(nrpnMoves(0, everyVariant[i]));
                CHECK(ending == Ending::complete);
                CHECK(bench.sent() == allOf(expected));
                const auto way = "controller " + std::to_string(everyVariant[heard].valueController) + " on channel "
                                 + std::to_string(everyVariant[heard].channel);
                CHECK(bench.reported("NRPN: change heard with the value in " + way).size() == 1);
                CHECK(bench.wasShown("NRPN works with the value in " + way));
            }
        }
    }
}

SCENARIO("Tone B is sent by SysEx again after the NRPN step of Tone A", "[RQ-MID-002]")
{
    GIVEN("a user who hears everything, either at once or with the last way")
    {
        const auto answers = GENERATE(std::vector<std::string>{"y"}, std::vector<std::string>{"n", "n", "n", "n", "n", "y"});
        CheckBench bench;

        WHEN("both Tones are checked")
        {
            const auto ending = bench.run(join({choices(),
                                                toneAnswers("y", answers),
                                                {{"Check Tone B too", "y", {}}},
                                                toneAnswers("y", {"y"}),
                                                noPatches,
                                                noListening}));
            THEN("the last messages are those of Tone B, by SysEx then by NRPN")
            {
                const auto expected = allOf({sysExMoves(cutoffB, 1), nrpnMoves(1, {1, 6})});
                const auto sent = bench.sent();
                CHECK(ending == Ending::complete);
                REQUIRE(sent.size() > expected.size());
                CHECK(Messages(sent.end() - static_cast<std::ptrdiff_t>(expected.size()), sent.end()) == expected);
            }
        }
    }
}

SCENARIO("Everything received is reported, at any time", "[RQ-MID-007][RQ-MID-008][DEC-MID-007]")
{
    GIVEN("a JX-10 that repeats a message, then sends a change of its panel and a whole sound")
    {
        CheckBench bench;
        auto toneA = toneAnswers("y", {"y"});
        toneA.insert(toneA.begin() + 1, {"LPF Cutoff = 0", std::nullopt, [&]
                                         {
                                             REQUIRE(bench.ports.waitUntilSent(CheckBench::port.identifier, 1, timeLimit));
                                             bench.receive(ipr(cutoffA, 0));
                                         }});

        WHEN("the user listens for 2 seconds")
        {
            const auto ending = bench.run(join({choices(),
                                                toneA,
                                                noToneB,
                                                noPatches,
                                                {{"Listen to the JX-10", "y", {}},
                                                 {"How many seconds", "2", [&]
                                                  {
                                                      bench.receive(ipr(resonanceB, 64));
                                                      bench.receive(apr(editor::Target::toneA, 0));
                                                      bench.receive({0x90, 60, 100});
                                                  }}}}));
            THEN("each message has its time, its bytes and its meaning, and only the first one may be a repetition")
            {
                const auto received = bench.reported("] received  ");
                CHECK(ending == Ending::complete);
                REQUIRE(received.size() == 4);
                CHECK(received[0].ends_with("F0 41 36 00 24 20 01 22 00 F7  IPR, Tone A (Upper), channel 1: LPF Cutoff = 0 (shown as 00)"
                                            "  (possible repetition)"));
                CHECK(received[1].ends_with("F0 41 36 00 24 20 02 23 40 F7  IPR, Tone B (Lower), channel 1: Resonance = 64 (shown as 50)"));
                CHECK(received[2].ends_with("APR (whole sound), Tone A (Upper), channel 1"));
                CHECK(received[3].ends_with("90 3C 64  other MIDI message"));
                CHECK(std::ranges::all_of(received, [](const std::string& line) { return line.starts_with("["); }));
                CHECK(bench.reported("Received: 4 messages, of which 1 possible repetitions").size() == 1);
            }
            THEN("those of the listening step are shown, not those of the other steps")
            {
                CHECK(bench.wasShown("F0 41 36 00 24 20 02 23 40 F7"));
                CHECK(bench.wasShown("90 3C 64"));
                CHECK_FALSE(bench.wasShown("F0 41 36 00 24 20 01 22 00 F7"));
            }
            THEN("nothing is sent back")
            {
                CHECK(bench.sent() == allOf({sysExMoves(cutoffA, 1), nrpnMoves(0, {1, 6})}));
            }
        }
    }
}

SCENARIO("The user ends the listening step", "[RQ-MID-007]")
{
    GIVEN("a listening step until Enter is pressed")
    {
        CheckBench bench;
        const auto before = join({choices(), toneAnswers("y", {"y"}), noToneB, noPatches, {{"Listen to the JX-10", "y", {}}}});

        WHEN("messages arrive, then Enter is pressed")
        {
            const auto ending = bench.run(join({before,
                                                {{"How many seconds", "0", [&] { bench.receive({0x90, 60, 100}); }},
                                                 {"90 3C 64", std::nullopt, [&] { bench.receive({0x80, 60, 0}); }},
                                                 {"80 3C 00", "", {}}}}));
            THEN("they are shown as they arrive, and the check ends")
            {
                CHECK(ending == Ending::complete);
                CHECK(bench.terminal.steps.empty());
            }
        }
        WHEN("Enter is pressed before the end of the chosen time")
        {
            const auto begin = bench.loop.now();
            const auto ending = bench.run(join({before, {{"How many seconds", "600", {}}, {"Listening", "", {}}}}));
            THEN("the step does not last until this time")
            {
                CHECK(ending == Ending::complete);
                CHECK(bench.loop.now() - begin < std::chrono::minutes{1});
            }
        }
        WHEN("q is typed")
        {
            const auto ending = bench.run(join({before, {{"How many seconds", "0", {}}, {"Listening", "q", {}}}}));
            THEN("the user has stopped the check")
            {
                CHECK(ending == Ending::stoppedByUser);
                CHECK(hasSummary(bench));
            }
        }
    }
}

SCENARIO("Whole Patches are sent in both sizes, then the first Patch is chosen again", "[RQ-SYX-004][RQ-SYX-005][RQ-PAT-004]")
{
    GIVEN("a user who checks the whole Patches only, and a JX-10 that sends the Patch that is chosen")
    {
        CheckBench bench;
        auto before = choices(16, 1, 2);
        before.back().answer = "n";
        auto original = jx10::SoundMessage{{15, jx10::Level::patch, jx10::Group::upper}, jx10::Bytes(patchSize, 3)};
        const std::string originalName = "CHORUSED PIANO    ";
        std::ranges::copy(originalName, original.data.begin());
        const auto sendPatch = [&]
        {
            bench.receive(pgr(editor::Target::patch, 11, 15));
            bench.receive(jx10::encode(original));
        };
        const auto altered = [&](const std::string& name, std::size_t size)
        {
            auto message = original;
            std::ranges::copy(name, message.data.begin());
            message.data[0x17] = 0;
            message.data[0x18] = 0;
            message.data[0x33] = 1;
            message.data[0x34] = 1;
            message.data.resize(size);
            return jx10::encode(message);
        };
        const auto sendAnotherPatch = [&]
        {
            bench.receive(pgr(editor::Target::patch, 40, 15));
            bench.receive(apr(editor::Target::patch, 0x41, 15));
            bench.terminal.show("another Patch was sent"); // The user answers after it
        };
        const Messages expected{altered("SUPERJX TEST 53   ", 53), altered("SUPERJX TEST 51   ", 51),
                                {0xF0, 0x41, 0x34, 0x0F, 0x24, 0x30, 0x01, 0x0B, 0x00, 0xF7}};

        WHEN("the JX-10 follows everything, and keeps X-Fade and 12 semitones after the short Patch")
        {
            const auto ending = bench.run(join({before,
                                                {{"Check the sending of whole Patches", "y", {}},
                                                 {"Choose a Patch", std::nullopt, sendPatch},
                                                 {"Press Enter when", "", {}},
                                                 {"Press Enter when", "", {}},
                                                 {"SUPERJX TEST 53", "y", {}},
                                                 {"17 KEY MODE", "2", {}},
                                                 {"16 BENDER RANGE", "12", {}},
                                                 {"Press Enter when", "", {}},
                                                 {"SUPERJX TEST 51", "y", {}},
                                                 {"17 KEY MODE", "2", {}},
                                                 {"16 BENDER RANGE", "12", {}},
                                                 {"Press Enter when", "", {}},
                                                 {"CHORUSED PIANO", "y", {}}},
                                                noListening}));
            THEN("only the two Patches, made from the received one, and its number leave")
            {
                CHECK(ending == Ending::complete);
                CHECK(bench.terminal.steps.empty());
                CHECK(bench.sent() == expected);
            }
            THEN("the summary says what the JX-10 showed")
            {
                CHECK(bench.reported("Patch of 53 data bytes: name shown, key mode X-FADE, bender range 12").size() == 1);
                CHECK(bench.reported("Patch of 51 data bytes: name shown, key mode X-FADE, bender range 12").size() == 1);
                CHECK(bench.reported("Program number of 10 bytes: followed").size() == 1);
                CHECK(hasSummary(bench));
            }
        }
        WHEN("the JX-10 ignores the Patch of 53 data bytes")
        {
            const auto ending = bench.run(join({before,
                                                {{"Check the sending of whole Patches", "y", {}},
                                                 {"Choose a Patch", std::nullopt, sendPatch},
                                                 {"Press Enter when", "", {}},
                                                 {"Press Enter when", "", {}},
                                                 {"SUPERJX TEST 53", "n", {}},
                                                 {"17 KEY MODE", std::nullopt, sendAnotherPatch},
                                                 {"another Patch was sent", "3", {}},
                                                 {"16 BENDER RANGE", "7", {}},
                                                 {"set 17 KEY MODE to X-FADE and 16 BENDER RANGE to 12 on", "", {}},
                                                 {"Press Enter when", "", {}},
                                                 {"SUPERJX TEST 51", "y", {}},
                                                 {"17 KEY MODE", "1", {}},
                                                 {"16 BENDER RANGE", "2", {}},
                                                 {"Press Enter when", "", {}},
                                                 {"CHORUSED PIANO", "n", {}}},
                                                noListening}));
            THEN("the user sets X-Fade and 12 semitones, and a Patch received meanwhile does not replace the first one")
            {
                CHECK(ending == Ending::complete);
                CHECK(bench.terminal.steps.empty());
                CHECK(bench.sent() == expected);
                CHECK(bench.reported("Patch of 53 data bytes: name not shown, key mode another one, bender range 7").size() == 1);
                CHECK(bench.reported("Patch of 51 data bytes: name shown, key mode DUAL, bender range 2").size() == 1);
                CHECK(bench.reported("Program number of 10 bytes: not followed").size() == 1);
            }
        }
        WHEN("no Patch is received, and the user gives up")
        {
            const auto ending = bench.run(join({before,
                                                {{"Check the sending of whole Patches", "y", {}},
                                                 {"Press Enter when", "", {}},
                                                 {"Try again", "y", {}},
                                                 {"Press Enter when", "", {}},
                                                 {"Try again", "n", {}}},
                                                noListening}));
            THEN("nothing is sent")
            {
                CHECK(ending == Ending::complete);
                CHECK(bench.terminal.steps.empty());
                CHECK(bench.sent().empty());
            }
        }
        WHEN("the output fails when a Patch is sent")
        {
            const auto ending = bench.run(join({before,
                                                {{"Check the sending of whole Patches", "y", {}},
                                                 {"Choose a Patch", std::nullopt, sendPatch},
                                                 {"Press Enter when", "", [&] { bench.ports.failSending(CheckBench::port.identifier); }},
                                                 {"Press Enter when", "", {}}}}));
            THEN("the check ends with its report")
            {
                CHECK(ending == Ending::portFailure);
                CHECK(hasSummary(bench));
            }
        }
    }
}

SCENARIO("The check runs without an input", "[RQ-MID-001]")
{
    GIVEN("a user who chooses no input")
    {
        CheckBench bench;
        auto withoutInput = choices();
        withoutInput.front().answer = "0";
        bool wasInputOpen = true;

        WHEN("the check runs")
        {
            auto toneA = toneAnswers("y", {"y"});
            toneA.front().action = [&] { wasInputOpen = bench.ports.isInputOpen(CheckBench::port.identifier); };
            const auto ending = bench.run(join({withoutInput, toneA, noToneB}));
            THEN("the input stays closed, and the listening step is left out")
            {
                CHECK(ending == Ending::complete);
                CHECK_FALSE(wasInputOpen);
                CHECK(bench.wasShown("no input was chosen"));
                CHECK(bench.reported("Input: none").size() == 1);
            }
        }
    }
}

SCENARIO("A wrong answer is asked again", "[RQ-MID-001]")
{
    GIVEN("a user who mistypes")
    {
        CheckBench bench;

        WHEN("each kind of question gets wrong answers, then a right one")
        {
            const auto ending = bench.run(join({{{"Number of the MIDI input", "2", {}},
                                                 {"Number of the MIDI input", "x", {}},
                                                 {"Number of the MIDI input", "1", {}},
                                                 {"Number of the MIDI output", "0", {}},
                                                 {"Number of the MIDI output", "", {}},
                                                 {"Number of the MIDI output", "1", {}},
                                                 {"CONTROL CHANNEL", "17", {}},
                                                 {"CONTROL CHANNEL", "0", {}},
                                                 {"CONTROL CHANNEL", "1x", {}},
                                                 {"CONTROL CHANNEL", " 16 ", {}},
                                                 {"UPPER CHANNEL", "2", {}},
                                                 {"LOWER CHANNEL", "3", {}},
                                                 {"Check the LPF cutoff", "y", {}},
                                                 {"Press Enter when", "", {}},
                                                 {"Did the sound", "", {}},
                                                 {"Did the sound", "maybe", {}},
                                                 {"Did the sound", "Y", {}},
                                                 {"Did the sound", "Yes", {}}},
                                                noToneB,
                                                noPatches,
                                                noListening}));
            THEN("the right ones are used")
            {
                CHECK(ending == Ending::complete);
                CHECK(bench.terminal.steps.empty());
                CHECK(bench.sent() == allOf({sysExMoves(cutoffA, 16), nrpnMoves(0, {16, 6})}));
            }
        }
    }
}

SCENARIO("A port that cannot be opened ends the check with its report", "[RQ-MID-010]")
{
    GIVEN("a port that another program uses")
    {
        const bool isInput = GENERATE(true, false);
        CheckBench bench;
        if (isInput)
            bench.ports.refuseInput(CheckBench::port.identifier, midi::FailureReason::refused);
        else
            bench.ports.refuseOutput(CheckBench::port.identifier, midi::FailureReason::refused);

        WHEN("it is chosen")
        {
            const auto ending = bench.run(choices());
            THEN("its name is told, nothing is sent, and the report has its summary")
            {
                const std::string text = isInput ? "The input \"MIDI Interface\" cannot be opened"
                                                 : "The output \"MIDI Interface\" cannot be opened";
                CHECK(ending == Ending::portFailure);
                CHECK(bench.wasShown(text));
                CHECK_FALSE(bench.reported(text).empty());
                CHECK(bench.sent().empty());
                CHECK(hasSummary(bench));
            }
        }
    }
    GIVEN("a system without any output")
    {
        CheckBench bench;
        bench.ports.removeOutput(CheckBench::port.identifier);

        WHEN("the check runs")
        {
            const auto ending = bench.run({{"Number of the MIDI input", "1", {}}});
            THEN("it says so and ends")
            {
                CHECK(ending == Ending::portFailure);
                CHECK(bench.wasShown("There is no MIDI output"));
                CHECK(hasSummary(bench));
            }
        }
    }
}

SCENARIO("A port that disappears ends the check with its report", "[RQ-MID-010][DEC-MID-002]")
{
    GIVEN("a check in progress")
    {
        CheckBench bench;
        const auto& identifier = CheckBench::port.identifier;

        WHEN("the output is unplugged while the program waits for an answer")
        {
            const auto ending = bench.run(join({choices(),
                                                {{"Press Enter when", "", {}},
                                                 {"Did the sound", std::nullopt, [&] { bench.ports.removeOutput(identifier); }}}}));
            THEN("the program ends without the answer")
            {
                CHECK(ending == Ending::portFailure);
                CHECK(bench.wasShown("The output \"MIDI Interface\" has been disconnected"));
                CHECK(hasSummary(bench));
            }
        }
        WHEN("the input is unplugged while the program listens")
        {
            const auto ending = bench.run(join({choices(),
                                                toneAnswers("y", {"y"}),
                                                noToneB,
                                                noPatches,
                                                {{"Listen to the JX-10", "y", {}},
                                                 {"How many seconds", "0", [&] { bench.ports.removeInput(identifier); }}}}));
            THEN("the program ends")
            {
                CHECK(ending == Ending::portFailure);
                CHECK(bench.wasShown("The input \"MIDI Interface\" has been disconnected"));
                CHECK(hasSummary(bench));
            }
        }
        WHEN("the sending fails in the editing session")
        {
            bench.ports.failSending(identifier);
            const auto ending = bench.run(join({choices(), {{"Press Enter when", "", {}}}}));
            THEN("the program ends, and the failed message is reported")
            {
                CHECK(ending == Ending::portFailure);
                CHECK(bench.wasShown("The output \"MIDI Interface\" has been disconnected"));
                CHECK(bench.reported("not sent").size() == 1);
                CHECK(hasSummary(bench));
            }
        }
        WHEN("the sending fails in the other NRPN ways")
        {
            const auto ending = bench.run(join({choices(),
                                                toneAnswers("y", {}),
                                                {{"Did the sound", "n", {}},
                                                 {"LPF Cutoff = 127", std::nullopt, [&] { bench.ports.failSending(identifier); }}}}));
            THEN("the program ends")
            {
                CHECK(ending == Ending::portFailure);
                CHECK(bench.wasShown("The output \"MIDI Interface\" has been disconnected"));
                CHECK(hasSummary(bench));
            }
        }
        WHEN("a sending does not return")
        {
            bench.ports.blockSending(identifier);
            const auto ending = bench.run(join({choices(), {{"Press Enter when", "", {}}}}));
            THEN("the program does not wait for ever")
            {
                CHECK(ending == Ending::portFailure);
                CHECK(bench.wasShown("has not left"));
                CHECK(hasSummary(bench));
            }
        }
    }
}

SCENARIO("The user can stop at every question", "[RQ-MID-010]")
{
    GIVEN("the questions of a check with both Tones, all the NRPN ways and the listening step")
    {
        const auto whole = join({choices(),
                                 toneAnswers("n", {"n", "n", "n", "n", "n", "n"}),
                                 {{"Check Tone B too", "y", {}}},
                                 toneAnswers("n", {"y"}),
                                 noPatches,
                                 {{"Listen to the JX-10", "y", {}}, {"How many seconds", "1", {}}}});
        const auto last = GENERATE_COPY(range(std::size_t{0}, whole.size()));
        CheckBench bench;

        WHEN("q is typed at one of them")
        {
            Steps steps(whole.begin(), whole.begin() + static_cast<std::ptrdiff_t>(last) + 1);
            steps.back().answer = GENERATE("q", "Q");
            const auto ending = bench.run(steps);
            THEN("the check ends there, with its summary")
            {
                CHECK(ending == Ending::stoppedByUser);
                CHECK(bench.terminal.steps.empty());
                CHECK(hasSummary(bench));
            }
        }
    }
    GIVEN("an input that ends")
    {
        CheckBench bench;
        bench.terminal.isEnded = true;

        WHEN("the check runs")
        {
            const auto ending = bench.run({{"Number of the MIDI input", "1", {}}});
            THEN("it ends as if the user had stopped it")
            {
                CHECK(ending == Ending::stoppedByUser);
                CHECK(hasSummary(bench));
            }
        }
    }
}

SCENARIO("The user is told what happens to the sound", "[RQ-MID-002]")
{
    GIVEN("a check that is stopped at the first question")
    {
        CheckBench bench;

        WHEN("it ends")
        {
            const auto ending = bench.run({{"Number of the MIDI input", "q", {}}});
            const auto& shown = bench.terminal.shown;
            const auto positionOf = [&](const std::string& text)
            {
                return std::ranges::find_if(shown, [&](const std::string& line) { return line.find(text) != std::string::npos; })
                       - shown.begin();
            };
            THEN("the warning about WRITE and the menus came before the question, and the way to restore the sound after it")
            {
                const auto question = positionOf("Number of the MIDI input");
                CHECK(ending == Ending::stoppedByUser);
                CHECK(positionOf("press WRITE") < question);
                CHECK(positionOf("21 SYSTEM EXCLUSIVE") < question);
                CHECK(positionOf("22 SYSEX APR") < question);
                CHECK(positionOf("23 SYSEX IPR") < question);
                CHECK(positionOf("17 TONE CC") < question);
                CHECK(positionOf("choose the Patch again") > question);
                CHECK(bench.wasShown("SuperJX does not know"));
            }
        }
    }
}
