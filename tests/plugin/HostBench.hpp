// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/SoundMessages.hpp"
#include "midi/SimulatedPorts.hpp"
#include "plugin/HostParameters.hpp"
#include "plugin/SessionRelay.hpp"

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_processors/juce_audio_processors.h>

#include <algorithm>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

namespace superjx::tests
{

inline const midi::PortInfo hostInput{"in-1", "JX-10 IN"};
inline const midi::PortInfo hostOutput{"out-1", "JX-10 OUT"};
inline constexpr std::chrono::seconds timeLimit{5};

/// Window that records the changes (RQ-DAW-004).
class RecordingWindow final : public plugin::RelayListener
{
public:
    // RQ-DAW-004
    void soundChanged(const editor::SoundChange& change) override { changes.push_back(change); }

    // RQ-GUI-012
    void connectionChanged() override {}

    std::vector<editor::SoundChange> changes;
};

/// Host that records what the plugin gives it, one text for each call (RQ-DAW-005).
class RecordingHost final : public juce::AudioProcessorListener
{
public:
    // RQ-DAW-005
    void audioProcessorParameterChanged(juce::AudioProcessor* processor, int index, float value) override
    {
        const auto* parameter = processor->getParameters()[index];
        calls.push_back(nameOf(processor, index) + "=" + parameter->getText(value, 64).toStdString());
    }

    // RQ-DAW-005
    void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails& details) override
    {
        if (details.nonParameterStateChanged)
            calls.emplace_back("modified");
    }

    // RQ-DAW-005
    void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor* processor, int index) override
    {
        calls.push_back("begin " + nameOf(processor, index));
    }

    // RQ-DAW-005
    void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor* processor, int index) override
    {
        calls.push_back("end " + nameOf(processor, index));
    }

    std::vector<std::string> calls;

private:
    // RQ-DAW-001
    static std::string nameOf(juce::AudioProcessor* processor, int index)
    {
        return processor->getParameters()[index]->getName(64).toStdString();
    }
};

/// Parameters of the host and the relay that reads them, with simulated ports (RQ-MID-012, RQ-DAW-004, RQ-DAW-005).
struct HostBench
{
    const juce::ScopedJuceInitialiser_GUI gui;
    midi::SimulatedPorts ports;
    juce::AudioProcessorGraph processor;
    midi::TimePoint now{std::chrono::hours(1)};
    plugin::HostParameters parameters{jx10::ParameterSet::vecoven3(), processor, [this] { return now; }};
    RecordingWindow window;
    RecordingHost host;
    int modifiedCount = 0; ///< Changes that the parameters do not tell in full.
    plugin::SessionRelay relay{jx10::ParameterSet::vecoven3(), ports, &parameters};

    /// Adds the ports and connects both sides (RQ-MID-012).
    HostBench()
    {
        ports.addInput(hostInput);
        ports.addOutput(hostOutput);
        relay.setListener(&window);
        relay.onSoundChange(
            [this](const editor::SoundChange& change)
            {
                if (!parameters.report(change, relay.session()))
                    ++modifiedCount;
            });
        processor.addListener(&host);
    }

    /// Stops the recording before the host goes (RQ-MID-012).
    ~HostBench() { processor.removeListener(&host); }

    /// Parameter of the host with this identifier (RQ-DAW-003).
    [[nodiscard]] juce::RangedAudioParameter* hosted(const juce::String& identifier) const
    {
        const auto& all = parameters.all();
        const auto found = std::ranges::find_if(all, [&identifier](const plugin::HostParameter& each)
                                                { return each.hosted->getParameterID() == identifier; });
        INFO("parameter " << identifier);
        REQUIRE(found != all.end());
        return found->hosted;
    }

    /// Sets a parameter as the audio callback of the host does, by its position from 0 (RQ-DAW-004).
    void hostSets(const juce::String& identifier, int position) const
    {
        auto* const parameter = hosted(identifier);
        parameter->setValueNotifyingHost(static_cast<float>(position) / static_cast<float>(parameter->getNumSteps() - 1));
    }

    /// Receives a message from the synthesizer and applies it (RQ-MID-007).
    void receive(const midi::Bytes& message)
    {
        REQUIRE(ports.receive(hostInput.identifier, message));
        relay.session().dispatch();
    }

    /// Lets the timers run until the window is told of a change; false after the time limit (DEC-DAW-005).
    [[nodiscard]] bool waitUntilTold() const
    {
        const auto end = std::chrono::steady_clock::now() + timeLimit;
        while (window.changes.empty() && std::chrono::steady_clock::now() < end)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            juce::Timer::callPendingTimersSynchronously();
        }
        return !window.changes.empty();
    }
};

} // namespace superjx::tests
