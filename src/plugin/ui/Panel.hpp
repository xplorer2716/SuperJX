// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace superjx::plugin::ui
{

/// Metal of the window, with its grooves, in units of the logical canvas. It never changes with the values, so it is drawn
/// once into an image, kept until the scale changes.
class Panel final : public juce::Component
{
public:
    Panel();

    /// The panel in physical pixels, at a scale.
    [[nodiscard]] juce::Image imageAt(float scale);

    void paint(juce::Graphics& g) override;

private:
    juce::Image image;
    float imageScale = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Panel)
};

} // namespace superjx::plugin::ui
