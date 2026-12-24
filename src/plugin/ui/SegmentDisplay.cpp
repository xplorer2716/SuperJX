// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/SegmentDisplay.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"

#include <cmath>

namespace superjx::plugin::ui
{

namespace
{

// Corners of the reflection on the main glass, as fractions of its width: those of the mockup (RQ-DSN-013, section 2.8 of
// FTR-DSN-001)
constexpr float reflectionTopStart = 0.60F;
constexpr float reflectionTopEnd = 0.86F;
constexpr float reflectionBottomStart = 0.48F;
constexpr float reflectionBottomEnd = 0.74F;

/// Fills an area with a gradient from top to bottom, that of the glass (RQ-DSN-007).
void fillGlass(juce::Graphics& g, juce::Rectangle<float> area, float radius)
{
    g.setGradientFill(juce::ColourGradient::vertical(toJuce(design::displayGlassTop), area.getY(),
                                                     toJuce(design::displayGlass), area.getBottom()));
    g.fillRoundedRectangle(area, radius);
}

/// Fills a shape with four corners (RQ-DSN-013).
void fillCorners(juce::Graphics& g, design::Colour colour, juce::Point<float> first, juce::Point<float> second,
                 juce::Point<float> third, juce::Point<float> fourth)
{
    juce::Path path;
    path.addQuadrilateral(first.x, first.y, second.x, second.y, third.x, third.y, fourth.x, fourth.y);
    g.setColour(toJuce(colour));
    g.fillPath(path);
}

/// Copies an image made of physical pixels, one for one: the nearest pixels are taken, never a mean (RQ-DSN-008,
/// FACT-XPR-824).
void drawPixels(juce::Graphics& g, const juce::Image& image, juce::Point<float> corner, float scale)
{
    const juce::Graphics::ScopedSaveState state(g);
    g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
    g.setOpacity(1); // otherwise JUCE gives the image the transparency of the last colour
    g.drawImageTransformed(image, juce::AffineTransform::translation(corner).scaled(1 / scale));
}

/// Image of light and dark specks, one for each pixel, always the same for a size (RQ-DSN-013, FACT-PHO-013).
juce::Image grainImage(int width, int height, float strength)
{
    constexpr int seed = 1;
    juce::Random random(seed);
    juce::Image image(juce::Image::ARGB, width, height, true, juce::SoftwareImageType());
    juce::Image::BitmapData pixels(image, juce::Image::BitmapData::writeOnly);
    const auto light = toJuce(design::textPrimary);
    const auto dark = toJuce(design::surfaceGroove);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
        {
            // A product of two draws makes strong specks rare
            const float level = random.nextFloat() * random.nextFloat();
            pixels.setPixelColour(x, y, (random.nextBool() ? light : dark).withAlpha(level * strength));
        }
    return image;
}

} // namespace

// RQ-DSN-007, RQ-GUI-008, RQ-GUI-012: the size is that of section 2.7 of FTR-DSN-001.
SegmentDisplay::SegmentDisplay(DisplayKind kind) : measures(measuresOf(kind))
{
    setSize(juce::roundToInt(measures.width()), juce::roundToInt(measures.height()));
}

// RQ-GUI-008, RQ-GUI-016: the same text again asks for no drawing.
void SegmentDisplay::setLine(int line, const juce::String& text)
{
    jassert(line >= 0 && line < measures.rows);
    if (lines[line] == text)
        return;
    while (lines.size() <= line)
        lines.add({});
    lines.set(line, text);
    characters = {};
    repaint();
}

// RQ-DSN-013, DEC-DSN-010: light from the upper left (section 2.4 of FTR-DSN-001).
void SegmentDisplay::paintSurroundings(juce::Graphics& g) const
{
    if (isRaised())
    {
        constexpr int reach = static_cast<int>(design::spaceDefault);
        const juce::Point<int> shift{static_cast<int>(design::strokeBorder), static_cast<int>(design::spaceTight)};
        juce::DropShadow(toJuce(design::surfaceGroove).withAlpha(design::materialShadow), reach, shift)
            .drawForRectangle(g, getBounds());
        return;
    }
    const auto bounds = getBounds().toFloat();
    g.setColour(toJuce(design::borderControl).withAlpha(design::materialLip));
    g.fillRect(bounds.withY(bounds.getBottom()).withHeight(design::strokeBorder));
}

// RQ-DSN-007, RQ-DSN-013
void SegmentDisplay::paint(juce::Graphics& g)
{
    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    if (isRaised())
        paintRaisedFrame(g, scale);
    else
        paintFlatFrame(g);
    paintCharacters(g, scale);
}

// RQ-DSN-014
void SegmentDisplay::mouseEnter(const juce::MouseEvent&)
{
    setPointerOver(true);
}

// RQ-DSN-014
void SegmentDisplay::mouseExit(const juce::MouseEvent&)
{
    setPointerOver(false);
}

// RQ-DSN-005
void SegmentDisplay::enablementChanged()
{
    characters = {};
    repaint();
}

// RQ-DSN-013
bool SegmentDisplay::isRaised() const
{
    return measures.bevel > 0;
}

// RQ-DSN-013, FACT-PHO-013: four bevels, two strips, and a glass with a faint reflection.
void SegmentDisplay::paintRaisedFrame(juce::Graphics& g, float scale)
{
    const auto frame = getLocalBounds().toFloat();
    const auto inside = frame.reduced(measures.bevel);
    g.setColour(toJuce(design::surfaceBezelBottom)); // bevels of the right and of the bottom
    g.fillRect(frame);
    fillCorners(g, design::surfaceBezelTop, frame.getTopLeft(), frame.getTopRight(), inside.getTopRight(),
                inside.getTopLeft());
    fillCorners(g, design::surfaceBezelSide, frame.getTopLeft(), inside.getTopLeft(), inside.getBottomLeft(),
                frame.getBottomLeft());
    g.setColour(toJuce(design::borderHighlight).withAlpha(design::materialHighlight));
    g.fillRect(frame.withHeight(design::strokeBorder));

    auto glass = inside;
    paintStrip(g, glass.removeFromLeft(measures.strip), scale);
    paintStrip(g, glass.removeFromRight(measures.strip), scale);
    fillGlass(g, glass, 0);

    const auto across = [&glass](float share) { return glass.getX() + share * glass.getWidth(); };
    juce::Path band;
    band.addQuadrilateral(across(reflectionTopStart), glass.getY(), across(reflectionTopEnd), glass.getY(),
                          across(reflectionBottomEnd), glass.getBottom(), across(reflectionBottomStart), glass.getBottom());
    g.setColour(toJuce(design::textPrimary).withAlpha(design::materialReflection));
    g.fillPath(band);

    g.setColour(toJuce(design::borderControl).withAlpha(design::materialLip));
    g.fillRect(inside.withY(inside.getBottom()).withHeight(design::strokeBorder));
}

// RQ-DSN-013, RQ-DSN-014: an edge without relief, that answers to the pointer.
void SegmentDisplay::paintFlatFrame(juce::Graphics& g) const
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour(toJuce(isPointerOver && isEnabled() ? design::textPrimary : design::surfaceGroove));
    g.fillRoundedRectangle(bounds, design::radiusControl);
    fillGlass(g, bounds.reduced(design::strokeBorder), design::radiusControl);
}

