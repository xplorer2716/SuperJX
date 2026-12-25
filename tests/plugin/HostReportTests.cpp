// SPDX-License-Identifier: AGPL-3.0-or-later
#include "HostBench.hpp"
#include "plugin/Processor.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <string>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::plugin;
using namespace superjx::tests;
using namespace std::chrono_literals;

namespace
{

using Calls = std::vector<std::string>;

/// SysEx number of a parameter (RQ-PRM-001).
ParameterId numberOf(Target target, const char* identifier)
{
    return {target, jx10::ParameterSet::vecoven3().find(identifier)->sysexNumber};
}

constexpr auto resonance = "a.tone.vcf.resonance";

} // namespace

SCENARIO("The host is given the changes of the synthesizer and of the user", "[RQ-DAW-005][RQ-MID-008][DEC-DAW-010]")
{
    GIVEN("a plugin with an open input")
    {
        HostBench bench;
        bench.relay.choosePort(PortDirection::input, hostInput.identifier);
        auto& session = bench.relay.session();

        WHEN("the synthesizer gives a value of Tone A")
        {
            bench.receive(ipr(resonanceA, 64));
            THEN("the host is given it once, between a start and an end of gesture")
            {
                CHECK(bench.host.calls == Calls{"begin A Resonance", "A Resonance=50", "end A Resonance"});
                CHECK(bench.modifiedCount == 0);
            }
        }
        WHEN("the user changes a value with the A+B link on")
        {
            session.setLink(true);
            REQUIRE(session.change(resonanceA, 64, Origin::user));
            THEN("the host is given that of both Tones")
            {
                CHECK(bench.host.calls
                      == Calls{"begin A Resonance", "A Resonance=50", "end A Resonance", "begin B Resonance", "B Resonance=50",
                               "end B Resonance"});
            }
        }
        WHEN("the user chooses the key modes that use two numbers, and the bend range of 12 semitones")
        {
            session.chooseKeyMode(KeyMode::tVoice);
            session.chooseKeyMode(KeyMode::split);
            REQUIRE(session.chooseBendRange(12));
            THEN("the host is given one value for each choice")
            {
                CHECK(bench.host.calls
                      == Calls{"begin Key Mode", "Key Mode=T-Voice", "end Key Mode", "begin Key Mode", "Key Mode=Split",
                               "end Key Mode", "begin Bend Range", "Bend Range=12", "end Bend Range"});
            }
        }
        WHEN("a negative shift is received")
        {
            bench.receive(ipr(numberOf(Target::patch, "patch.upper.chromaticShift"), 127));
            THEN("the host is given its place among the shifts")
            {
                REQUIRE(bench.host.calls.size() == 3);
                CHECK(bench.host.calls[1].ends_with("=-1"));
            }
        }
        WHEN("the host changes a value")
        {
            bench.hostSets(resonance, 64);
            bench.host.calls.clear();
            session.readHostChanges();
            THEN("it is applied and not given back")
            {
                CHECK(session.value(resonanceA) == 64);
                CHECK(bench.host.calls.empty());
                CHECK(bench.modifiedCount == 0);
            }
        }
    }
}

SCENARIO("The echo of the host is ignored", "[RQ-DAW-005][RQ-MID-008][DEC-DAW-010]")
{
    GIVEN("an open input and output, and values 10, 20 and 30 received from the synthesizer")
    {
        HostBench bench;
        bench.relay.choosePort(PortDirection::input, hostInput.identifier);
        auto& session = bench.relay.session();
        for (const int value : {10, 20, 30})
            bench.receive(ipr(resonanceA, value));

        WHEN("the host gives them back later, with an open output")
        {
            bench.relay.choosePort(PortDirection::output, hostOutput.identifier);
            for (const int value : {10, 20, 30})
            {
                bench.hostSets(resonance, value);
                std::this_thread::sleep_for(50ms); // Longer than the time between two readings
            }
            bench.hostSets("b.tone.vcf.resonance", 1);
            REQUIRE(bench.ports.waitUntilSent(hostOutput.identifier, 1, timeLimit));
            THEN("the value stays 30 and nothing is sent for it")
            {
                CHECK(session.value(resonanceA) == 30);
                CHECK(bench.ports.sent(hostOutput.identifier) == std::vector<midi::Bytes>{ipr(resonanceB, 1)});
            }
        }
        WHEN("the host sets another value during this second")
        {
            bench.now += 500ms;
            bench.hostSets(resonance, 25);
            session.readHostChanges();
            THEN("it is applied")
            {
                CHECK(session.value(resonanceA) == 25);
            }
        }
        WHEN("the host sets one of these values after this second")
        {
            bench.now += 1001ms;
            session.readHostChanges();
            bench.hostSets(resonance, 20);
            session.readHostChanges();
            THEN("it is applied")
            {
                CHECK(session.value(resonanceA) == 20);
            }
        }
        WHEN("the echo is read late, since the previous message was blocked")
        {
            bench.hostSets(resonance, 20);
            bench.now += 5s;
            session.readHostChanges();
            THEN("it is still an echo")
            {
                CHECK(session.value(resonanceA) == 30);
            }
        }
        WHEN("the synthesizer gives an earlier value again while its echo comes back")
        {
            bench.hostSets(resonance, 10);
            bench.host.calls.clear();
            bench.receive(ipr(resonanceA, 10));
            THEN("the host is given it, since the echo of the last one is still to come")
            {
                CHECK(std::ranges::count(bench.host.calls, "begin A Resonance") == 1);
            }
        }
    }
    GIVEN("a raw value between two steps received from the synthesizer")
    {
        HostBench bench;
        bench.relay.choosePort(PortDirection::input, hostInput.identifier);
        auto& session = bench.relay.session();
        const auto range = numberOf(Target::toneA, "tone.dco1.range");
        bench.receive(ipr(range, 0x55));
        bench.receive(ipr(resonanceA, 1));
        WHEN("the host gives its step back")
        {
            bench.hostSets("a.tone.dco1.range", 2);
            session.readHostChanges();
            THEN("the raw value is unchanged")
            {
                CHECK(session.value(range) == 0x55);
            }
        }
        WHEN("another raw value of the same step is received")
        {
            bench.host.calls.clear();
            bench.receive(ipr(range, 0x56));
            THEN("the host is given no value, but the sound has changed")
            {
                CHECK(bench.host.calls.empty());
                CHECK(bench.modifiedCount == 1);
            }
        }
    }
}

SCENARIO("The project is modified by what has no parameter", "[RQ-DAW-005][DEC-DAW-010]")
{
    GIVEN("a plugin and its host")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        Processor processor;
        RecordingHost host;
        processor.addListener(&host);
        auto& session = processor.sessionRelay().session();

        WHEN("a Tone is renamed")
        {
            REQUIRE(session.setName(Target::toneA, "STRINGS"));
            THEN("the host is told that the project is modified")
            {
                CHECK(host.calls == Calls{"modified"});
            }
        }
        WHEN("a Tone number is changed")
        {
            REQUIRE(session.change(numberOf(Target::patch, "patch.upper.toneNumber"), 5, Origin::user));
            THEN("the host is told that the project is modified")
            {
                CHECK(host.calls == Calls{"modified"});
            }
        }
        WHEN("a parameter is changed")
        {
            REQUIRE(session.change(resonanceA, 64, Origin::user));
            THEN("the host is given its value only")
            {
                CHECK(host.calls == Calls{"begin A Resonance", "A Resonance=50", "end A Resonance"});
            }
        }
        processor.removeListener(&host);
    }
}
