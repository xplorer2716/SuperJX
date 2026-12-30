// SPDX-License-Identifier: AGPL-3.0-or-later
#include "HostBench.hpp"
#include "plugin/Processor.hpp"
#include "plugin/ProjectState.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <chrono>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::plugin;
using namespace superjx::tests;
using namespace std::chrono_literals;

namespace
{

constexpr ParameterId keyModeExtension{Target::patch, 0x33};
constexpr ParameterId undescribedA{Target::toneA, 0x17};

/// State whose bytes are all different from those of the starting sound (RQ-DAW-006).
ProjectState exampleState()
{
    ProjectState state{SoundValues{}, {hostInput, hostOutput, 5, Transport::nrpn, 40ms}};
    for (const auto& [target, size] : {std::pair{Target::toneA, toneSize}, {Target::toneB, toneSize}, {Target::patch, patchSize}})
        for (std::size_t number = 0; number < size; ++number)
            state.sound[static_cast<std::size_t>(target)].push_back(static_cast<int>(target) + static_cast<int>(number));
    state.sound[static_cast<std::size_t>(Target::toneA)][0x17] = 0x55;
    return state;
}

/// Text with one part replaced (RQ-DAW-012).
std::string replaced(std::string text, const std::string& part, const std::string& by)
{
    const auto place = text.find(part);
    REQUIRE(place != std::string::npos);
    return text.replace(place, part.size(), by);
}

/// Parameters of the ROM. A function, since JUCE, which reads them, is not ready before main() (RQ-DAW-007).
const jx10::ParameterSet& descriptions()
{
    return jx10::ParameterSet::vecoven3();
}

} // namespace

SCENARIO("A project text gives back what was saved", "[RQ-DAW-006][RQ-DAW-007][RQ-SYX-007][DEC-DAW-006]")
{
    GIVEN("a sound with undescribed bytes, and the last two values of the Patch known or not")
    {
        auto state = exampleState();
        if (GENERATE(false, true))
        {
            state.sound[static_cast<std::size_t>(Target::patch)][0x33] = std::nullopt;
            state.sound[static_cast<std::size_t>(Target::patch)][0x34] = std::nullopt;
        }
        WHEN("it is written then read")
        {
            const auto text = toJson(state, descriptions());
            const auto read = projectStateFromJson(text, descriptions());
            THEN("all is identical, in less than 1 KB")
            {
                REQUIRE(std::holds_alternative<ProjectState>(read));
                CHECK(std::get<ProjectState>(read) == state);
                CHECK(text.size() < 1024);
            }
        }
    }
}

SCENARIO("A project text with a fault is refused", "[RQ-DAW-012][DEC-DAW-006]")
{
    const auto whole = toJson(exampleState(), descriptions());
    const auto refusal = [](const std::string& text)
    {
        const auto read = projectStateFromJson(text, descriptions());
        const auto* const found = std::get_if<SettingsRefusal>(&read);
        return found == nullptr ? std::string{} : found->reason;
    };
    GIVEN("a text cut at any place")
    {
        THEN("it is refused")
        {
            for (std::size_t size = 0; size < whole.size(); ++size)
                if (refusal(whole.substr(0, size)).empty())
                    FAIL_CHECK("accepted at " << size);
        }
    }
    GIVEN("a text with one wrong part")
    {
        THEN("the reason names it")
        {
            CHECK(refusal(replaced(whole, "\"format\": 1", "\"format\": 2")) == "the format is that of a later version of SuperJX");
            CHECK(refusal(replaced(whole, descriptions().rom(), "vecoven4")).find("ROM") != std::string::npos);
            CHECK(refusal(replaced(whole, "\"toneA\"", "\"toneC\"")).find("toneA") != std::string::npos);
            CHECK(refusal(replaced(whole, "55", "80")).find("toneA") != std::string::npos);
            CHECK(refusal(replaced(whole, "55", "--")).find("toneA") != std::string::npos);
            CHECK(refusal(replaced(whole, "55", "5G")).find("toneA") != std::string::npos);
            CHECK(refusal(replaced(whole, "55", "")).find("toneA") != std::string::npos);
            CHECK(refusal(replaced(whole, "55", "5555")).find("toneA") != std::string::npos);
            CHECK(refusal(replaced(whole, "\"patch\": \"02", "\"patch\": \"--")).find("patch") != std::string::npos);
            CHECK(refusal(replaced(whole, "\"channel\": 5", "\"channel\": 17")).find("channel") != std::string::npos);
        }
    }
}

