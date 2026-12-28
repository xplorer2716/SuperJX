// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace superjx::plugin::ui
{

/// Metal of the window, with its grooves, in units of the logical canvas. It never changes with the values, so it is drawn
/// once into an image, kept until the scale changes.
class Panel final : public juce::Component
{
public:
    /// The function, if one is given, adds to the image the marks that never change, in units of the canvas.
    explicit Panel(std::function<void(juce::Graphics&)> drawMarks = {});

    /// The panel in physical pixels, at a scale.
    [[nodiscard]] juce::Image imageAt(float scale);

    void paint(juce::Graphics& g) override;

private:
    const std::function<void(juce::Graphics&)> marks;
    juce::Image image;
    float imageScale = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Panel)
};

} // namespace superjx::plugin::ui
