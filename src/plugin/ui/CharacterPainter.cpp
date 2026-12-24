// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/CharacterPainter.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/SegmentShapes.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace superjx::plugin::ui
{

namespace
{

/// A Gaussian curve gives nothing visible beyond this number of deviations (FACT-XPC-1171).
constexpr float visibleDeviations = 3;

/// Image kept in memory, whatever the renderer of the window, so that its pixels are always the same (RQ-DSN-008).
juce::Image emptyImage(juce::Image::PixelFormat format, int width, int height)
{
    return juce::Image(format, width, height, true, juce::SoftwareImageType());
}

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

/// Weights of a Gaussian blur, from its centre to its end; the whole curve adds up to 1 (RQ-DSN-007, FACT-XPC-1171).
std::vector<float> gaussianWeights(float deviation)
{
    const int reach = static_cast<int>(std::ceil(visibleDeviations * deviation));
    std::vector<float> weights;
    float sum = 0;
    for (int distance = 0; distance <= reach; ++distance)
    {
        const float ratio = static_cast<float>(distance) / deviation;
        weights.push_back(std::exp(-ratio * ratio / 2));
        sum += distance == 0 ? weights.back() : 2 * weights.back();
    }
    for (auto& weight : weights)
        weight /= sum;
    return weights;
}

/// Blurs lines of samples; the outside of a line is dark (RQ-DSN-007, FACT-XPC-1174).
/// @param step    from one sample of a line to the next
/// @param stride  from one line to the next
void blurLines(std::vector<float>& samples, const std::vector<float>& weights, int length, int step, int lines, int stride)
{
    const std::vector<float> source = samples;
    const auto at = [step, stride](int line, int place) { return static_cast<std::size_t>(line * stride + place * step); };
    const int reach = static_cast<int>(weights.size()) - 1;
    for (int line = 0; line < lines; ++line)
        for (int place = 0; place < length; ++place)
        {
            float sum = 0;
            for (int other = std::max(0, place - reach); other <= std::min(length - 1, place + reach); ++other)
                sum += source[at(line, other)] * weights[static_cast<std::size_t>(std::abs(other - place))];
            samples[at(line, place)] = sum;
        }
}

/// Gaussian blur of an image of one channel, one direction after the other (RQ-DSN-007, FACT-XPC-1174). Those of JUCE are
/// a box blur, or cut the curve and work in both directions at once, which is much longer.
void blur(juce::Image& mask, float deviation)
{
    const int width = mask.getWidth();
    const int height = mask.getHeight();
    const auto weights = gaussianWeights(deviation);
    juce::Image::BitmapData pixels(mask, juce::Image::BitmapData::readWrite);
    std::vector<float> samples;
    samples.reserve(static_cast<std::size_t>(width * height));
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            samples.push_back(static_cast<float>(*pixels.getPixelPointer(x, y)));
    blurLines(samples, weights, width, 1, height, width);
    blurLines(samples, weights, height, width, width, 1);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            *pixels.getPixelPointer(x, y)
                = static_cast<juce::uint8>(std::lround(samples[static_cast<std::size_t>(y * width + x)]));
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
    constexpr float reach = visibleDeviations * design::displayGlowRadius;
    return static_cast<int>(std::ceil(reach * static_cast<float>(cellWidth)));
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
