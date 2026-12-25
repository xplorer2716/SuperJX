// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/SoundMessages.hpp"
#include "midi/SimulatedPorts.hpp"
#include "plugin/HostParameters.hpp"
#include "plugin/SessionRelay.hpp"

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_processors/juce_audio_processors.h>

#include <chrono>
#include <cstdlib>
#include <new>
#include <thread>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::plugin;
using namespace superjx::tests;
using namespace std::chrono_literals;

namespace
{

/// Allocations made by the current thread (RQ-DAW-014).
thread_local std::size_t allocationCount = 0;

/// Memory for the operators below (RQ-DAW-014).
void* allocate(std::size_t size)
{
    ++allocationCount;
    if (void* const memory = std::malloc(size == 0 ? 1 : size))
        return memory;
    throw std::bad_alloc();
}

} // namespace

// RQ-DAW-014: count every allocation of this test program
void* operator new(std::size_t size) { return allocate(size); }
void* operator new[](std::size_t size) { return allocate(size); }
void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete[](void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }
void operator delete[](void* memory, std::size_t) noexcept { std::free(memory); }

namespace
{

const midi::PortInfo output{"out-1", "JX-10 OUT"};
constexpr auto timeLimit = 5s;

/// Listener that records the changes (RQ-DAW-004).
class Recorder final : public RelayListener
{
public:
    // RQ-DAW-004
    void soundChanged(const SoundChange& change) override { changes.push_back(change); }

    // RQ-GUI-012
    void connectionChanged() override {}

    std::vector<SoundChange> changes;
};

/// Parameters of the host and the relay that reads them, with simulated ports (RQ-MID-012, RQ-DAW-004).
struct Bench
{
    const juce::ScopedJuceInitialiser_GUI gui;
    midi::SimulatedPorts ports;
    juce::AudioProcessorGraph processor;
    HostParameters parameters{jx10::ParameterSet::vecoven3(), processor};
    Recorder recorder;
    SessionRelay relay{jx10::ParameterSet::vecoven3(), ports, &parameters};

    /// Adds an output (RQ-MID-012).
    Bench()
    {
        ports.addOutput(output);
        relay.setListener(&recorder);
    }

    /// Sets a parameter as the audio callback of the host does, by its position from 0 (RQ-DAW-004).
    void hostSets(const juce::String& identifier, int position)
    {
        for (const auto& each : parameters.all())
            if (each.hosted->getParameterID() == identifier)
            {
                each.hosted->setValueNotifyingHost(static_cast<float>(position)
                                                   / static_cast<float>(each.hosted->getNumSteps() - 1));
                return;
            }
        FAIL("no parameter " << identifier);
    }

    /// Lets the timers run until the window is told of a change; false after the time limit (DEC-DAW-005).
    bool waitUntilTold()
    {
        const auto end = std::chrono::steady_clock::now() + timeLimit;
        while (recorder.changes.empty() && std::chrono::steady_clock::now() < end)
        {
            std::this_thread::sleep_for(5ms);
            juce::Timer::callPendingTimersSynchronously();
        }
        return !recorder.changes.empty();
    }
};

} // namespace

SCENARIO("A parameter moved by the host reaches the JX-10", "[RQ-DAW-004][RQ-DAW-002][DEC-DAW-005]")
{
    GIVEN("a plugin with an open output and the A+B link on")
    {
        Bench bench;
        bench.relay.choosePort(PortDirection::output, output.identifier);
        bench.relay.session().setLink(true);

        WHEN("the host moves a continuous parameter, one with steps, the key mode and the bend range")
        {
            bench.hostSets("b.tone.vcf.resonance", 80);
            REQUIRE(bench.ports.waitUntilSent(output.identifier, 1, timeLimit));
            bench.hostSets("a.tone.dco1.range", 2);
            REQUIRE(bench.ports.waitUntilSent(output.identifier, 2, timeLimit));
            bench.hostSets("patch.common.keyMode", 5);
            REQUIRE(bench.ports.waitUntilSent(output.identifier, 4, timeLimit));
            bench.hostSets("patch.common.bendRange", 4);
            REQUIRE(bench.ports.waitUntilSent(output.identifier, 5, timeLimit));
            bench.hostSets("patch.upper.chromaticShift", 0);
            REQUIRE(bench.ports.waitUntilSent(output.identifier, 6, timeLimit));
            THEN("the messages of these parameters only are sent, with the values of the JX-10")
            {
                const auto& descriptions = jx10::ParameterSet::vecoven3();
                const auto patch = [&descriptions](const char* identifier)
                { return ParameterId{Target::patch, descriptions.find(identifier)->sysexNumber}; };
                const ParameterId range{Target::toneA, descriptions.find("tone.dco1.range")->sysexNumber};
                CHECK(bench.ports.sent(output.identifier)
                      == std::vector<midi::Bytes>{ipr(resonanceB, 80), ipr(range, 0x40), ipr(patch("patch.common.keyMode"), 0),
                                     ipr(patch("patch.common.keyModeExtension"), 2),
                                     ipr(patch("patch.common.bendRangeExtension"), 1),
                                     ipr(patch("patch.upper.chromaticShift"), 104)});
                CHECK(bench.relay.session().value(resonanceA) == startingResonance);
            }
        }
    }
    GIVEN("a plugin without an open output")
    {
        Bench bench;
        WHEN("the host moves a parameter")
        {
            bench.hostSets("b.tone.vcf.resonance", 80);
            THEN("the session holds the value and the window is told")
            {
                CHECK(bench.waitUntilTold());
                CHECK(bench.relay.session().value(resonanceB) == 80);
                CHECK(bench.recorder.changes == std::vector<SoundChange>{{Target::toneB, Origin::host, {resonanceB.number}}});
            }
        }
    }
}

SCENARIO("The audio callback neither waits nor allocates", "[RQ-DAW-014][DEC-DAW-005]")
{
    GIVEN("an output blocked in a sending")
    {
        Bench bench;
        bench.ports.blockSending(output.identifier);
        bench.relay.choosePort(PortDirection::output, output.identifier);
        bench.hostSets("b.tone.vcf.resonance", 80);
        REQUIRE(bench.ports.waitUntilSendBlocked(output.identifier, timeLimit));

        WHEN("10 000 callbacks bring 117 changes each")
        {
            constexpr int callbackCount = 10000;
            constexpr std::size_t parameterCount = 117;
            REQUIRE(bench.parameters.all().size() == parameterCount);
            const auto before = allocationCount;
            for (int callback = 0; callback < callbackCount; ++callback)
                for (const auto& each : bench.parameters.all())
                    each.hosted->setValueNotifyingHost(callback % 2 == 0 ? 1.0f : 0.0f);
            const auto allocations = allocationCount - before;
            const auto sentBefore = bench.ports.sent(output.identifier);
            bench.ports.releaseSending(output.identifier);

            THEN("they end before the sending, without an allocation, and the last values leave")
            {
                CHECK(allocations == 0);
                CHECK(sentBefore.empty());
                // The message that was blocked, then one for each value: 115 parameters, two for the key mode and for 2 semitones
                CHECK(bench.ports.waitUntilSent(output.identifier, 1 + 115 + 2 + 2, timeLimit));
                CHECK(bench.relay.session().value(resonanceB) == 0);
            }
        }
    }
}
