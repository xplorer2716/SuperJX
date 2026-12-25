// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/Processor.hpp"

#include "plugin/ui/EditorWindow.hpp"

#include <limits>

namespace superjx::plugin
{

namespace
{
constexpr int onlyProgram = 0;
constexpr int programCount = 1;
} // namespace

// RQ-BLD-002, RQ-DAW-001, RQ-DAW-005, DEC-DAW-001, DEC-DAW-010, DEC-MID-002, DEC-GUI-001: no port is opened here, since hosts
// create plugins only to list them.
Processor::Processor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      hostParameters(jx10::ParameterSet::vecoven3(), *this), relay(jx10::ParameterSet::vecoven3(), ports, &hostParameters)
{
    relay.onSoundChange(
        [this](const editor::SoundChange& change)
        {
            if (!hostParameters.report(change, relay.session()))
                updateHostDisplay(ChangeDetails{}.withNonParameterStateChanged(true));
        });
}

// RQ-STA-016, DEC-STA-002
SessionRelay& Processor::sessionRelay() noexcept
{
    return relay;
}

// RQ-BLD-002
const juce::String Processor::getName() const
{
    return JucePlugin_Name;
}

// RQ-BLD-002: nothing depends on the audio settings.
void Processor::prepareToPlay(double, int) {}

// RQ-BLD-002
void Processor::releaseResources() {}

// DEC-DAW-001
bool Processor::isBusesLayoutSupported(const BusesLayout& layout) const
{
    return layout.inputBuses.isEmpty() && layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

// DEC-DAW-001: what the host left in the buffers must not be heard nor sent back.
void Processor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    audio.clear();
    midi.clear();
}

// DEC-DAW-002: a finite tail would let the host stop calling a silent plugin.
double Processor::getTailLengthSeconds() const
{
    return std::numeric_limits<double>::infinity();
}

// DEC-DAW-001: a host expects an instrument to accept notes.
bool Processor::acceptsMidi() const
{
    return true;
}

// DEC-DAW-001: the messages for the JX-10 do not go through the host.
bool Processor::producesMidi() const
{
    return false;
}

// RQ-BLD-002
bool Processor::hasEditor() const
{
    return true;
}

// RQ-BLD-002, DEC-DSN-007
juce::AudioProcessorEditor* Processor::createEditor()
{
    return new ui::EditorWindow(*this, relay);
}

// RQ-BLD-002: VST3 needs at least one program; the Patches of the JX-10 are not host programs.
int Processor::getNumPrograms()
{
    return programCount;
}

// RQ-BLD-002
int Processor::getCurrentProgram()
{
    return onlyProgram;
}

// RQ-BLD-002
void Processor::setCurrentProgram(int) {}

// RQ-DAW-016: the VST3 validator refuses a program without a name.
const juce::String Processor::getProgramName(int)
{
    return getName();
}

// RQ-BLD-002
void Processor::changeProgramName(int, const juce::String&) {}

// RQ-BLD-002: nothing to save before the parameters exist (RQ-DAW-006).
void Processor::getStateInformation(juce::MemoryBlock&) {}

// RQ-BLD-002
void Processor::setStateInformation(const void*, int) {}

} // namespace superjx::plugin

// RQ-BLD-002: entry point asked by JUCE for every format.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new superjx::plugin::Processor();
}
