// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/Processor.hpp"

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_devices/juce_audio_devices.h>

#include <cmath>
#include <memory>

using superjx::plugin::Processor;

namespace
{
constexpr double sampleRate = 48000.0;
constexpr int blockSize = 64;
constexpr int stereo = 2;
} // namespace

SCENARIO("The host sees an instrument with one stereo output", "[RQ-BLD-002][DEC-DAW-001]")
{
    GIVEN("a new plugin")
    {
        Processor processor;

        THEN("it has a name, one stereo output, no audio input, and takes notes without giving any")
        {
            CHECK(processor.getName() == "SuperJX");
            CHECK(processor.getBusCount(true) == 0);
            CHECK(processor.getBusCount(false) == 1);
            CHECK(processor.getTotalNumOutputChannels() == stereo);
            CHECK(processor.acceptsMidi());
            CHECK_FALSE(processor.producesMidi());
        }

        THEN("a mono output is refused and a stereo output accepted")
        {
            juce::AudioProcessor::BusesLayout mono;
            mono.outputBuses.add(juce::AudioChannelSet::mono());
            CHECK_FALSE(processor.checkBusesLayoutSupported(mono));
            juce::AudioProcessor::BusesLayout two;
            two.outputBuses.add(juce::AudioChannelSet::stereo());
            CHECK(processor.checkBusesLayoutSupported(two));
        }

        THEN("it has one program with the name of the plugin, that a request leaves as it is")
        {
            processor.setCurrentProgram(1);
            processor.changeProgramName(0, "Other");
            CHECK(processor.getNumPrograms() == 1);
            CHECK(processor.getCurrentProgram() == 0);
            CHECK(processor.getProgramName(0) == "SuperJX");
        }
    }
}

SCENARIO("The plugin stays silent and is called without end", "[RQ-BLD-002][DEC-DAW-001][DEC-DAW-002]")
{
    GIVEN("a plugin ready to play")
    {
        Processor processor;
        processor.prepareToPlay(sampleRate, blockSize);

        WHEN("the host gives a block that holds noise and a note")
        {
            juce::AudioBuffer<float> audio(stereo, blockSize);
            for (int channel = 0; channel < stereo; ++channel)
                juce::FloatVectorOperations::fill(audio.getWritePointer(channel), 0.5f, blockSize);
            juce::MidiBuffer midi;
            midi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 0);
            processor.processBlock(audio, midi);

            THEN("the block is silent and holds no message")
            {
                CHECK(audio.getMagnitude(0, blockSize) == 0.0f);
                CHECK(midi.isEmpty());
            }
        }

        THEN("the tail is infinite")
        {
            CHECK(std::isinf(processor.getTailLengthSeconds()));
        }
        processor.releaseResources();
    }
}

SCENARIO("The plugin gives a window", "[RQ-BLD-002]")
{
    GIVEN("a plugin and the JUCE message thread")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        Processor processor;

        THEN("its window can be created, has a size, and can be closed")
        {
            REQUIRE(processor.hasEditor());
            const std::unique_ptr<juce::AudioProcessorEditor> editor{processor.createEditorAndMakeActive()};
            REQUIRE(editor != nullptr);
            CHECK(editor->getWidth() > 0);
            CHECK(editor->getHeight() > 0);
        }
    }
}

SCENARIO("A state without content is refused without harm", "[RQ-BLD-002][RQ-DAW-012]")
{
    GIVEN("a plugin")
    {
        const std::unique_ptr<juce::AudioProcessor> processor{createPluginFilter()};
        juce::MemoryBlock before;
        processor->getStateInformation(before);

        WHEN("an empty state is given back")
        {
            processor->setStateInformation(nullptr, 0);

            THEN("its state is the same as before")
            {
                juce::MemoryBlock after;
                processor->getStateInformation(after);
                CHECK_FALSE(before.isEmpty());
                CHECK(after == before);
            }
        }
    }
}

SCENARIO("A plugin without a chosen port opens no device", "[RQ-MID-010][RQ-MID-012][DEC-MID-002]")
{
    GIVEN("a host that creates a plugin only to list it")
    {
        // JUCE lists and opens the MIDI devices through this object only, and creates it at the first use
        const auto usesMidiDevices = [] { return juce::ump::Endpoints::getInstanceWithoutCreating() != nullptr; };
        const juce::ScopedJuceInitialiser_GUI gui;
        REQUIRE_FALSE(usesMidiDevices());

        WHEN("the plugin is created then destroyed")
        {
            auto processor = std::make_unique<Processor>();
            const bool usedWhileAlive = usesMidiDevices();
            processor.reset();

            THEN("the MIDI devices were never used")
            {
                CHECK_FALSE(usedWhileAlive);
                CHECK_FALSE(usesMidiDevices());
            }
        }
    }
}
