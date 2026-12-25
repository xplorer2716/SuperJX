// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/Change.hpp"
#include "editor/HostChanges.hpp"
#include "jx10/ParameterSet.hpp"
#include "plugin/HostMailbox.hpp"

#include <juce_audio_processors/juce_audio_processors.h>

#include <functional>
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
    HostParameters(const jx10::ParameterSet& descriptions, juce::AudioProcessor& processor);

    /// In the order of their index in the processor.
    [[nodiscard]] const std::vector<HostParameter>& all() const noexcept;

    [[nodiscard]] std::vector<editor::HostChange> take() override;

private:
    std::vector<HostParameter> parameters;
    HostMailbox mailbox;
};

} // namespace superjx::plugin
