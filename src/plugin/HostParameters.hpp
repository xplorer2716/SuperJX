// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/Change.hpp"
#include "jx10/ParameterSet.hpp"

#include <juce_audio_processors/juce_audio_processors.h>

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

/// Parameters that the plugin gives to the host, made from the descriptions, in an order that never changes.
class HostParameters final
{
public:
    /// Adds the parameters to the processor. The descriptions must live longer than it.
    HostParameters(const jx10::ParameterSet& descriptions, juce::AudioProcessor& processor);

    HostParameters(const HostParameters&) = delete;
    HostParameters& operator=(const HostParameters&) = delete;

    /// In the order of their index in the processor.
    [[nodiscard]] const std::vector<HostParameter>& all() const noexcept;

private:
    std::vector<HostParameter> parameters;
};

} // namespace superjx::plugin