SCENARIO("A project keeps the shortest delay offered", "[RQ-DAW-007][RQ-GUI-014]")
{
    GIVEN("a project saved with a delay of 10 ms")
    {
        constexpr std::chrono::milliseconds shortest{10};
        HostBench first;
        first.relay.chooseDelay(shortest);
        const auto text = first.relay.projectText();
        WHEN("a new plugin loads it")
        {
            HostBench second;
            const bool isLoaded = second.relay.loadProject(text);
            THEN("the project is accepted, with this delay")
            {
                CHECK(isLoaded);
                CHECK(second.relay.projectFault().empty());
                CHECK(second.relay.session().delay() == midi::Duration{shortest});
            }
        }
    }
}

SCENARIO("A project is saved and loaded by a new plugin", "[RQ-DAW-006][RQ-DAW-007][DEC-DAW-006]")
{
    GIVEN("a plugin whose sound comes from the synthesizer and from the user")
    {
        HostBench first;
        first.relay.choosePort(PortDirection::input, hostInput.identifier);
        first.receive(apr(Target::toneA, 0x20));
        first.receive(ipr(undescribedA, 0x55));
        first.receive(documentedPatchApr(3));
        REQUIRE_FALSE(first.relay.session().value(keyModeExtension));

        WHEN("a change waits behind a blocked output, and the state is saved")
        {
            first.ports.blockSending(hostOutput.identifier);
            first.relay.choosePort(PortDirection::output, hostOutput.identifier);
            REQUIRE(first.relay.session().change(cutoffA, 1, Origin::user));
            REQUIRE(first.ports.waitUntilSendBlocked(hostOutput.identifier, timeLimit));
            REQUIRE(first.relay.session().change(resonanceA, 64, Origin::user));
            REQUIRE(first.relay.chooseChannel(5));
            const auto text = first.relay.projectText();

            HostBench second;
            if (GENERATE(false, true)) // Sending the sound gives a value to what is unknown (RQ-PAT-004)
                second.ports.removeOutput(hostOutput.identifier);
            const bool isOutputHere = !second.ports.outputs().empty();
            const bool isLoaded = second.relay.loadProject(text);
            THEN("the new plugin has the same sound, the unknown value included if it is not sent")
            {
                REQUIRE(isLoaded);
                CHECK((second.relay.session().sound() == first.relay.session().sound()) == !isOutputHere);
                CHECK(second.relay.session().value(undescribedA) == 0x55);
                CHECK(second.relay.session().value(resonanceA) == 64);
                CHECK(second.relay.session().value(keyModeExtension) == (isOutputHere ? std::optional(0) : std::nullopt));
                CHECK(second.relay.projectFault().empty());
            }
            THEN("its ports and its channel are chosen again")
            {
                CHECK(second.relay.settings() == first.relay.settings());
                CHECK(second.relay.portState(PortDirection::output)
                      == PortState{isOutputHere ? PortStatus::open : PortStatus::failed, hostOutput});
                CHECK(second.relay.session().channel() == 5);
            }
            THEN("its host reads the values of the sound, and the window is told")
            {
                CHECK(second.hosted("a.tone.vcf.resonance")->getCurrentValueAsText() == "50");
                CHECK(second.hosted("b.tone.vcf.resonance")->getCurrentValueAsText() == "00");
                CHECK(second.window.changes.size() == targetCount + (isOutputHere ? 1 : 0));
                CHECK(std::ranges::all_of(second.window.changes,
                                          [](const auto& change) { return change.origin == Origin::project; }));
            }
            first.ports.releaseSending(hostOutput.identifier);
        }
        WHEN("the host has just changed a value that is not read yet")
        {
            first.hostSets("b.tone.vcf.resonance", 7);
            std::string text;
            std::thread([&] { text = first.relay.projectText(); }).join();
            THEN("the state, asked by another thread, holds it")
            {
                const auto read = projectStateFromJson(text, descriptions());
                REQUIRE(std::holds_alternative<ProjectState>(read));
                CHECK(std::get<ProjectState>(read).sound[static_cast<std::size_t>(Target::toneB)][0x23] == 7);
            }
        }
    }
}

