// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Panel.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/Grain.hpp"
#include "plugin/ui/PixelImage.hpp"

#include <utility>

namespace superjx::plugin::ui
{

namespace
{

// Places in the gradients, as fractions: those of the mockup (RQ-DSN-013, section 2.8 of FTR-DSN-001)
constexpr double panelMiddle = 0.45;
constexpr double edgeMiddle = 0.45;
constexpr float sheenAcross = 0.3F;

constexpr float patchTop = design::canvasHeight - design::layoutPatchHeight;
constexpr float grooveThickness = design::strokeGroove + design::strokeBorder;

/// Diagonal gradient of the metal, with the light on its top (RQ-DSN-013, FACT-PHO-014).
void paintMetal(juce::Graphics& g, juce::Rectangle<float> area)
{
    // From one corner to the other whatever the proportions, as in the mockup
    juce::ColourGradient metal(toJuce(design::surfacePanelLight), 0, 0, toJuce(design::surfacePanelDark), 1, 1, false);
    metal.addColour(panelMiddle, toJuce(design::surfacePanel));
    juce::FillType fill(metal);
    fill.transform = juce::AffineTransform::scale(area.getWidth(), area.getHeight());
    g.setFillType(fill);
    g.fillRect(area);

    const auto light = toJuce(design::textPrimary);
    juce::FillType sheen(juce::ColourGradient(light.withAlpha(design::materialSheen), sheenAcross, 0, light.withAlpha(0.0F),
                                              sheenAcross, 1, true));
    sheen.transform = fill.transform;
    g.setFillType(sheen);
    g.fillRect(area);
}

/// Horizontal groove: rounded edge above, dark line, lit edge below (RQ-DSN-013, FACT-PHO-014).
void paintGroove(juce::Graphics& g, float y)
{
    const juce::Rectangle<float> line{0, y, design::canvasWidth, design::strokeGroove};
    const auto edge = line.withY(y - design::strokeGrooveEdge).withHeight(design::strokeGrooveEdge);
    const auto dark = toJuce(design::surfaceGroove);
    auto gradient = juce::ColourGradient::vertical(dark.withAlpha(0.0F), edge.getY(),
                                                   dark.withAlpha(design::materialEdgeShadow), edge.getBottom());
    gradient.addColour(edgeMiddle, toJuce(design::textPrimary).withAlpha(design::materialEdgeLight));
    g.setGradientFill(gradient);
    g.fillRect(edge);
    g.setColour(dark);
    g.fillRect(line);
    g.setColour(toJuce(design::borderControl).withAlpha(design::materialLip));
    g.fillRect(line.withY(line.getBottom()).withHeight(design::strokeBorder));
}

/// Vertical groove between a column and the strip of commands, from the header to the Patch (RQ-DSN-013).
void paintSeam(juce::Graphics& g, float x)
{
    const float top = design::layoutHeaderHeight + grooveThickness;
    const juce::Rectangle<float> line{x - design::strokeGroove / 2, top, design::strokeGroove,
                                      patchTop - design::strokeGrooveEdge - top};
    g.setColour(toJuce(design::surfaceGroove));
    g.fillRect(line);
    g.setColour(toJuce(design::borderControl).withAlpha(design::materialLip));
    g.fillRect(line.withX(line.getRight()).withWidth(design::strokeBorder));
}

} // namespace

// RQ-DSN-008: the size is that of the logical canvas.
Panel::Panel(std::function<void(juce::Graphics&)> drawMarks) : marks(std::move(drawMarks))
{
    setSize(static_cast<int>(design::canvasWidth), static_cast<int>(design::canvasHeight));
    setOpaque(true);
    setInterceptsMouseClicks(false, false);
}

// RQ-DSN-013, DEC-DSN-010: drawn by software, so that the result is the same everywhere, then given to the system once.
juce::Image Panel::imageAt(float scale)
{
    if (image.isValid() && juce::approximatelyEqual(imageScale, scale))
        return image;
    juce::Image drawing(juce::Image::RGB, juce::roundToInt(design::canvasWidth * scale),
                        juce::roundToInt(design::canvasHeight * scale), false, juce::SoftwareImageType());
    {
        juce::Graphics g(drawing);
        g.addTransform(juce::AffineTransform::scale(scale));
        // A little larger than the canvas: the last row of pixels is then whole when the size was rounded
        paintMetal(g, getLocalBounds().toFloat().expanded(design::strokeBorder));
        drawPixels(g, grainImage(drawing.getWidth(), drawing.getHeight(), design::materialGrain), {}, scale);
        paintGroove(g, design::layoutHeaderHeight);
        paintGroove(g, patchTop);
        const float leftSeam = design::spaceLoose + design::layoutColumnWidth + design::spaceTight;
        paintSeam(g, leftSeam);
        paintSeam(g, design::canvasWidth - leftSeam);
        if (marks)
            marks(g);
    }
    image = juce::NativeImageType().convert(drawing);
    imageScale = scale;
    return image;
}

// RQ-DSN-008, DEC-DSN-010
void Panel::paint(juce::Graphics& g)
{
    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    drawPixels(g, imageAt(scale), {}, scale);
}

} // namespace superjx::plugin::ui
