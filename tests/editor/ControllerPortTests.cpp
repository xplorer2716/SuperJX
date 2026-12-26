// SPDX-License-Identifier: AGPL-3.0-or-later
#include "SoundMessages.hpp"
#include "editor/EditorSession.hpp"
#include "midi/SimulatedPorts.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <chrono>
#include <memory>
#include <thread>
#include <utility>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::tests;

namespace
{

using Messages = std::vector<midi::Bytes>;

const midi::PortInfo synthInput{"in-1", "JX-10 IN"};
const midi::PortInfo keyboard{"in-2", "Keyboard"};
const midi::PortInfo synthOutput{"out-1", "JX-10 OUT"};
const midi::PortInfo otherOutput{"out-2", "Other"};
const midi::Bytes noteOn{0x90, 60, 100};
const midi::Bytes allNotesOff{0xB0, 123, 0};
constexpr std::chrono::seconds timeLimit{10};
// Pause that no test waits for
constexpr std::chrono::minutes longDelay{5};

/// Observer that keeps the failures (RQ-MID-010).
struct Recorder final : SessionObserver
{
    void soundChanged(const SoundChange&) override {}
    void portFailed(PortDirection direction, const midi::PortFailure& failure) override { failures.emplace_back(direction, failure); }

    std::vector<std::pair<PortDirection, midi::PortFailure>> failures;
};

/// Session with its three ports open (RQ-STA-001).
struct Bench
{
    midi::SimulatedPorts ports;
    Recorder recorder;
    std::unique_ptr<EditorSession> session;

    Bench()
    {
        ports.addInput(synthInput);
        ports.addInput(keyboard);
        ports.addOutput(synthOutput);
        ports.addOutput(otherOutput);
        session = std::make_unique<EditorSession>(jx10::ParameterSet::vecoven3(), ports, recorder, [] {});
        session->chooseInput(synthInput.identifier);
        session->chooseController(keyboard.identifier);
        session->chooseOutput(synthOutput.identifier);
    }

    /// Receives a message on the controller input (RQ-STA-005).
    void play(const midi::Bytes& message) { REQUIRE(ports.receive(keyboard.identifier, message)); }
};

} // namespace

SCENARIO("Three ports are open at the same time", "[RQ-STA-001][RQ-STA-005][RQ-MID-010]")
{
    GIVEN("a session with its three ports")
    {
        Bench bench;
        THEN("all three are open, and the controller input is known")
        {
            CHECK(bench.ports.isInputOpen(synthInput.identifier));
            CHECK(bench.ports.isInputOpen(keyboard.identifier));
            CHECK(bench.ports.isOutputOpen(synthOutput.identifier));
            CHECK(bench.session->controller() == keyboard);
        }
        WHEN("a note arrives on the controller input")
        {
            bench.play(noteOn);
            THEN("it leaves without the message thread")
            {
                REQUIRE(bench.ports.waitUntilSent(synthOutput.identifier, 1, timeLimit));
                CHECK(bench.ports.sent(synthOutput.identifier) == Messages{noteOn});
            }
        }
        WHEN("a note arrives from the synthesizer")
        {
            REQUIRE(bench.ports.receive(synthInput.identifier, noteOn));
            bench.play({0xF8});
            THEN("it is not sent back")
            {
                REQUIRE(bench.ports.waitUntilSent(synthOutput.identifier, 1, timeLimit));
                CHECK(bench.ports.sent(synthOutput.identifier) == Messages{{0xF8}});
            }
        }
        WHEN("the controller input is closed")
        {
            bench.session->closeController();
            THEN("the ports of the synthesizer stay open")
            {
                CHECK_FALSE(bench.ports.isInputOpen(keyboard.identifier));
                CHECK(bench.session->controller() == std::nullopt);
                CHECK(bench.ports.isInputOpen(synthInput.identifier));
                CHECK(bench.ports.isOutputOpen(synthOutput.identifier));
            }
        }
        WHEN("the controller disappears, or refuses to open")
        {
            bench.ports.removeInput(keyboard.identifier);
            bench.session->chooseController(keyboard.identifier);
            THEN("both failures are told, and the others go on")
            {
                using Failures = std::vector<std::pair<PortDirection, midi::PortFailure>>;
                CHECK(bench.recorder.failures
                      == Failures{{PortDirection::controller, {keyboard, midi::FailureReason::disconnected}},
                                  {PortDirection::controller, {{keyboard.identifier, {}}, midi::FailureReason::notFound}}});
                CHECK(bench.session->controller() == std::nullopt);
                CHECK(bench.ports.isInputOpen(synthInput.identifier));
            }
        }
    }
}

SCENARIO("A change of the controller leaves as soon as it is applied", "[RQ-STA-007][RQ-STA-020][RQ-STA-021][DEC-STA-008]")
{
    GIVEN("a session whose sending thread sleeps, and controller 20 assigned to \"LPF Cutoff\" of Tone A")
    {
        Bench bench;
        const auto all = soundChoices(jx10::ParameterSet::vecoven3());
        bench.session->assignControllers({{*std::ranges::find(all, "a.tone.vcf.cutoff", &SoundChoice::identifier), 20}});
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        WHEN("the change arrives by SysEx, by NRPN or by the assigned controller, then is applied")
        {
            const auto messages = GENERATE(Messages{ipr(cutoffA, 64)}, Messages{{0xB0, 99, 0}, {0xB0, 98, 23}, {0xB0, 6, 64}},
                                           Messages{{0xB0, 20, 64}});
            for (const auto& message : messages)
                bench.play(message);
            bench.session->dispatch();
            THEN("it leaves without anything else")
            {
                REQUIRE(bench.ports.waitUntilSent(synthOutput.identifier, 1, std::chrono::seconds(2)));
                CHECK(bench.ports.sent(synthOutput.identifier) == Messages{ipr(cutoffA, 64)});
            }
        }
    }
}

