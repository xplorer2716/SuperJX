// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PendingMessages.hpp"
#include "editor/SoundMessages.hpp"
#include "midi/SimulatedPorts.hpp"
#include "plugin/SessionRelay.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <chrono>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::plugin;
using namespace superjx::tests;

namespace
{

const midi::PortInfo input{"in-1", "JX-10 IN"};
const midi::PortInfo keyboard{"in-2", "Keyboard"};
const midi::PortInfo output{"out-1", "JX-10 OUT"};
constexpr std::chrono::seconds timeLimit{5};

/// Relay with simulated ports, and what it has told of the choices (RQ-STA-001).
struct Bench
{
    const juce::ScopedJuceInitialiser_GUI gui;
    midi::SimulatedPorts ports;
    std::unique_ptr<SessionRelay> relay;
    int choices = 0;

    Bench()
    {
        ports.addInput(input);
        ports.addInput(keyboard);
        ports.addOutput(output);
        relay = std::make_unique<SessionRelay>(jx10::ParameterSet::vecoven3(), ports);
        relay->onChoice([this] { ++choices; });
    }

    /// Settings of both sides with the three ports (RQ-STA-001).
    static MidiSettings midiSettings() { return {input, output, 5, Transport::sysEx, midi::defaultDelay}; }
    static ControllerSettings controllerSettings() { return {keyboard, 3, true, {{"a.tone.vcf.cutoff", 20}}}; }
};

} // namespace

SCENARIO("The settings of both sides are accepted together", "[RQ-STA-001][RQ-STA-009][RQ-STA-012][DEC-STA-013][DEC-STA-014]")
{
    GIVEN("a relay without any port")
    {
        Bench bench;
        WHEN("the settings are accepted")
        {
            REQUIRE(bench.relay->accept(Bench::midiSettings(), Bench::controllerSettings()));
            REQUIRE(bench.ports.waitUntilSent(output.identifier, 2, timeLimit)); // the first Patch, after the held notes (RQ-SYC-009, RQ-STA-012)
            THEN("the three ports are open, everything is used, and one choice is told")
            {
                CHECK(bench.ports.sent(output.identifier).at(0) == midi::Bytes{0xB2, 123, 0});
                CHECK(bench.ports.sent(output.identifier).at(1) == midi::Bytes{0xC4, 0});
                CHECK(bench.choices == 1);
                CHECK(bench.relay->settings() == Bench::midiSettings());
                CHECK(bench.relay->controllerSettings() == Bench::controllerSettings());
                CHECK(bench.relay->portState(PortDirection::controller) == PortState{PortStatus::open, keyboard});
                CHECK(bench.relay->portState(PortDirection::input) == PortState{PortStatus::open, input});
                REQUIRE(bench.ports.receive(keyboard.identifier, midi::Bytes{0x90, 60, 100}));
                REQUIRE(bench.ports.receive(keyboard.identifier, midi::Bytes{0xB0, 20, 64}));
                REQUIRE(bench.ports.waitUntilSent(output.identifier, 3, timeLimit));
                CHECK(bench.ports.sent(output.identifier).at(2) == midi::Bytes{0x92, 60, 100});
                runPendingMessages();
                CHECK(bench.relay->session().value(cutoffA) == 64);
            }
            AND_WHEN("one assignment changes while a change waits")
            {
                bench.ports.blockSending(output.identifier);
                REQUIRE(bench.relay->session().change(resonanceB, 1, Origin::user));
                REQUIRE(bench.ports.waitUntilSendBlocked(output.identifier, timeLimit));
                REQUIRE(bench.relay->session().change(cutoffA, 2, Origin::user));
                auto changed = Bench::controllerSettings();
                changed.assignments = {{"b.tone.vcf.cutoff", 21}};
                const bool isAccepted = bench.relay->accept(Bench::midiSettings(), changed);
                bench.ports.releaseSending(output.identifier);
                THEN("no port was closed, and the change leaves")
                {
                    CHECK(isAccepted);
                    REQUIRE(bench.ports.waitUntilSent(output.identifier, 4, timeLimit));
                    CHECK(bench.ports.sent(output.identifier).back() == ipr(cutoffA, 2, 4));
                    CHECK(bench.relay->controllerSettings() == changed);
                }
            }
            AND_WHEN("both inputs are exchanged")
            {
                auto midi = Bench::midiSettings();
                auto controller = Bench::controllerSettings();
                std::swap(midi.input, controller.port);
                REQUIRE(bench.relay->accept(midi, controller));
                THEN("both are open")
                {
                    CHECK(bench.relay->portState(PortDirection::input) == PortState{PortStatus::open, keyboard});
                    CHECK(bench.relay->portState(PortDirection::controller) == PortState{PortStatus::open, input});
                }
            }
            AND_WHEN("no controller input is accepted")
            {
                REQUIRE(bench.relay->accept(Bench::midiSettings(), {}));
                THEN("it is closed, and the ports of the synthesizer stay open")
                {
                    CHECK(bench.relay->portState(PortDirection::controller) == PortState{});
                    CHECK(bench.relay->portState(PortDirection::input).status == PortStatus::open);
                    CHECK(bench.relay->controllerSettings() == ControllerSettings{});
                }
            }
        }
    }
}

