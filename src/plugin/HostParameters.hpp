// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/Change.hpp"
#include "editor/EditorSession.hpp"
#include "editor/HostChanges.hpp"
#include "jx10/ParameterSet.hpp"
#include "midi/SendQueue.hpp"
#include "plugin/HostMailbox.hpp"

#include <juce_audio_processors/juce_audio_processors.h>

#include <cstddef>
#include <deque>
#include <functional>
#include <mutex>
#include <vector>

namespace superjx::plugin
{

/// One parameter of the host, with what it changes in the sound. Its position counts from 0: a value of a continuous
/// parameter from its lowest one, or a step in the order of what is shown.
struct HostParameter
{
    editor::Target target = editor::Target::toneA;
    const jx10::Parameter* described = nullptr;
    /// Second parameter that holds the last steps of the same choice, or null.
    const jx10::Parameter* extension = nullptr;
    /// Owned by the processor.
    juce::RangedAudioParameter* hosted = nullptr;
};

/// Parameters that the plugin gives to the host, made from the descriptions, in an order that never changes, and the changes
/// that the host makes with them, on any thread.
class HostParameters final : public editor::HostChanges
{
public:
    /// Adds the parameters to the processor, which must not change them any more once this object is destroyed. The
    /// descriptions must live longer than the processor.
    HostParameters(const jx10::ParameterSet& descriptions, juce::AudioProcessor& processor,
                   std::function<midi::TimePoint()> clock = midi::Clock::now);

    /// In the order of their index in the processor.
    [[nodiscard]] const std::vector<HostParameter>& all() const noexcept;

    /// Changes of the host, without those that only give back a value told by report() during the last second.
    [[nodiscard]] std::vector<editor::HostChange> take() override;

    /// Gives the host the new values of a change that it has not made itself, on the message thread. False if a part of the
    /// change is not told by this: a name, a Tone number, an undescribed byte, or another raw value of the same step.
    [[nodiscard]] bool report(const editor::SoundChange& change, const editor::EditorSession& session);

private:
    /// Position given to the host, which can bring it back.
    struct Given
    {
        int position = 0;
        midi::TimePoint at{};
    };

    /// What the host and the sound have in common for one parameter. The value of its juce parameter can be an echo.
    struct Exchange
    {
        int position = 0;
        std::deque<Given> given; ///< The oldest first.
    };

    [[nodiscard]] static bool takeEcho(Exchange& exchange, int position);
    [[nodiscard]] bool give(std::size_t index, int position, editor::Origin origin);

    std::vector<HostParameter> parameters;
    HostMailbox mailbox;
    const std::function<midi::TimePoint()> now;
    std::mutex mutex; // Protects what follows, never taken by the audio thread
    std::vector<Exchange> exchanges;
};

} // namespace superjx::plugin
