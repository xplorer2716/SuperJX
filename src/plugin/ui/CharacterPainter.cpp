// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/CharacterPainter.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Blur.hpp"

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

// RQ-DSN-007: the haze goes further than the glow.
int CharacterPainter::marginFor(int cellWidth)
{
    return blurReach(design::displayHazeRadius * static_cast<float>(cellWidth));
}

// RQ-DSN-007, RQ-DSN-008, RQ-GUI-010, DEC-DSN-008: all the hazes are below all the glows, and these below all the lit
// segments.
juce::Image CharacterPainter::paint(const juce::StringArray& lines, const std::vector<juce::Point<int>>& marks,
                                    const DisplayMeasures& measures, const CellGrid& grid, const SegmentColours& newColours)
{
    if (cellWidth != grid.cellWidth || colours != newColours)
    {
        cellWidth = grid.cellWidth;
        colours = newColours;
        glyphs.clear();
        unlitCell = cellImage(wholeCell(), design::displaySegmentStroke, colours.unlit, cellWidth);
        mark = glyphFrom(editMark());
    }
    const int margin = marginFor(cellWidth);
    auto image = emptyImage(juce::Image::ARGB, grid.width + 2 * margin, grid.height + 2 * margin);
    juce::Graphics g(image);
    const auto drawAt = [&](const juce::Image& cell, int row, int column)
    { g.drawImageAt(cell, column * grid.cellWidth, row * grid.linePitch); };
    const auto drawLayer = [&](juce::Image Glyph::*layer)
    {
        for (int row = 0; row < measures.rows; ++row)
            for (int column = 0; column < measures.columns; ++column)
                drawAt(glyphOf(characterAt(lines[row], column)).*layer, row, column);
        for (const auto& place : marks)
            drawAt(mark.*layer, place.y, place.x);
    };
    for (int row = 0; row < measures.rows; ++row)
        for (int column = 0; column < measures.columns; ++column)
            drawAt(unlitCell, row, column);
    for (const auto layer : {&Glyph::haze, &Glyph::glow, &Glyph::lit})
        drawLayer(layer);
    return image;
}

// RQ-DSN-007: haze and glow are the light of the segments, spread and blurred.
CharacterPainter::Glyph CharacterPainter::glyphFrom(const Shape& shape) const
{
    Glyph glyph;
    if (shape.strokes.empty() && shape.dots.empty())
        return glyph;
    const auto blurred = [&](float thickness, float radius, juce::Colour colour)
    {
        return colour.isTransparent() ? juce::Image{}
                                      : cellImage(shape, thickness, colour, cellWidth, radius * static_cast<float>(cellWidth));
    };
    glyph.haze = blurred(design::displayHazeWidth, design::displayHazeRadius, colours.haze);
    glyph.glow = blurred(design::displayGlowWidth, design::displayGlowRadius, colours.glow);
    glyph.lit = cellImage(shape, design::displaySegmentStroke, colours.lit, cellWidth);
    return glyph;
}

// RQ-GUI-016
const CharacterPainter::Glyph& CharacterPainter::glyphOf(char character)
{
    const auto found = glyphs.find(character);
    return found != glyphs.end() ? found->second : glyphs.emplace(character, glyphFrom(shapeOf(character))).first->second;
}

} // namespace superjx::plugin::ui