SCENARIO("Both inputs do not share a port", "[RQ-STA-002]")
{
    GIVEN("a relay whose three ports are open")
    {
        Bench bench;
        REQUIRE(bench.relay->accept(Bench::midiSettings(), Bench::controllerSettings()));
        WHEN("the same port is accepted for both inputs")
        {
            auto controller = Bench::controllerSettings();
            controller.port = input;
            controller.playingChannel = 9;
            const bool isAccepted = bench.relay->accept(Bench::midiSettings(), controller);
            THEN("the settings are refused as a whole")
            {
                CHECK_FALSE(isAccepted);
                CHECK(bench.choices == 1);
                CHECK(bench.relay->controllerSettings() == Bench::controllerSettings());
                CHECK(bench.relay->portState(PortDirection::controller).status == PortStatus::open);
            }
        }
        WHEN("the port of the controller is chosen for the synthesizer, or the reverse")
        {
            const bool isSynth = GENERATE(true, false);
            const auto direction = isSynth ? PortDirection::input : PortDirection::controller;
            const auto& other = isSynth ? keyboard : input;
            CHECK(bench.relay->isUsedByOtherInput(direction, other.identifier));
            CHECK_FALSE(bench.relay->isUsedByOtherInput(PortDirection::output, output.identifier));
            const bool isChosen = bench.relay->choosePort(direction, other.identifier);
            THEN("the ports in use do not change")
            {
                CHECK_FALSE(isChosen);
                CHECK(bench.relay->portState(PortDirection::input) == PortState{PortStatus::open, input});
                CHECK(bench.relay->portState(PortDirection::controller) == PortState{PortStatus::open, keyboard});
            }
        }
    }
    GIVEN("saved settings whose two inputs lead to the same port by their name")
    {
        Bench bench;
        const midi::PortInfo sameName{"earlier", input.name};
        auto controller = Bench::controllerSettings();
        controller.port = sameName;
        bench.relay->applySettings(Bench::midiSettings());
        bench.relay->applyController(controller);
        THEN("the synthesizer input is open, and the controller input has failed with its name")
        {
            CHECK(bench.relay->portState(PortDirection::input) == PortState{PortStatus::open, input});
            CHECK(bench.relay->portState(PortDirection::controller) == PortState{PortStatus::failed, sameName});
            CHECK(bench.relay->failure(PortDirection::controller) == midi::PortFailure{sameName, midi::FailureReason::alreadyUsed});
            CHECK(bench.relay->controllerSettings().port == sameName);
            CHECK(bench.choices == 0);
        }
    }
}