SCENARIO("A controller input that does not open holds no note", "[RQ-STA-003][RQ-STA-012]")
{
    GIVEN("a session whose notes are to be released, and a controller that refuses to open")
    {
        Bench bench;
        bench.session->closeController();
        bench.session->setNoteRelease(true);
        bench.ports.refuseInput(keyboard.identifier, midi::FailureReason::refused);
        bench.session->chooseController(keyboard.identifier);
        REQUIRE(bench.session->change(cutoffA, 1, Origin::user));
        THEN("nothing leaves for it")
        {
            REQUIRE(bench.ports.waitUntilSent(synthOutput.identifier, 1, timeLimit));
            CHECK(bench.ports.sent(synthOutput.identifier) == Messages{ipr(cutoffA, 1)});
        }
    }
}

SCENARIO("The held notes are released by the output that has them", "[RQ-STA-012][DEC-STA-015]")
{
    GIVEN("a session whose notes are to be released, with a change that waits")
    {
        Bench bench;
        bench.session->setNoteRelease(true);
        bench.session->setDelay(longDelay);
        REQUIRE(bench.session->change(cutoffA, 1, Origin::user));
        REQUIRE(bench.ports.waitUntilSent(synthOutput.identifier, 1, timeLimit));
        REQUIRE(bench.session->change(cutoffA, 2, Origin::user));
        const auto afterTheChange = [&]
        {
            auto sent = bench.ports.sent(synthOutput.identifier);
            sent.erase(sent.begin());
            return sent;
        };
        WHEN("the session ends")
        {
            bench.session.reset();
            THEN("\"all notes off\" left before, and the change did not")
            {
                CHECK(afterTheChange() == Messages{allNotesOff});
            }
        }
        WHEN("another output is chosen")
        {
            bench.session->chooseOutput(otherOutput.identifier);
            THEN("it left by the earlier one alone")
            {
                CHECK(afterTheChange() == Messages{allNotesOff});
                CHECK(bench.ports.sent(otherOutput.identifier).empty());
            }
        }
        WHEN("the controller disappears")
        {
            bench.ports.removeInput(keyboard.identifier);
            THEN("it leaves")
            {
                REQUIRE(bench.ports.waitUntilSent(synthOutput.identifier, 2, timeLimit));
                CHECK(afterTheChange() == Messages{allNotesOff});
            }
        }
        WHEN("the output disappears")
        {
            bench.ports.removeOutput(synthOutput.identifier);
            THEN("the session goes on without it")
            {
                CHECK(bench.session->output() == std::nullopt);
                CHECK(afterTheChange().empty());
            }
        }
    }
    GIVEN("the option off")
    {
        Bench bench;
        bench.session.reset();
        THEN("nothing leaves at the end")
        {
            CHECK(bench.ports.sent(synthOutput.identifier).empty());
        }
    }
    GIVEN("an output that blocks")
    {
        Bench bench;
        bench.ports.blockSending(synthOutput.identifier);
        bench.play(noteOn);
        REQUIRE(bench.ports.waitUntilSendBlocked(synthOutput.identifier, timeLimit));
        bench.play(noteOn);
        WHEN("it is released while the session closes it")
        {
            std::thread release(
                [&]
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(300));
                    bench.ports.releaseSending(synthOutput.identifier);
                });
            bench.session->closeOutput();
            release.join();
            THEN("the wait has ended, and what still waited is lost")
            {
                CHECK(bench.ports.sent(synthOutput.identifier).size() == 1);
            }
        }
    }
}

SCENARIO("A played note leaves within 5 ms while changes wait", "[RQ-STA-015]")
{
    GIVEN("100 changes that wait")
    {
        constexpr std::size_t noteCount = 1000;
        constexpr std::chrono::milliseconds longest{5};
        Bench bench;
        bench.session->setDelay(longDelay);
        for (int value = 0; value < 2; ++value)
            for (int number = 1; number <= 50; ++number)
                REQUIRE(bench.session->change({value == 0 ? Target::toneA : Target::toneB, number}, 9, Origin::user));
        REQUIRE(bench.ports.waitUntilSent(synthOutput.identifier, 1, timeLimit));
        WHEN("1000 notes arrive")
        {
            std::vector<midi::Duration> times;
            Messages expected;
            for (std::size_t count = 0; count < noteCount; ++count)
            {
                const midi::Bytes note{0x90, static_cast<std::uint8_t>(count % 128), 100};
                const auto before = midi::Clock::now();
                bench.play(note);
                REQUIRE(bench.ports.waitUntilSent(synthOutput.identifier, count + 2, timeLimit));
                times.push_back(midi::Clock::now() - before);
                expected.push_back(note);
            }
            THEN("99 % leave in time, all in their order")
            {
                std::ranges::sort(times);
                CHECK(times[noteCount * 99 / 100 - 1] <= longest);
                auto sent = bench.ports.sent(synthOutput.identifier);
                sent.erase(sent.begin());
                CHECK(sent == expected);
            }
        }
    }
}
