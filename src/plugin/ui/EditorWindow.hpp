// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/Canvas.hpp"

#include <juce_audio_processors/juce_audio_processors.h>

namespace superjx::plugin::ui
{

/// Window of the plugin and of the standalone program: the canvas, scaled by one factor that the user chooses by resizing.
class EditorWindow final : public juce::AudioProcessorEditor
{
public:
    explicit EditorWindow(juce::AudioProcessor& owner);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    Canvas canvas;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EditorWindow)
};

} // namespace superjx::plugin::ui