SCENARIO("A project replaces what waited", "[RQ-DAW-006][RQ-DAW-012][DEC-DAW-009]")
{
    GIVEN("a plugin with a change of the host that is not read yet")
    {
        HostBench bench;
        const auto text = bench.relay.projectText();
        bench.hostSets("b.tone.vcf.resonance", 7);

        WHEN("a project is loaded")
        {
            REQUIRE(bench.relay.loadProject(text));
            bench.relay.session().readHostChanges();
            THEN("this change is forgotten")
            {
                CHECK(bench.relay.session().value(resonanceB) == startingResonance);
                CHECK(bench.hosted("b.tone.vcf.resonance")->getCurrentValueAsText() == "00");
            }
        }
    }
    GIVEN("a host that gives back the first of two received values")
    {
        HostBench bench;
        bench.relay.choosePort(PortDirection::input, hostInput.identifier);
        bench.receive(ipr(resonanceB, 10));
        bench.receive(ipr(resonanceB, 64));
        const auto text = bench.relay.projectText();
        bench.hostSets("b.tone.vcf.resonance", 10);

        WHEN("a project with the last value is loaded")
        {
            REQUIRE(bench.relay.loadProject(text));
            THEN("the host reads the value of the project")
            {
                CHECK(bench.hosted("b.tone.vcf.resonance")->getCurrentValueAsText() == "50");
            }
        }
    }
    GIVEN("a plugin with a sound and a port")
    {
        HostBench bench;
        bench.relay.choosePort(PortDirection::output, hostOutput.identifier);
        REQUIRE(bench.relay.session().change(resonanceA, 64, Origin::user));
        REQUIRE(bench.ports.waitUntilSent(hostOutput.identifier, 1, timeLimit));
        const auto before = bench.relay.session().sound();
        const auto settings = bench.relay.settings();
        bench.window.changes.clear();

        WHEN("a project that is cut is loaded")
        {
            const auto text = bench.relay.projectText();
            const bool isLoaded = bench.relay.loadProject(text.substr(0, text.size() / 2));
            THEN("nothing changes, nothing is sent, and the reason is kept until a project is accepted")
            {
                CHECK_FALSE(isLoaded);
                CHECK(bench.relay.session().sound() == before);
                CHECK(bench.relay.settings() == settings);
                CHECK(bench.window.changes.empty());
                CHECK(bench.ports.sent(hostOutput.identifier).size() == 1);
                CHECK_FALSE(bench.relay.projectFault().empty());
                CHECK(bench.relay.loadProject(text));
                CHECK(bench.relay.projectFault().empty());
            }
        }
    }
}

SCENARIO("The host saves and loads the state of the plugin", "[RQ-DAW-005][RQ-DAW-006][DEC-DAW-006]")
{
    GIVEN("a plugin with a changed sound and its host")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        Processor first;
        REQUIRE(first.sessionRelay().session().change(resonanceA, 64, Origin::user));
        REQUIRE(first.sessionRelay().session().setName(Target::toneA, "STRINGS"));
        juce::MemoryBlock state;
        first.getStateInformation(state);

        WHEN("a new plugin loads its state")
        {
            Processor second;
            RecordingHost host;
            second.addListener(&host);
            second.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
            second.removeListener(&host);
            THEN("it has the same sound, without telling that the project is modified")
            {
                CHECK(second.sessionRelay().session().sound() == first.sessionRelay().session().sound());
                CHECK(std::ranges::count(host.calls, "modified") == 0);
            }
        }
        WHEN("the user chooses the channel")
        {
            RecordingHost host;
            first.addListener(&host);
            REQUIRE(first.sessionRelay().chooseChannel(5));
            first.removeListener(&host);
            THEN("the host is told that the project is modified")
            {
                CHECK(host.calls == std::vector<std::string>{"modified"});
            }
        }
    }
}