SCENARIO("The failure of the controller input is known", "[RQ-STA-001][RQ-MID-010]")
{
    GIVEN("a relay with a controller input")
    {
        Bench bench;
        bench.relay->applyController(Bench::controllerSettings());
        CHECK_FALSE(bench.relay->failure(PortDirection::controller));
        WHEN("it disappears")
        {
            bench.ports.removeInput(keyboard.identifier);
            THEN("its name and the reason are kept, and it stays chosen")
            {
                CHECK(bench.relay->failure(PortDirection::controller) == midi::PortFailure{keyboard, midi::FailureReason::disconnected});
                CHECK(bench.relay->controllerSettings().port == keyboard);
            }
            AND_WHEN("it comes back, and the same settings are accepted")
            {
                bench.ports.addInput(keyboard);
                REQUIRE(bench.relay->accept(MidiSettings{}, Bench::controllerSettings()));
                THEN("it is opened again")
                {
                    CHECK(bench.relay->portState(PortDirection::controller).status == PortStatus::open);
                }
            }
        }
    }
    GIVEN("a project saved with a controller input open")
    {
        Bench bench;
        REQUIRE(bench.relay->accept(Bench::midiSettings(), Bench::controllerSettings()));
        THEN("nothing of the controller is in its text")
        {
            const auto text = bench.relay->projectText();
            CHECK(text.find("Keyboard") == std::string::npos);
            CHECK(text.find("controller") == std::string::npos);
        }
    }
}

SCENARIO("A controller input found by its name is the one that is chosen", "[RQ-STA-003][RQ-STA-001][DEC-STA-013]")
{
    GIVEN("saved settings whose controller has another identifier now")
    {
        Bench bench;
        auto saved = Bench::controllerSettings();
        saved.port = midi::PortInfo{"earlier", keyboard.name};
        bench.relay->applySettings(Bench::midiSettings());
        bench.relay->applyController(saved);
        THEN("its port is open and chosen, and nothing was sent")
        {
            CHECK(bench.relay->portState(PortDirection::controller) == PortState{PortStatus::open, keyboard});
            CHECK(bench.relay->controllerSettings() == Bench::controllerSettings());
            CHECK(bench.ports.sent(output.identifier).empty());
        }
        WHEN("the settings are accepted as they are")
        {
            REQUIRE(bench.relay->accept(bench.relay->settings(), bench.relay->controllerSettings()));
            THEN("it stays open, and no note was released")
            {
                CHECK(bench.relay->portState(PortDirection::controller).status == PortStatus::open);
                CHECK(bench.ports.sent(output.identifier).empty());
            }
        }
    }
    GIVEN("saved settings whose controller refuses to open")
    {
        Bench bench;
        bench.ports.refuseInput(keyboard.identifier, midi::FailureReason::refused);
        bench.relay->applySettings(Bench::midiSettings());
        bench.relay->applyController(Bench::controllerSettings());
        REQUIRE(bench.relay->session().change(cutoffA, 1, Origin::user));
        THEN("nothing was sent at the start")
        {
            REQUIRE(bench.ports.waitUntilSent(output.identifier, 1, timeLimit));
            CHECK(bench.ports.sent(output.identifier).front() == ipr(cutoffA, 1, 4));
        }
    }
}

SCENARIO("The user is warned of what a controller cannot send by NRPN", "[RQ-GUI-021][RQ-STA-020]")
{
    GIVEN("NRPN chosen, and a controller input")
    {
        Bench bench;
        auto settings = Bench::midiSettings();
        settings.transport = Transport::nrpn;
        bench.relay->applySettings(settings); // no Patch is then loaded (RQ-SYC-009)
        REQUIRE(bench.relay->accept(settings, Bench::controllerSettings()));
        WHEN("a whole Tone or a Patch parameter arrives on it")
        {
            const bool isWhole = GENERATE(true, false);
            REQUIRE(bench.ports.receive(keyboard.identifier, isWhole ? apr(Target::toneA, 7, 4) : ipr(portamentoTime, 7, 4)));
            runPendingMessages();
            THEN("its values are shown, the warning is given and nothing leaves")
            {
                CHECK(bench.relay->session().value(isWhole ? cutoffA : portamentoTime) == 7);
                CHECK(bench.relay->isSendingBlocked());
                CHECK(bench.ports.sent(output.identifier).empty());
            }
        }
    }
}
