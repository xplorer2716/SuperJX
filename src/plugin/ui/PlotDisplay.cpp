// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/PlotDisplay.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Blur.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/Glass.hpp"
#include "plugin/ui/PixelImage.hpp"

#include <array>

namespace superjx::plugin::ui
{

namespace
{

/// Stroke of the line, with round ends and corners (RQ-GUI-004, RQ-GUI-019).
juce::PathStrokeType strokeOf(float thickness)
{
    return {thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded};
}

} // namespace

// RQ-GUI-004, RQ-GUI-019, RQ-DSN-014
PlotDisplay::PlotDisplay()
{
    setInterceptsMouseClicks(false, false);
}

// RQ-GUI-004, RQ-GUI-019, RQ-DSN-007
void PlotDisplay::paint(juce::Graphics& g)
{
    drawFlatGlass(g, getLocalBounds().toFloat(), false);
    paintGrid(g);
    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    drawPixels(g, lineImage(scale), {}, scale);
}

// RQ-DSN-005
void PlotDisplay::enablementChanged()
{
    repaint();
}

// RQ-GUI-004, RQ-GUI-019
juce::Rectangle<float> PlotDisplay::plot() const
{
    return getLocalBounds().toFloat().reduced(design::spaceDefault, design::sizeEnvelopeMargin);
}

// RQ-GUI-004, RQ-GUI-019: one vertical line at each end of the parts of the drawing, and one below.
void PlotDisplay::paintGrid(juce::Graphics& g) const
{
    constexpr std::array dashes{design::strokeEnvelopeDash, design::strokeEnvelopeDashGap};
    const auto area = plot();
    const auto draw = [&g, &dashes](juce::Line<float> line)
    { g.drawDashedLine(line, dashes.data(), static_cast<int>(dashes.size()), design::strokeEnvelopeGrid); };
    g.setColour(toJuce(design::envelopeGlow).withAlpha(design::materialEnvelopeGrid));
    for (int part = 0; part <= plotParts; ++part)
    {
        const float x = area.getX() + area.getWidth() * static_cast<float>(part) / static_cast<float>(plotParts);
        draw({x, area.getY(), x, area.getBottom()});
    }
    draw({area.getBottomLeft(), area.getBottomRight()});
}

// RQ-GUI-004, RQ-GUI-019, RQ-DSN-005, RQ-DSN-007: a line and its glow, with the strength and the blur of those of the
// characters. As them, an unavailable one has no light.
juce::Image PlotDisplay::lineImage(float scale) const
{
    const auto area = plot();
    const auto placeOf = [&area](const PlotPoint& point) -> juce::Point<float>
    { return {area.getX() + point.x * area.getWidth(), area.getBottom() - point.y * area.getHeight()}; };
    const auto shown = points();
    juce::Path line;
    line.startNewSubPath(placeOf(shown.front()));
    for (const auto& point : shown)
        line.lineTo(placeOf(point));
    const auto toPixels = juce::AffineTransform::scale(scale);
    const int width = juce::roundToInt(static_cast<float>(getWidth()) * scale);
    const int height = juce::roundToInt(static_cast<float>(getHeight()) * scale);
    auto glow = emptyImage(juce::Image::SingleChannel, width, height);
    {
        juce::Graphics g(glow);
        g.setColour(toJuce(design::envelopeGlow));
        g.strokePath(line, strokeOf(design::strokeEnvelopeGlow), toPixels);
    }
    blur(glow, design::displayGlowRadius * design::displayCellWidth * scale);

    auto image = emptyImage(juce::Image::ARGB, width, height);
    juce::Graphics g(image);
    g.setColour(toJuce(design::envelopeGlow).withAlpha(isEnabled() ? design::displayGlowLevel : 0));
    g.drawImageAt(glow, 0, 0, true);
    g.setColour(toJuce(isEnabled() ? design::envelopeLine : design::textDisabled));
    g.strokePath(line, strokeOf(design::strokeEnvelope), toPixels);
    return image;
}

} // namespace superjx::plugin::ui
