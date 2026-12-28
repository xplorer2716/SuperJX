// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/PlotPoint.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

namespace superjx::plugin::ui
{

/// Drawing of a line on a small glass with a grid. It is a mark: the pointer goes through it.
class PlotDisplay : public juce::Component
{
public:
    void paint(juce::Graphics& g) override;
    void enablementChanged() override;

protected:
    PlotDisplay();

private:
    /// Points of the line to draw, from left to right.
    [[nodiscard]] virtual std::vector<PlotPoint> points() const = 0;

    [[nodiscard]] juce::Rectangle<float> plot() const;
    void paintGrid(juce::Graphics& g) const;
    [[nodiscard]] juce::Image lineImage(float scale) const;
};

} // namespace superjx::plugin::ui
