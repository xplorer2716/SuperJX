// SPDX-License-Identifier: AGPL-3.0-or-later
#include "HostBench.hpp"
#include "plugin/HostNotes.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <new>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::plugin;
using namespace superjx::tests;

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

SCENARIO("A parameter moved by the host reaches the JX-10", "[RQ-DAW-004][RQ-DAW-002][DEC-DAW-005]")
{
    GIVEN("a plugin with an open output and the A+B link on")
    {
        HostBench bench;
        bench.relay.choosePort(PortDirection::output, hostOutput.identifier);
        bench.relay.session().setLink(true);

        WHEN("the host moves a continuous parameter, one with steps, the key mode and the bend range")
        {
            bench.hostSets("b.tone.vcf.resonance", 80);
            REQUIRE(bench.ports.waitUntilSent(hostOutput.identifier, 1, timeLimit));
            bench.hostSets("a.tone.dco1.range", 2);
            REQUIRE(bench.ports.waitUntilSent(hostOutput.identifier, 2, timeLimit));
            bench.hostSets("patch.common.keyMode", 5);
            REQUIRE(bench.ports.waitUntilSent(hostOutput.identifier, 4, timeLimit));
            bench.hostSets("patch.common.bendRange", 4);
            REQUIRE(bench.ports.waitUntilSent(hostOutput.identifier, 5, timeLimit));
            bench.hostSets("patch.upper.chromaticShift", 0);
            REQUIRE(bench.ports.waitUntilSent(hostOutput.identifier, 6, timeLimit));
            THEN("the messages of these parameters only are sent, with the values of the JX-10")
            {
                const auto& descriptions = jx10::ParameterSet::vecoven3();
                const auto patch = [&descriptions](const char* identifier)
                { return ParameterId{Target::patch, descriptions.find(identifier)->sysexNumber}; };
                const ParameterId range{Target::toneA, descriptions.find("tone.dco1.range")->sysexNumber};
                CHECK(bench.ports.sent(hostOutput.identifier)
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
        HostBench bench;
        WHEN("the host moves a parameter")
        {
            bench.hostSets("b.tone.vcf.resonance", 80);
            THEN("the session holds the value and the window is told")
            {
                CHECK(bench.waitUntilTold());
                CHECK(bench.relay.session().value(resonanceB) == 80);
                CHECK(bench.window.changes == std::vector<SoundChange>{{Target::toneB, Origin::host, {resonanceB.number}}});
            }
        }
    }
}

SCENARIO("The audio callback neither waits nor allocates", "[RQ-DAW-014][DEC-DAW-005]")
{
    GIVEN("an output blocked in a sending")
    {
        HostBench bench;
        bench.ports.blockSending(hostOutput.identifier);
        bench.relay.choosePort(PortDirection::output, hostOutput.identifier);
        bench.hostSets("b.tone.vcf.resonance", 80);
        REQUIRE(bench.ports.waitUntilSendBlocked(hostOutput.identifier, timeLimit));

        WHEN("10 000 callbacks bring 117 changes each")
        {
            constexpr int callbackCount = 10000;
            constexpr std::size_t parameterCount = 117;
            REQUIRE(bench.parameters.all().size() == parameterCount);
            bench.processor.removeListener(&bench.host); // Its recording allocates
            const auto before = allocationCount;
            for (int callback = 0; callback < callbackCount; ++callback)
                for (const auto& each : bench.parameters.all())
                    each.hosted->setValueNotifyingHost(callback % 2 == 0 ? 1.0f : 0.0f);
            const auto allocations = allocationCount - before;
            const auto sentBefore = bench.ports.sent(hostOutput.identifier);
            bench.ports.releaseSending(hostOutput.identifier);

            THEN("they end before the sending, without an allocation, and the last values leave")
            {
                CHECK(allocations == 0);
                CHECK(sentBefore.empty());
                // The message that was blocked, then one for each value: 115 parameters, two for the key mode and for 2 semitones
                // They last 2.8 s at least, and longer on a system that wakes its threads late: their speed is not checked here
                constexpr std::chrono::seconds wholeSoundLimit{30};
                CHECK(bench.ports.waitUntilSent(hostOutput.identifier, 1 + 115 + 2 + 2, wholeSoundLimit));
                CHECK(bench.relay.session().value(resonanceB) == 0);
            }
        }
    }
}

SCENARIO("The notes of the host cost no allocation to the audio thread", "[RQ-DAW-014][RQ-DAW-018]")
{
    GIVEN("a block of 100 notes")
    {
        HostNotes notes;
        juce::MidiBuffer block;
        for (int note = 0; note < 100; ++note)
            REQUIRE(block.addEvent(juce::MidiMessage::noteOn(1, note, 1.0F), note));
        const auto before = allocationCount;
        for (int count = 0; count < 100; ++count)
            notes.add(block);
        const auto after = allocationCount;
        THEN("nothing is allocated, even once the line is full")
        {
            CHECK(after == before);
        }
    }
}
