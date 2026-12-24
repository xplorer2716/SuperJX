// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/CharacterPainter.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Blur.hpp"
#include "plugin/ui/SegmentShapes.hpp"

#include <cmath>

namespace superjx::plugin::ui
{

namespace
{

/// Outline of a shape whose strokes have a thickness, in fractions of the width of the cell. A dot is wider than a stroke
/// by the gap between two segments, close to the ratio measured on the JX-10 (RQ-DSN-007, FACT-PHO-059).
juce::Path outlineOf(const Shape& shape, float thickness)
{
    juce::Path path;
    for (const auto& stroke : shape.strokes)
        path.addLineSegment({stroke.startX, stroke.startY, stroke.endX, stroke.endY}, thickness);
    const float diameter = thickness + design::displaySegmentGap;
    for (const auto& dot : shape.dots)
        path.addEllipse(dot.x - diameter / 2, dot.y - diameter / 2, diameter, diameter);
    return path;
}

/// Image of one cell and of its margin, where a shape has one colour, blurred when a deviation is given (RQ-DSN-007).
juce::Image cellImage(const Shape& shape, float thickness, juce::Colour colour, int cellWidth,
                      float deviation = 0)
{
    const int margin = CharacterPainter::marginFor(cellWidth);
    const auto size = static_cast<float>(cellWidth);
    const int width = cellWidth + 2 * margin;
    const int height
        = static_cast<int>(std::ceil(size * design::displayCellHeight / design::displayCellWidth)) + 2 * margin;
    auto mask = emptyImage(juce::Image::SingleChannel, width, height);
    {
        juce::Graphics g(mask);
        g.setColour(colour.withAlpha(1.0F));
        g.fillPath(outlineOf(shape, thickness),
                   juce::AffineTransform::scale(size).translated(static_cast<float>(margin), static_cast<float>(margin)));
    }
    if (deviation > 0)
        blur(mask, deviation);
    auto image = emptyImage(juce::Image::ARGB, width, height);
    juce::Graphics g(image);
    g.setColour(colour);
    g.drawImageAt(mask, 0, 0, true);
    return image;
}

/// Character of a line, or a space if there is none that a display can draw (RQ-GUI-010).
char characterAt(const juce::String& line, int column)
{
    const auto character = column < line.length() ? line[column] : juce::juce_wchar{};
    return character >= firstCharacter && character <= lastCharacter ? static_cast<char>(character) : ' ';
}

} // namespace

// RQ-DSN-007: the glow starts at half of its thickness from the axis of a segment.
int CharacterPainter::marginFor(int cellWidth)
{
    return blurReach(design::displayGlowRadius * static_cast<float>(cellWidth));
}

// RQ-DSN-007, RQ-DSN-008, RQ-GUI-010, DEC-DSN-008: all the glows are below all the lit segments.
juce::Image CharacterPainter::paint(const juce::StringArray& lines, const DisplayMeasures& measures, const CellGrid& grid,
                                    const SegmentColours& newColours)
{
    if (cellWidth != grid.cellWidth || colours != newColours)
    {
        cellWidth = grid.cellWidth;
        colours = newColours;
        glyphs.clear();
        unlitCell = cellImage(wholeCell(), design::displaySegmentStroke, colours.unlit, cellWidth);
    }
    const int margin = marginFor(cellWidth);
    auto image = emptyImage(juce::Image::ARGB, grid.width + 2 * margin, grid.height + 2 * margin);
    juce::Graphics g(image);
    const auto drawCells = [&](auto&& imageOf) {
        for (int row = 0; row < measures.rows; ++row)
            for (int column = 0; column < measures.columns; ++column)
                g.drawImageAt(imageOf(characterAt(lines[row], column)), column * grid.cellWidth, row * grid.linePitch);
    };
    drawCells([this](char) { return unlitCell; });
    drawCells([this](char character) { return glyphOf(character).glow; });
    drawCells([this](char character) { return glyphOf(character).lit; });
    return image;
}

// RQ-DSN-007, RQ-GUI-016: the glow is the light of the segments, spread by its radius and blurred by it.
const CharacterPainter::Glyph& CharacterPainter::glyphOf(char character)
{
    const auto found = glyphs.find(character);
    if (found != glyphs.end())
        return found->second;
    Glyph glyph;
    const auto shape = shapeOf(character);
    if (!shape.strokes.empty() || !shape.dots.empty())
    {
        if (!colours.glow.isTransparent())
            glyph.glow = cellImage(shape, design::displaySegmentStroke + design::displayGlowRadius, colours.glow,
                                   cellWidth, design::displayGlowRadius * static_cast<float>(cellWidth));
        glyph.lit = cellImage(shape, design::displaySegmentStroke, colours.lit, cellWidth);
    }
    return glyphs.emplace(character, glyph).first->second;
}

} // namespace superjx::plugin::ui
