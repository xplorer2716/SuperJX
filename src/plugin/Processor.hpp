// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi_juce/JucePorts.hpp"
#include "plugin/HostNotes.hpp"
#include "plugin/HostParameters.hpp"
#include "plugin/SessionRelay.hpp"

#include <juce_audio_processors/juce_audio_processors.h>

namespace superjx::plugin
{

/// What the host sees of SuperJX: an external instrument whose sound comes from the JX-10, so its output is silent.
class Processor final : public juce::AudioProcessor
{
public:
    Processor();

    /// Session and ports of this plugin, for the menus of the standalone program.
    [[nodiscard]] SessionRelay& sessionRelay() noexcept;

    const juce::String getName() const override;
    void prepareToPlay(double sampleRate, int maximumBlockSize) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override;
    double getTailLengthSeconds() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;

    bool hasEditor() const override;
    juce::AudioProcessorEditor* createEditor() override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& name) override;

    void getStateInformation(juce::MemoryBlock& state) override;
    void setStateInformation(const void* data, int size) override;

protected:
    bool isBusesLayoutSupported(const BusesLayout& layout) const override;

private:
    /// Tells the host that the project holds something new that is not a parameter.
    void tellModified();

    // The relay closes the ports that it opened before their list goes
    midi_juce::JucePorts ports;
    HostParameters hostParameters;
    HostNotes hostNotes;
    SessionRelay relay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Processor)
};

} // namespace superjx::plugin
