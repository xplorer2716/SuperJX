// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PendingMessages.hpp"
#include "midi/SimulatedPorts.hpp"
#include "plugin/HostNotes.hpp"
#include "plugin/SessionRelay.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <vector>

using namespace superjx;
using namespace superjx::plugin;
using namespace std::chrono_literals;

namespace
{

using Messages = std::vector<midi::Bytes>;

/// Adds a message to an audio block (RQ-DAW-018).
void put(juce::MidiBuffer& block, const midi::Bytes& message, int sample = 0)
{
    REQUIRE(block.addEvent(message.data(), static_cast<int>(message.size()), sample));
}

} // namespace

SCENARIO("Only what plays the JX-10 is taken from the host", "[RQ-DAW-018]")
{
    GIVEN("a block with messages of all kinds")
    {
        HostNotes notes;
        CHECK_FALSE(notes.isCalled());
        const Messages played{{0x90, 60, 100}, {0x80, 60, 0}, {0xA0, 60, 10}, {0xB0, 1, 2}, {0xB0, 64, 127}, {0xB0, 123, 0}, {0xD0, 5}, {0xE0, 1, 2}};
        const Messages others{{0xC0, 3}, {0xF8}, {0xF0, 0x41, 0x01, 0xF7}, {0xB0, 6, 1}, {0xB0, 38, 1}, {0xB0, 96, 1}, {0xB0, 97, 1},
                              {0xB0, 98, 1}, {0xB0, 99, 1}, {0xB0, 100, 1}, {0xB0, 101, 1}};
        juce::MidiBuffer block;
        for (const auto& message : played)
            put(block, message);
        for (const auto& message : others)
            put(block, message);
        WHEN("the host gives it")
        {
            notes.add(block);
            THEN("the others are left out")
            {
                CHECK(notes.isCalled());
                CHECK(notes.take().messages == played);
                CHECK(notes.take().messages.empty());
            }
        }
        WHEN("it is forgotten")
        {
            notes.add(block);
            notes.forget();
            THEN("nothing is left")
            {
                CHECK(notes.take().messages.empty());
            }
        }
    }
}

SCENARIO("The place of a note in its block does not delay it", "[RQ-DAW-020]")
{
    GIVEN("notes at the samples 0 and 240 of a block")
    {
        HostNotes notes;
        juce::MidiBuffer block;
        put(block, {0x90, 64, 100}, 240);
        put(block, {0x90, 60, 100}, 0);
        notes.add(block);
        THEN("both are given at once, in the order of the block")
        {
            CHECK(notes.take().messages == Messages{{0x90, 60, 100}, {0x90, 64, 100}});
        }
    }
}

SCENARIO("A line that is full tells that messages were lost", "[RQ-DAW-019][DEC-DAW-013]")
{
    GIVEN("more notes than the line holds")
    {
        HostNotes notes;
        juce::MidiBuffer block;
        put(block, {0x90, 60, 100});
        for (int count = 0; count <= HostNotes::capacity; ++count)
            notes.add(block);
        THEN("the first ones are kept, and the loss is told once")
        {
            const auto taken = notes.take();
            CHECK(taken.messages.size() == static_cast<std::size_t>(HostNotes::capacity));
            CHECK(taken.isIncomplete);
            CHECK_FALSE(notes.take().isIncomplete);
        }
    }
}

SCENARIO("The notes of a track reach the output, and end with it", "[RQ-DAW-018][RQ-DAW-019]")
{
    GIVEN("a plugin whose output is open")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const midi::PortInfo output{"out-1", "JX-10 OUT"};
        midi::SimulatedPorts ports;
        ports.addOutput(output);
        HostNotes notes;
        SessionRelay relay(jx10::ParameterSet::vecoven3(), ports, nullptr, midi::Clock::now, &notes);
        notes.add({});
        relay.choosePort(editor::PortDirection::output, output.identifier);
        WHEN("the host plays a chord, and the output is closed")
        {
            juce::MidiBuffer block;
            put(block, {0x90, 60, 100});
            put(block, {0x90, 64, 90});
            notes.add(block);
            const bool hasPlayed = ports.waitUntilSent(output.identifier, 2, 5s);
            relay.closePort(editor::PortDirection::output);
            THEN("the notes have left, then their ends")
            {
                CHECK(hasPlayed);
                CHECK(ports.sent(output.identifier) == Messages{{0x90, 60, 100}, {0x90, 64, 90}, {0x80, 60, 64}, {0x80, 64, 64}});
            }
        }
    }
}