// RQ-DSN-013, FACT-PHO-013: the gradient goes from one corner to the other, whatever the proportions of the strip.
void SegmentDisplay::paintStrip(juce::Graphics& g, juce::Rectangle<float> area, float scale)
{
    juce::ColourGradient gradient(toJuce(design::surfaceStripLight), 0, 0, toJuce(design::surfaceStripDark), 1, 1, false);
    constexpr double halfway = 0.5;
    gradient.addColour(halfway, toJuce(design::surfaceStrip));
    juce::FillType fill(gradient);
    fill.transform = juce::AffineTransform::scale(area.getWidth(), area.getHeight()).translated(area.getPosition());
    g.setFillType(fill);
    g.fillRect(area);

    const int width = static_cast<int>(std::ceil(area.getWidth() * scale));
    const int height = static_cast<int>(std::ceil(area.getHeight() * scale));
    if (grain.getWidth() != width || grain.getHeight() != height)
        grain = grainImage(width, height, design::materialStripGrain);
    const juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(area.toNearestInt());
    drawPixels(g, grain, area.getPosition() * scale, scale);
}

// RQ-DSN-007, RQ-DSN-005, RQ-DSN-008: an unavailable display has no light, so its characters have the colour of an
// unavailable caption and no glow (section 3 of FTR-DSN-001).
void SegmentDisplay::paintCharacters(juce::Graphics& g, float scale)
{
    const auto grid = gridAt(measures, scale);
    if (characters.isNull() || !juce::approximatelyEqual(charactersScale, scale))
    {
        const auto phosphor = toJuce(design::displayPhosphor);
        const SegmentColours colours{phosphor.withAlpha(design::displayUnlit),
                                     phosphor.withAlpha(isEnabled() ? design::displayGlowLevel : 0),
                                     toJuce(isEnabled() ? design::displayPhosphorCore : design::textDisabled)};
        characters = painter.paint(lines, measures, grid, colours);
        charactersScale = scale;
    }
    const int margin = CharacterPainter::marginFor(grid.cellWidth);
    drawPixels(g, characters, juce::Point<int>(grid.left - margin, grid.top - margin).toFloat(), scale);
}

// RQ-DSN-014: the main display does not react.
void SegmentDisplay::setPointerOver(bool isOver)
{
    isPointerOver = isOver;
    if (!isRaised())
        repaint();
}

} // namespace superjx::plugin::ui
