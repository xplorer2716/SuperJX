// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"
#include "plugin/ui/Canvas.hpp"

#include <juce_audio_processors/juce_audio_processors.h>

namespace superjx::plugin::ui
{

/// Window of the plugin and of the standalone program: the canvas, scaled by one factor that the user chooses by resizing.
class EditorWindow final : public juce::AudioProcessorEditor, private RelayListener
{
public:
    /// Listens to the relay, which must live longer, until its destruction.
    EditorWindow(juce::AudioProcessor& owner, SessionRelay& sessionRelay);
    ~EditorWindow() override;

    [[nodiscard]] Canvas& content() noexcept;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void soundChanged(const editor::SoundChange& change) override;
    void connectionChanged() override;

    SessionRelay& relay;
    Canvas canvas;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EditorWindow)
};

} // namespace superjx::plugin::ui
