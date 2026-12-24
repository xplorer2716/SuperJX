// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Glass.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"

namespace superjx::plugin::ui
{

// RQ-DSN-007: gradient from top to bottom.
void fillGlass(juce::Graphics& g, juce::Rectangle<float> area, float radius)
{
    g.setGradientFill(juce::ColourGradient::vertical(toJuce(design::displayGlassTop), area.getY(),
                                                     toJuce(design::displayGlass), area.getBottom()));
    g.fillRoundedRectangle(area, radius);
}

// RQ-DSN-013, RQ-DSN-014: an edge without relief.
void drawFlatGlass(juce::Graphics& g, juce::Rectangle<float> bounds, bool isEdgeLit)
{
    g.setColour(toJuce(isEdgeLit ? design::textPrimary : design::surfaceGroove));
    g.fillRoundedRectangle(bounds, design::radiusControl);
    fillGlass(g, bounds.reduced(design::strokeBorder), design::radiusControl);
}

// RQ-DSN-013
void drawLineBelow(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    g.setColour(toJuce(design::borderControl).withAlpha(design::materialLip));
    g.fillRect(bounds.withY(bounds.getBottom()).withHeight(design::strokeBorder));
}

} // namespace superjx::plugin::ui
