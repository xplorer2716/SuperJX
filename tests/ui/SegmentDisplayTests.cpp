// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/DisplayLayout.hpp"
#include "plugin/ui/Glass.hpp"
#include "plugin/ui/SegmentDisplay.hpp"
#include "plugin/ui/SegmentShapes.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace design = superjx::design;
using namespace superjx::plugin::ui;

namespace
{

constexpr float fullScale = 1.0F;
constexpr float doubleScale = 2.0F;
constexpr DisplayKind everyKind[]{DisplayKind::main, DisplayKind::toneName, DisplayKind::connectionState};
constexpr DisplayKind smallKinds[]{DisplayKind::toneName, DisplayKind::connectionState};

/// Image of a display alone, in memory, at a scale and at a place in physical pixels (RQ-DSN-007, RQ-DSN-008).
juce::Image drawn(SegmentDisplay& display, float scale, juce::Point<float> place = {})
{
    const auto pixels = [scale](int length) { return static_cast<int>(std::ceil(static_cast<float>(length) * scale)) + 1; };
    juce::Image image(juce::Image::ARGB, pixels(display.getWidth()), pixels(display.getHeight()), true,
                      juce::SoftwareImageType());
    juce::Graphics g(image);
    g.addTransform(juce::AffineTransform::scale(scale).translated(place));
    display.paint(g);
    return image;
}

/// Image of a display that shows one line (RQ-DSN-007).
juce::Image drawnText(DisplayKind kind, const juce::String& text, float scale, bool isEnabled = true)
{
    SegmentDisplay display(kind);
    display.setLine(0, text);
    display.setEnabled(isEnabled);
    return drawn(display, scale);
}

/// Pixels of one cell (RQ-DSN-007).
juce::Image cellOf(const juce::Image& image, const CellGrid& grid, int row, int column)
{
    return image.getClippedImage({grid.left + column * grid.cellWidth, grid.top + row * grid.linePitch, grid.cellWidth,
                                  grid.cellHeight});
}

/// Image of a Tone name that shows nothing but the point of its first cell (RQ-DSN-007).
juce::Image drawnMark(float scale, bool isEnabled = true)
{
    SegmentDisplay display(DisplayKind::toneName);
    display.setEditMark(0, 0, true);
    display.setEnabled(isEnabled);
    return drawn(display, scale);
}

/// Colour of an unlit segment on the glass (RQ-DSN-007).
juce::Colour unlitColour()
{
    return toJuce(design::displayGlass)
        .overlaidWith(toJuce(design::displayPhosphor).withAlpha(design::displayUnlit))
        .overlaidWith(toJuce(design::displayUnlitSegment).withAlpha(design::displayUnlitVeil));
}

/// Dust and smears of the main display at full or double scale, at the place that they have in its image (RQ-DSN-013).
juce::Image textureOf(float scale)
{
    constexpr float left = design::displayBevel + design::displayStrip;
    const auto measures = measuresOf(DisplayKind::main);
    const auto pixels = [scale](float length) { return juce::roundToInt(length * scale); };
    juce::Image image(juce::Image::ARGB, pixels(measures.width()), pixels(measures.height()), true, juce::SoftwareImageType());
    juce::Graphics g(image);
    g.drawImageAt(glassTexture(pixels(measures.width() - 2 * left), pixels(measures.glassHeight), scale), pixels(left),
                  pixels(design::displayBevel));
    return image;
}

/// Largest difference between the channels of two colours (RQ-DSN-007).
int distance(juce::Colour first, juce::Colour second)
{
    return std::max({std::abs(first.getRed() - second.getRed()), std::abs(first.getGreen() - second.getGreen()),
                     std::abs(first.getBlue() - second.getBlue())});
}

/// Largest difference between the pixels of two images of the same size (RQ-GUI-010, RQ-DSN-008).
int distance(const juce::Image& first, const juce::Image& second)
{
    REQUIRE(first.getBounds() == second.getBounds());
    int largest = 0;
    for (int y = 0; y < first.getHeight(); ++y)
        for (int x = 0; x < first.getWidth(); ++x)
            largest = std::max(largest, distance(first.getPixelAt(x, y), second.getPixelAt(x, y)));
    return largest;
}

/// Light added by a text to an empty display on the vertical line through the left half of the middle bar of the first
/// character, from the axis of this bar downwards (RQ-DSN-007).
std::vector<float> lightBelowDash(float scale, bool isEnabled)
{
    const auto lit = drawnText(DisplayKind::toneName, "-", scale, isEnabled);
    const auto empty = drawnText(DisplayKind::toneName, "", scale, isEnabled);
    const auto grid = gridAt(measuresOf(DisplayKind::toneName), scale);
    const auto width = static_cast<float>(grid.cellWidth);
    const float barCentre = design::displaySegmentLeft + (design::displaySegmentRight - design::displaySegmentLeft) / 4;
    const int x = grid.left + static_cast<int>(barCentre * width);
    std::vector<float> light;
    for (int y = grid.top; y < grid.top + grid.cellHeight; ++y)
        light.push_back(static_cast<float>(lit.getPixelAt(x, y).getGreen() - empty.getPixelAt(x, y).getGreen()));
    return light;
}

/// Thickness in pixels of the middle bar: sum of its light, divided by that of a pixel wholly lit (RQ-DSN-007).
float barThickness(float scale)
{
    // An unavailable display has no glow, which would be added to the segment
    float sum = 0;
    for (const float level : lightBelowDash(scale, false))
        sum += level;
    return sum / static_cast<float>(toJuce(design::textDisabled).getGreen() - unlitColour().getGreen());
}

/// Distance in pixels from the axis of the middle bar to the place where its glow has a tenth of its strength
/// (RQ-DSN-007).
float glowReach(float scale)
{
    const auto light = lightBelowDash(scale, true);
    const float limit = design::displayGlowLevel * static_cast<float>(toJuce(design::displayPhosphor).getGreen()) / 10;
    const auto grid = gridAt(measuresOf(DisplayKind::toneName), scale);
    const float axis = (design::displaySegmentTop + design::displaySegmentBottom) / 2 * static_cast<float>(grid.cellWidth);
    for (auto y = static_cast<std::size_t>(axis) + 1; y < light.size(); ++y)
        if (light[y] < limit)
        {
            const float part = (light[y - 1] - limit) / (light[y - 1] - light[y]);
            return static_cast<float>(y - 1) + part + 0.5F - axis;
        }
    FAIL("the glow does not end");
    return 0;
}

/// Light of two layers, one over the other (RQ-DSN-007).
float together(float first, float second)
{
    return 1 - (1 - first) * (1 - second);
}

/// Light of the middle bar at a distance below its axis, from 0 to 1 and in fractions of the cell: a bar of a width, blurred
/// by a Gaussian curve (RQ-DSN-007).
float blurredBar(float distance, float x, float width, float radius)
{
    const auto covered = [radius](float from, float to) {
        const auto below = [radius](float place) { return std::erf(place / radius / std::sqrt(2.0F)) / 2; };
        return below(to) - below(from);
    };
    return covered(distance - width / 2, distance + width / 2)
           * covered(design::displaySegmentLeft + design::displaySegmentGap - x,
                     design::displaySegmentRight - design::displaySegmentGap - x);
}

/// Haze and glow of the middle bar (RQ-DSN-007).
float expectedGlow(float distance, float x)
{
    return together(design::displayHazeLevel * blurredBar(distance, x, design::displayHazeWidth, design::displayHazeRadius),
                    design::displayGlowLevel * blurredBar(distance, x, design::displayGlowWidth, design::displayGlowRadius));
}

/// Light of a disc at a distance from its centre, from 0 to 1 and in fractions of the cell, blurred by a Gaussian curve
/// (RQ-DSN-007).
float blurredDisc(float distance, float diameter, float deviation)
{
    constexpr int steps = 100;
    const float radius = diameter / 2;
    const float step = diameter / steps;
    const float variance = deviation * deviation;
    float sum = 0;
    for (int row = 0; row < steps; ++row)
        for (int column = 0; column < steps; ++column)
        {
            const float x = (static_cast<float>(column) + 0.5F) * step - radius;
            const float y = (static_cast<float>(row) + 0.5F) * step - radius;
            if (std::hypot(x, y) <= radius)
                sum += std::exp(-((x - distance) * (x - distance) + y * y) / (2 * variance));
        }
    return sum * step * step / (juce::MathConstants<float>::twoPi * variance);
}

/// Haze and glow of a point, whose disc is wider than a segment by the gap (RQ-DSN-007).
float expectedPointGlow(float distance)
{
    const auto disc = [distance](float width, float radius)
    { return blurredDisc(distance, width + design::displaySegmentGap, radius); };
    return together(design::displayHazeLevel * disc(design::displayHazeWidth, design::displayHazeRadius),
                    design::displayGlowLevel * disc(design::displayGlowWidth, design::displayGlowRadius));
}

/// Row of the middle bar of the first character of a line, drawn alone (RQ-DSN-007).
int rowOfDash(DisplayKind kind, int line, float scale)
{
    SegmentDisplay display(kind);
    display.setEnabled(false); // no glow
    const auto empty = drawn(display, scale);
    display.setLine(line, "-");
    const auto image = drawn(display, scale);
    int row = -1;
    int brightest = 0;
    for (int y = 0; y < image.getHeight(); ++y)
        for (int x = 0; x < image.getWidth(); ++x)
        {
            const int light = distance(image.getPixelAt(x, y), empty.getPixelAt(x, y));
            if (light > brightest)
            {
                brightest = light;
                row = y;
            }
        }
    return row;
}

/// Shapes drawn by hand, independently of the table of masks (RQ-GUI-010, FACT-PHO-009, FACT-PHO-057). A character takes
/// five columns, then one for its point; its rows are the top bar, the upper half, the middle bar, the lower half and the
/// bottom bar. The colon, which is not made of the segments, has its own scenarios.
struct Drawing
{
    std::string_view characters;
    std::string_view rows[5];
};
constexpr Drawing drawings[]{
    {"ABCDEFGHI",
     {"  -     -     -     -     -     -     -           -   ",
      "|   |   | | |       | | |     |     |     |   |   |   ",
      " - -     -               - -   - -     -   - -        ",
      "|   |   | | |       | | |     |     |   | |   |   |   ",
      "        -     -     -     -           -           -   "}},
    {"JKLMNOPQR",
     {"                                -     -     -     -   ",
      "    | |  /  |     |\\ /| |\\  | |   | |   | |   | |   | ",
      "       -                             - -         - -  ",
      "|   | |  \\  |     |   | |  \\| |   | |     |  \\| |  \\  ",
      "  -           -                 -           -         "}},
    {"STUVWXYZ",
     {"  -     -                                   -   ",
      " \\      |   |   | |  /  |   |  \\ /   \\ /     /  ",
      "   -                                            ",
      "    |   |   |   | |/    |/ \\|  / \\    |    /    ",
      "  -           -                             -   "}},
    {"0123456789",
     {"  -           -     -           -     -     -     -     -   ",
      "|  /|    /|     |     | |   | |     |     |   | |   | |   | ",
      "             - -   - -   - -   - -   - -         - -   - -  ",
      "|/  |     | |         |     |     | |   |     | |   |     | ",
      "  -           -     -           -     -           -     -   "}},
    {"!\"#$%&'()*",
     {"                    -           -                           ",
      "    |   | |   | | | |   |\\|/   \\|     |      /   \\     \\|/  ",
      "             - -   - -   - -   -                       - -  ",
      "    |         | |   | |  /|\\| |  \\           \\   /     /|\\  ",
      "              -     -           -                           "}},
    {"+,-./;<=>?",
     {"                                                        -   ",
      "  |                        /    |      /         \\        | ",
      " - -         - -                     -     - -     -     -  ",
      "  |    /           /     /     /       \\         /      |   ",
      "                                            -               "}},
    {"@[\\]^_`{|}~",
     {"  -     -           -                       -           -         ",
      "| | | | |    \\        |              \\     \\      |      /     /  ",
      "   -                                       -             -   - -  ",
      "|     | |      \\      |  / \\               /      |      \\   /    ",
      "  -     -           -           -           -           -         "}},
};

/// Centre of an element of a cell, in the rows and the columns of a drawing (RQ-DSN-007).
struct Place
{
    std::size_t row;
    std::size_t column;
};
constexpr std::size_t drawingWidth = 6;

/// The fourteen segments of the JX-10, whose top and bottom bars are in one piece, then its point (RQ-DSN-007,
/// FACT-PHO-057, FACT-PHO-058).
constexpr Place places[]{{0, 2}, {1, 0}, {1, 1}, {1, 2}, {1, 3}, {1, 4}, {2, 1}, {2, 3},
                         {3, 0}, {3, 1}, {3, 2}, {3, 3}, {3, 4}, {4, 2}, {4, 5}};

/// Pixel at the centre of an element, from the upper left corner of its cell (RQ-DSN-007).
juce::Point<int> pixelOf(const Place& place, const CellGrid& grid)
{
    constexpr float columnStep = (design::displaySegmentRight - design::displaySegmentLeft) / 4;
    constexpr float rowStep = (design::displaySegmentBottom - design::displaySegmentTop) / 4;
    const bool isPoint = place.column == drawingWidth - 1;
    float x = isPoint ? design::displaySegmentRight + design::displaySegmentStroke
                      : design::displaySegmentLeft + columnStep * static_cast<float>(place.column);
    const float y = isPoint ? design::displaySegmentBottom + design::displaySegmentStroke
                            : design::displaySegmentTop + rowStep * static_cast<float>(place.row);
    x += design::displaySlant * ((design::displaySegmentTop + design::displaySegmentBottom) / 2 - y);
    const auto width = static_cast<float>(grid.cellWidth);
    return {static_cast<int>(x * width), static_cast<int>(y * width)};
}

/// Whether a pixel is on a lit segment; the glow has little red (RQ-DSN-007).
bool isLit(juce::Colour pixel)
{
    return pixel.getRed() > design::displayPhosphorCore.red / 2;
}

/// Counts the requests to draw a component again (RQ-GUI-016).
class RequestCounter final : public juce::CachedComponentImage
{
public:
    explicit RequestCounter(int& number) : requests(number) {}
    void paint(juce::Graphics&) override {}
    bool invalidateAll() override { ++requests; return true; }
    bool invalidate(const juce::Rectangle<int>&) override { ++requests; return true; }
    void releaseResources() override {}

private:
    int& requests;
};

/// Event of the pointer over a component, without a screen (RQ-DSN-014).
juce::MouseEvent pointerEvent(juce::Component& component)
{
    const juce::Point<float> place;
    return {juce::Desktop::getInstance().getMainMouseSource(), place, juce::ModifierKeys(), 0, 0, 0, 0, 0,
            &component, &component, juce::Time(), place, juce::Time(), 0, false};
}

/// Colours in the middle of the four edges of a display, at full scale (RQ-DSN-014).
std::vector<juce::Colour> edges(const juce::Image& image, const juce::Component& display)
{
    const int right = display.getWidth() - 1;
    const int bottom = display.getHeight() - 1;
    return {image.getPixelAt(right / 2, 0), image.getPixelAt(right / 2, bottom), image.getPixelAt(0, bottom / 2),
            image.getPixelAt(right, bottom / 2)};
}

} // namespace

SCENARIO("A token colour keeps its channels in JUCE", "[RQ-DSN-003][DEC-DSN-004]")
{
    GIVEN("a colour with three different channels")
    {
        constexpr design::Colour colour{1, 2, 3};
        THEN("the JUCE colour has the same ones and is opaque")
        {
            const auto converted = toJuce(colour);
            CHECK(converted.getRed() == colour.red);
            CHECK(converted.getGreen() == colour.green);
            CHECK(converted.getBlue() == colour.blue);
            CHECK(converted.isOpaque());
        }
    }
}

SCENARIO("The unlit segments of an empty display are visible", "[RQ-DSN-007][RQ-DSN-010]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    const auto kind = GENERATE(from_range(everyKind));
    const float scale = GENERATE(design::canvasScaleMinimum, fullScale, doubleScale);
    GIVEN("a display without text")
    {
        SegmentDisplay display(kind);
        const auto image = drawn(display, scale);
        const auto measures = measuresOf(kind);
        const auto grid = gridAt(measures, scale);

        THEN("the fourteen segments and the point of each cell are a little lighter than the glass beside them")
        {
            // Difference of an unlit segment with the glass; less when a thin segment lies across several pixels
            const int step = unlitColour().getGreen() - toJuce(design::displayGlass).getGreen();
            const bool isThin = scale < doubleScale;
            const int smallestStep = isThin ? step / 4 : step / 2;
            const auto greenAt = [&image](int x, int y) { return static_cast<int>(image.getPixelAt(x, y).getGreen()); };
            // Glass on the same row, outside the characters and the reflection
            const int free = juce::roundToInt((measures.bevel + measures.strip + measures.padding / 4) * scale);
            const auto texture = kind == DisplayKind::main ? textureOf(scale) : juce::Image{};
            const auto isClean = [&texture](int x, int y) {
                for (int nearX = x - 2; nearX <= x + 2; ++nearX)
                    for (int nearY = y - 2; nearY <= y + 2; ++nearY)
                        if (texture.isValid() && !texture.getPixelAt(nearX, nearY).isTransparent())
                            return false;
                return true;
            };
            int cleanPlaces = 0;
            const int reflection = kind == DisplayKind::main ? step / 2 : 0;
            int cells = 0;
            for (int row = 0; row < measures.rows; ++row)
                for (int column = 0; column < measures.columns; ++column, ++cells)
                {
                    for (const auto& place : places)
                    {
                        INFO("row " << row << ", column " << column << ", element " << place.row << ", " << place.column);
                        const auto pixel = pixelOf(place, grid);
                        const int x = grid.left + column * grid.cellWidth + pixel.x;
                        const int y = grid.top + row * grid.linePitch + pixel.y;
                        int light = greenAt(x, y);
                        if (isThin)
                            for (const int next : {-1, 1})
                                light = std::max({light, greenAt(x + next, y), greenAt(x, y + next)});
                        if (!isClean(x, y) || !isClean(free, y))
                            continue; // dust or a smear there
                        ++cleanPlaces;
                        light -= greenAt(free, y);
                        CHECK(light >= smallestStep);
                        CHECK(light <= step + reflection + 2);
                    }
                }
            CHECK(cells == measures.rows * measures.columns);
            CHECK(cleanPlaces > cells * static_cast<int>(std::size(places)) / 2);
        }
    }
}

SCENARIO("A lit segment has the colour of the phosphor core", "[RQ-DSN-007]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    const auto kind = GENERATE(from_range(everyKind));
    GIVEN("a display whose last cell shows a vertical bar")
    {
        const auto measures = measuresOf(kind);
        const auto grid = gridAt(measures, doubleScale);
        const auto image
            = drawnText(kind, juce::String::repeatedString(" ", measures.columns - 1) + "|", doubleScale);
        const auto cell = cellOf(image, grid, 0, measures.columns - 1);

        THEN("the brightest pixel is exactly display.phosphorCore, and the glow beside it is greener than the glass")
        {
            int core = 0;
            for (int y = 0; y < cell.getHeight(); ++y)
                for (int x = 0; x < cell.getWidth(); ++x)
                    core += cell.getPixelAt(x, y) == toJuce(design::displayPhosphorCore) ? 1 : 0;
            CHECK(core >= grid.cellWidth / 2);
            const auto beside = cell.getPixelAt(cell.getWidth() / 2 + grid.cellWidth / 7, cell.getWidth() / 3);
            CHECK(beside.getGreen() > beside.getRed() + 30);
        }
    }
}

SCENARIO("Each character lights its own segments", "[RQ-GUI-010][DEC-DSN-008]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    const auto drawing = GENERATE(from_range(drawings));
    GIVEN("characters, and their shapes drawn by hand")
    {
        const auto grid = gridAt(measuresOf(DisplayKind::toneName), doubleScale);
        for (const auto row : drawing.rows)
            REQUIRE(row.size() == drawingWidth * drawing.characters.size());

        THEN("the lit segments and the lit point are those of the drawing, and no other")
        {
            for (std::size_t index = 0; index < drawing.characters.size(); ++index)
            {
                const char character = drawing.characters[index];
                const auto cell = cellOf(drawnText(DisplayKind::toneName, juce::String::charToString(character), doubleScale),
                                         grid, 0, 0);
                for (const auto& place : places)
                {
                    INFO(character << ", row " << place.row << ", column " << place.column);
                    const bool isExpected = drawing.rows[place.row][drawingWidth * index + place.column] != ' ';
                    CHECK(isLit(cell.getPixelAt(pixelOf(place, grid).x, pixelOf(place, grid).y)) == isExpected);
                }
            }
        }
    }
}

SCENARIO("The top and bottom bars are in one piece, the middle one in two", "[RQ-DSN-007][DEC-DSN-008]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("a letter E and a hyphen")
    {
        const auto grid = gridAt(measuresOf(DisplayKind::toneName), doubleScale);
        const auto darkAlong = [&grid](const char* text, std::size_t row) {
            const auto cell = cellOf(drawnText(DisplayKind::toneName, text, doubleScale), grid, 0, 0);
            const int from = pixelOf({row, 1}, grid).x;
            const int to = pixelOf({row, 3}, grid).x;
            int dark = 0;
            for (int x = from; x <= to; ++x)
                dark += isLit(cell.getPixelAt(x, pixelOf({row, 1}, grid).y)) ? 0 : 1;
            return dark;
        };
        THEN("no pixel is dark along the bars of the E, and the bar of the hyphen has a gap")
        {
            CHECK(darkAlong("E", 0) == 0);
            CHECK(darkAlong("E", 4) == 0);
            CHECK(darkAlong("-", 2) > 0);
        }
    }
}

SCENARIO("A colon is two dots", "[RQ-GUI-010][DEC-DSN-008]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("a colon on the Tone name")
    {
        const auto grid = gridAt(measuresOf(DisplayKind::toneName), doubleScale);
        const auto cell = cellOf(drawnText(DisplayKind::toneName, ":", doubleScale), grid, 0, 0);
        const auto isLitAt = [&](const Place& place, int below) {
            return isLit(cell.getPixelAt(pixelOf(place, grid).x, pixelOf(place, grid).y + below));
        };
        THEN("the middles of both central verticals are lit, but not their ends")
        {
            const int away = grid.cellWidth / 6;
            for (const std::size_t row : {std::size_t{1}, std::size_t{3}})
            {
                CHECK(isLitAt({row, 2}, 0));
                CHECK_FALSE(isLitAt({row, 2}, away));
                CHECK_FALSE(isLitAt({row, 2}, -away));
            }
        }
    }
}

SCENARIO("The dots of a colon are in the middle of each half of the cell", "[RQ-GUI-010][DEC-DSN-008]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("a colon on an unavailable display, so without glow")
    {
        const auto grid = gridAt(measuresOf(DisplayKind::toneName), doubleScale);
        const auto width = static_cast<float>(grid.cellWidth);
        const auto cell = cellOf(drawnText(DisplayKind::toneName, ":", doubleScale, false), grid, 0, 0);
        const auto unlit = cellOf(drawnText(DisplayKind::toneName, "", doubleScale, false), grid, 0, 0);
        constexpr float middle = (design::displaySegmentTop + design::displaySegmentBottom) / 2;
        const int middleRow = static_cast<int>(middle * width);

        THEN("the centre of the light of each half is there, to within a hundredth of the cell")
        {
            const auto checkHalf = [&](int from, int to, float height) {
                float sum = 0;
                juce::Point<float> moment;
                for (int y = from; y < to; ++y)
                    for (int x = 0; x < cell.getWidth(); ++x)
                    {
                        const auto light = static_cast<float>(distance(cell.getPixelAt(x, y), unlit.getPixelAt(x, y)));
                        sum += light;
                        moment += juce::Point<float>(static_cast<float>(x) + 0.5F, static_cast<float>(y) + 0.5F) * light;
                    }
                constexpr float centre = (design::displaySegmentLeft + design::displaySegmentRight) / 2;
                constexpr float measureError = 0.01F;
                REQUIRE(sum > 0);
                CHECK(moment.y / sum / width == Catch::Approx(height).margin(measureError));
                CHECK(moment.x / sum / width
                      == Catch::Approx(centre + design::displaySlant * (middle - height)).margin(measureError));
            };
            checkHalf(0, middleRow, (design::displaySegmentTop + middle) / 2);
            checkHalf(middleRow, cell.getHeight(), (middle + design::displaySegmentBottom) / 2);
        }
    }
}

SCENARIO("A lower case letter is shown as its capital", "[RQ-GUI-010][DEC-DSN-008]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("the Tone name")
    {
        WHEN("it is given lower case letters")
        {
            SegmentDisplay display(DisplayKind::toneName);
            display.setLine(0, "brassxyz");
            THEN("it shows the capitals, and keeps the text that it was given")
            {
                CHECK(distance(drawn(display, fullScale), drawnText(DisplayKind::toneName, "BRASSXYZ", fullScale)) == 0);
                CHECK(display.line(0) == "brassxyz");
            }
        }
    }
}

SCENARIO("The glow of the point goes beyond its lit dot", "[RQ-DSN-007][DEC-DSN-008]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("a point on the Tone name")
    {
        const auto grid = gridAt(measuresOf(DisplayKind::toneName), doubleScale);
        const auto width = static_cast<float>(grid.cellWidth);
        const auto lit = drawnMark(doubleScale);
        const auto empty = drawnText(DisplayKind::toneName, "", doubleScale);
        THEN("around the dot, it has the strength and the width of the tokens")
        {
            constexpr float middle = (design::displaySegmentTop + design::displaySegmentBottom) / 2;
            constexpr float centreY = design::displaySegmentBottom + design::displaySegmentStroke;
            constexpr float centreX = design::displaySegmentRight + design::displaySegmentStroke
                                      + design::displaySlant * (middle - centreY);
            const float nearest = (design::displaySegmentStroke + design::displaySegmentGap) / 2 + 1 / width;
            constexpr float farthest = 2 * design::displayGlowRadius;
            int pixels = 0;
            for (int y = 0; y < lit.getHeight(); ++y)
                for (int x = 0; x < lit.getWidth(); ++x)
                {
                    const float away = std::hypot((static_cast<float>(x - grid.left) + 0.5F) / width - centreX,
                                                  (static_cast<float>(y - grid.top) + 0.5F) / width - centreY);
                    if (away < nearest || away > farthest)
                        continue;
                    INFO("distance " << away);
                    const auto background = static_cast<float>(empty.getPixelAt(x, y).getGreen());
                    const float glow = (static_cast<float>(lit.getPixelAt(x, y).getGreen()) - background)
                                       / (static_cast<float>(design::displayPhosphor.green) - background);
                    CHECK(glow == Catch::Approx(expectedPointGlow(away)).margin(0.03));
                    ++pixels;
                }
            CHECK(pixels > 50);
        }
    }
}

SCENARIO("The point is round and larger than a segment is thick", "[RQ-DSN-007][DEC-DSN-008]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("a point on an unavailable display, so without glow")
    {
        const auto grid = gridAt(measuresOf(DisplayKind::toneName), doubleScale);
        const auto width = static_cast<float>(grid.cellWidth);
        const auto cell = cellOf(drawnMark(doubleScale, false), grid, 0, 0);
        const auto unlit = cellOf(drawnText(DisplayKind::toneName, "", doubleScale, false), grid, 0, 0);

        THEN("its light has the area of a disc as wide as a segment and a gap")
        {
            float light = 0;
            for (int y = 0; y < cell.getHeight(); ++y)
                for (int x = 0; x < cell.getWidth(); ++x)
                    light += static_cast<float>(distance(cell.getPixelAt(x, y), unlit.getPixelAt(x, y)));
            const auto centre = pixelOf({4, 5}, grid);
            const auto full =
                static_cast<float>(distance(cell.getPixelAt(centre.x, centre.y), unlit.getPixelAt(centre.x, centre.y)));
            const float radius = (design::displaySegmentStroke + design::displaySegmentGap) / 2 * width;
            CHECK(light / full == Catch::Approx(juce::MathConstants<float>::pi * radius * radius).epsilon(0.1));
        }
    }
}

SCENARIO("Two segments that meet leave a gap", "[RQ-DSN-007]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("the two segments of an exclamation mark, one above the other")
    {
        const auto grid = gridAt(measuresOf(DisplayKind::toneName), doubleScale);
        const auto width = static_cast<float>(grid.cellWidth);
        const auto cell = cellOf(drawnText(DisplayKind::toneName, "!", doubleScale, false), grid, 0, 0);
        const auto unlit = cellOf(drawnText(DisplayKind::toneName, "", doubleScale, false), grid, 0, 0);
        const auto lightOn = [&](int y) {
            float light = 0;
            for (int x = cell.getWidth() / 2; x < cell.getWidth(); ++x)
                light += static_cast<float>(distance(cell.getPixelAt(x, y), unlit.getPixelAt(x, y)));
            return light;
        };
        THEN("the light missing between them has the length of the gap of both")
        {
            const int middle = static_cast<int>((design::displaySegmentTop + design::displaySegmentBottom) / 2 * width);
            constexpr int near = 4;
            const float full = lightOn(middle - near);
            float missing = 0;
            for (int y = middle - near; y <= middle + near; ++y)
                missing += 1 - lightOn(y) / full;
            CHECK(missing == Catch::Approx(2 * design::displaySegmentGap * width).margin(0.4));
        }
    }
}

SCENARIO("The segments lean to the right", "[RQ-DSN-007]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("a vertical bar on the Tone name")
    {
        const auto grid = gridAt(measuresOf(DisplayKind::toneName), doubleScale);
        const auto cell = cellOf(drawnText(DisplayKind::toneName, "|", doubleScale, false), grid, 0, 0);
        const auto width = static_cast<float>(grid.cellWidth);

        THEN("its top is further to the right than its bottom, by the slant of the token")
        {
            const auto unlit = cellOf(drawnText(DisplayKind::toneName, "", doubleScale, false), grid, 0, 0);
            const auto centreOn = [&](float height) {
                const int y = static_cast<int>(height * width);
                float sum = 0;
                float moment = 0;
                for (int x = 0; x < cell.getWidth(); ++x)
                {
                    const auto light = static_cast<float>(distance(cell.getPixelAt(x, y), unlit.getPixelAt(x, y)));
                    sum += light;
                    moment += light * static_cast<float>(x);
                }
                return moment / sum;
            };
            constexpr float high = 0.3F;
            constexpr float low = 1.0F;
            CHECK(centreOn(high) - centreOn(low) == Catch::Approx(design::displaySlant * (low - high) * width).margin(0.3));
        }
    }
}

SCENARIO("The point is the mark of an edited cell", "[RQ-DSN-007][RQ-GUI-010][DEC-DSN-008]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("the characters from 20H to 7EH")
    {
        const auto grid = gridAt(measuresOf(DisplayKind::toneName), doubleScale);
        const auto point = pixelOf({4, 5}, grid);
        SegmentDisplay display(DisplayKind::toneName);
        const auto isPointLit = [&](int column)
        { return isLit(cellOf(drawn(display, doubleScale), grid, 0, column).getPixelAt(point.x, point.y)); };
        THEN("the point is lit in a marked cell, whatever its character, and in no other")
        {
            for (char character = firstCharacter; character <= lastCharacter; ++character)
            {
                INFO("character " << character);
                display.setLine(0, juce::String::repeatedString(juce::String::charToString(character), 2));
                CHECK_FALSE(isPointLit(1));
                display.setEditMark(0, 1, true);
                CHECK(isPointLit(1));
                CHECK_FALSE(isPointLit(0));
                display.setEditMark(0, 1, false);
            }
        }
        THEN("the full stop and the comma have the same shape")
        {
            CHECK(distance(drawnText(DisplayKind::toneName, ".", doubleScale),
                           drawnText(DisplayKind::toneName, ",", doubleScale)) == 0);
        }
    }
}

SCENARIO("The diagonals leave the corners and the centre of the cell", "[RQ-DSN-007][DEC-DSN-008]")
{
    GIVEN("the four diagonals of an X, without their slant")
    {
        auto shape = shapeOf('X');
        REQUIRE(shape.strokes.size() == 4);
        constexpr float centre = (design::displaySegmentLeft + design::displaySegmentRight) / 2;
        constexpr float middle = (design::displaySegmentTop + design::displaySegmentBottom) / 2;
        THEN("each starts at the distances of the tokens, and points to the centre")
        {
            for (const auto& stroke : shape.strokes)
            {
                const auto upright = [](float x, float y) { return x - design::displaySlant * (middle - y); };
                const float startX = std::abs(upright(stroke.startX, stroke.startY) - centre);
                const float startY = std::abs(stroke.startY - middle);
                const float endX = std::abs(upright(stroke.endX, stroke.endY) - centre);
                const float endY = std::abs(stroke.endY - middle);
                constexpr float error = 0.0001F;
                CHECK(startX == Catch::Approx(centre - design::displaySegmentLeft - design::displayDiagonalSide).margin(error));
                CHECK(startY == Catch::Approx(middle - design::displaySegmentTop - design::displayDiagonalBar).margin(error));
                CHECK(std::hypot(endX, endY) == Catch::Approx(design::displayDiagonalCentre).margin(error));
                CHECK(endX * startY == Catch::Approx(endY * startX).margin(error));
            }
        }
    }
}

SCENARIO("The glass of the main display has a fixed texture", "[RQ-DSN-007][RQ-DSN-013][DEC-DSN-008]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    const float scale = GENERATE(design::canvasScaleMinimum, fullScale, doubleScale);
    GIVEN("two texts with the same first character")
    {
        const auto grid = gridAt(measuresOf(DisplayKind::main), scale);
        const auto first = drawnText(DisplayKind::main, "8     SOFT BRASS", scale);
        const auto second = drawnText(DisplayKind::main, "8     WARM PAD", scale);
        THEN("their common part, texture included, is the same to the pixel")
        {
            const juce::Rectangle<int> common{0, 0, grid.left + 3 * grid.cellWidth, first.getHeight()};
            CHECK(distance(first.getClippedImage(common), second.getClippedImage(common)) == 0);
        }
        THEN("the dust and the smears are there, never stronger than their tokens")
        {
            const auto texture = textureOf(scale);
            float strongest = 0;
            int marked = 0;
            for (int y = 0; y < texture.getHeight(); ++y)
                for (int x = 0; x < texture.getWidth(); ++x)
                {
                    const float alpha = texture.getPixelAt(x, y).getFloatAlpha();
                    strongest = std::max(strongest, alpha);
                    marked += alpha > 0 ? 1 : 0;
                }
            CHECK(marked > 100);
            CHECK(strongest > design::materialDust / 2);
            CHECK(strongest <= together(together(design::materialDust, design::materialDust), design::materialSmear));
        }
    }
}

SCENARIO("The haze stays on the glass", "[RQ-DSN-007][RQ-DSN-013]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    const auto kind = GENERATE(from_range(everyKind));
    GIVEN("a display full of light")
    {
        const auto measures = measuresOf(kind);
        const auto full = drawnText(kind, juce::String::repeatedString("8", measures.columns), fullScale);
        const auto empty = drawnText(kind, "", fullScale);
        THEN("its frame is that of an empty display")
        {
            const auto bounds = juce::Rectangle<int>{juce::roundToInt(measures.width()), juce::roundToInt(measures.height())};
            const auto glass = measures.bevel > 0 ? bounds.reduced(juce::roundToInt(measures.bevel + measures.strip),
                                                                   juce::roundToInt(measures.bevel))
                                                  : bounds.reduced(1);
            for (int y = 0; y < bounds.getHeight(); ++y)
                for (int x = 0; x < bounds.getWidth(); ++x)
                    if (!glass.contains(x, y) && full.getPixelAt(x, y) != empty.getPixelAt(x, y))
                        FAIL_CHECK("light on the frame at " << x << ", " << y);
        }
    }
}

SCENARIO("The characters from 20H to 7EH, lower case apart, have their own shape", "[RQ-GUI-010][DEC-DSN-008]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    // A difference that an eye can see, on a display whose lit segments are above 240
    constexpr int visible = 64;
    const auto kind = GENERATE(from_range(smallKinds));
    const float scale = GENERATE(design::canvasScaleMinimum, fullScale, doubleScale);
    GIVEN("the image of each of the 69 characters")
    {
        const auto grid = gridAt(measuresOf(kind), scale);
        const auto unlit = cellOf(drawnText(kind, "", scale), grid, 0, 0);
        std::vector<juce::Image> shapes;
        std::string characters;
        for (char character = firstCharacter; character <= lastCharacter; ++character)
            if (capitalOf(character) == character)
            {
                characters += character;
                shapes.push_back(cellOf(drawnText(kind, juce::String::charToString(character), scale), grid, 0, 0));
            }
        REQUIRE(shapes.size() == 69);

        THEN("the space alone is empty")
        {
            for (std::size_t index = 0; index < shapes.size(); ++index)
            {
                INFO("character " << characters[index]);
                const int difference = distance(shapes[index], unlit);
                CHECK((index == 0 ? difference == 0 : difference >= visible));
            }
        }
        THEN("no two are the same, except the full stop and the comma")
        {
            for (std::size_t first = 0; first < shapes.size(); ++first)
                for (std::size_t second = first + 1; second < shapes.size(); ++second)
                    if ((characters[first] != ',' || characters[second] != '.')
                        && distance(shapes[first], shapes[second]) < visible)
                        FAIL_CHECK("same shape: " << characters[first] << " and " << characters[second]);
        }
    }
}

SCENARIO("Thickness and glow follow the scale", "[RQ-DSN-007]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    const float scale = GENERATE(design::canvasScaleMinimum, fullScale);
    GIVEN("a scale and its double")
    {
        const float cell = static_cast<float>(gridAt(measuresOf(DisplayKind::toneName), scale).cellWidth);
        THEN("the thickness of a segment is its share of the cell, and doubles")
        {
            const float thickness = barThickness(scale);
            const float twice = barThickness(scale * 2);
            constexpr float measureError = 0.2F;
            CHECK(thickness == Catch::Approx(design::displaySegmentStroke * cell).margin(measureError));
            CHECK(twice == Catch::Approx(2 * thickness).margin(2 * measureError));
        }
        THEN("a display that was drawn at the first scale is drawn like a new one at the second")
        {
            SegmentDisplay display(DisplayKind::toneName);
            display.setLine(0, "8");
            const auto first = drawn(display, scale);
            CHECK(distance(drawn(display, scale * 2), drawnText(DisplayKind::toneName, "8", scale * 2)) == 0);
            CHECK(distance(drawn(display, scale), first) == 0);
        }
        THEN("the glow has the strength and the radius of its tokens beside the segment")
        {
            const auto light = lightBelowDash(scale, true);
            const auto grid = gridAt(measuresOf(DisplayKind::toneName), scale);
            const auto empty = cellOf(drawnText(DisplayKind::toneName, "", scale), grid, 0, 0);
            const int x = static_cast<int>(
                (design::displaySegmentLeft + (design::displaySegmentRight - design::displaySegmentLeft) / 4) * cell);
            const float axis = (design::displaySegmentTop + design::displaySegmentBottom) / 2;
            int rows = 0;
            for (std::size_t y = 0; y < light.size(); ++y)
            {
                const float below = (static_cast<float>(y) + 0.5F) / cell - axis;
                if (below < design::displaySegmentStroke / 2 + 1 / cell)
                    continue;
                INFO("distance " << below);
                const auto background = static_cast<float>(empty.getPixelAt(x, static_cast<int>(y)).getGreen());
                const float glow = light[y] / (static_cast<float>(design::displayPhosphor.green) - background);
                CHECK(glow == Catch::Approx(expectedGlow(below, (static_cast<float>(x) + 0.5F) / cell)).margin(0.04));
                ++rows;
            }
            CHECK(rows > 4);
        }
        THEN("the glow goes out of the segment, and twice as far when the scale doubles")
        {
            const float reach = glowReach(scale);
            CHECK(reach > (design::displaySegmentStroke / 2 + design::displayGlowRadius / 2) * cell);
            CHECK(glowReach(scale * 2) == Catch::Approx(2 * reach).margin(1.0));
        }
    }
}

SCENARIO("The same character has the same pixels along a line", "[RQ-DSN-008][DEC-DSN-008]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    constexpr float unevenScale = 1.37F;
    const auto place = GENERATE(juce::Point<float>{}, juce::Point<float>{0.4F, 0.3F});
    GIVEN("a scale of 137 %, on a whole pixel or not")
    {
        THEN("each character of the small displays is identical three times")
        {
            for (const auto kind : smallKinds)
            {
                const auto grid = gridAt(measuresOf(kind), unevenScale);
                SegmentDisplay display(kind);
                for (char character = firstCharacter; character <= lastCharacter; ++character)
                {
                    INFO("character " << character);
                    const auto one = juce::String::charToString(character);
                    display.setLine(0, " " + one + "  " + one + "  " + one);
                    const auto image = drawn(display, unevenScale, place);
                    const auto first = cellOf(image, grid, 0, 1);
                    CHECK(distance(first, cellOf(image, grid, 0, 4)) == 0);
                    CHECK(distance(first, cellOf(image, grid, 0, 7)) == 0);
                }
            }
        }
        THEN("a character stays as sharp as on a whole pixel")
        {
            const auto grid = gridAt(measuresOf(DisplayKind::toneName), unevenScale);
            SegmentDisplay display(DisplayKind::toneName);
            display.setLine(0, "8");
            // The gradient of the glass alone follows the fraction of a pixel
            constexpr int gradientStep = 2;
            CHECK(distance(cellOf(drawn(display, unevenScale), grid, 0, 0),
                           cellOf(drawn(display, unevenScale, place), grid, 0, 0)) <= gradientStep);
        }
        THEN("a character is identical on both lines of the main display, apart from its glass")
        {
            const auto measures = measuresOf(DisplayKind::main);
            const auto grid = gridAt(measures, unevenScale);
            const auto line = "8" + juce::String::repeatedString(" ", 6) + "8" + juce::String::repeatedString(" ", 23) + "8";
            const auto phosphor = toJuce(design::displayPhosphor);
            CharacterPainter painter;
            const auto image = painter.paint({line, line}, {}, measures, grid,
                                             {phosphor.withAlpha(design::displayUnlit), phosphor.withAlpha(design::displayHazeLevel),
                                              phosphor.withAlpha(design::displayGlowLevel), toJuce(design::displayPhosphorCore)});
            const int margin = CharacterPainter::marginFor(grid.cellWidth);
            const auto cellAt = [&](int row, int column) {
                return image.getClippedImage({margin + column * grid.cellWidth, margin + row * grid.linePitch, grid.cellWidth,
                                              grid.cellHeight});
            };
            for (int row = 0; row < 2; ++row)
            {
                CHECK(distance(cellAt(row, 0), cellAt(row, 7)) == 0);
                CHECK(distance(cellAt(row, 0), cellAt(row, 31)) == 0);
            }
        }
    }
}

SCENARIO("The cells never go out of the glass", "[RQ-DSN-008][DEC-DSN-008]")
{
    GIVEN("each display at each percentage of the window")
    {
        THEN("its cells are as large as whole pixels allow, and centred")
        {
            for (const auto kind : everyKind)
                for (int percent = 75; percent <= 200; ++percent)
                {
                    INFO("percent " << percent);
                    const float scale = static_cast<float>(percent) / 100;
                    const auto measures = measuresOf(kind);
                    const auto grid = gridAt(measures, scale);
                    const float side = (measures.bevel + measures.strip + measures.padding) * scale;
                    const float cell = measures.cellWidth * scale;
                    const float rest = measures.width() * scale - static_cast<float>(grid.left + grid.width);
                    CHECK(static_cast<float>(grid.cellWidth) <= cell + 0.01F);
                    CHECK(static_cast<float>(grid.cellWidth) > cell - 1);
                    CHECK(static_cast<float>(grid.left) >= side - 0.51F);
                    CHECK(std::abs(static_cast<float>(grid.left) - rest) <= 1.01F);
                    const float below = measures.height() * scale - static_cast<float>(grid.top + grid.height);
                    CHECK(static_cast<float>(grid.top) >= measures.bevel * scale);
                    CHECK(std::abs(static_cast<float>(grid.top) - below) <= 1.01F);
                }
        }
        THEN("a scale just below 2, as a square root gives it, has the cells of 2")
        {
            const auto measures = measuresOf(DisplayKind::main);
            CHECK(gridAt(measures, std::nextafter(doubleScale, 0.0F)).cellWidth == gridAt(measures, doubleScale).cellWidth);
            CHECK(gridAt(measures, doubleScale).cellWidth == 30);
        }
    }
}

SCENARIO("Each display has the size of the design system", "[RQ-DSN-007][RQ-DSN-013]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("the three displays")
    {
        THEN("their sizes are those written in section 2.7 of FTR-DSN-001")
        {
            const auto boundsOf = [](DisplayKind kind) { return SegmentDisplay(kind).getLocalBounds(); };
            CHECK(boundsOf(DisplayKind::main) == juce::Rectangle<int>(552, 70 + 2 * 7));
            CHECK(boundsOf(DisplayKind::toneName) == juce::Rectangle<int>(176, 28));
            CHECK(boundsOf(DisplayKind::connectionState) == juce::Rectangle<int>(216, 54));
        }
        THEN("they have 2 lines of 32, 1 of 10 and 2 of 20 characters")
        {
            CHECK(measuresOf(DisplayKind::main).rows * measuresOf(DisplayKind::main).columns == 2 * 32);
            CHECK(measuresOf(DisplayKind::toneName).rows * measuresOf(DisplayKind::toneName).columns == 10);
            CHECK(measuresOf(DisplayKind::connectionState).rows * measuresOf(DisplayKind::connectionState).columns == 2 * 20);
        }
    }
}

SCENARIO("The lines have the distance of the design system", "[RQ-DSN-007]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("a bar drawn on the first line, then on the second one")
    {
        THEN("both are 26 units apart on the main display and 23 on the connection state")
        {
            const auto pitchOf = [](DisplayKind kind) { return rowOfDash(kind, 1, doubleScale) - rowOfDash(kind, 0, doubleScale); };
            CHECK(pitchOf(DisplayKind::main) == 2 * 26);
            CHECK(pitchOf(DisplayKind::connectionState) == 2 * 23);
        }
    }
}

SCENARIO("The main display alone is raised", "[RQ-DSN-013]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("the main display")
    {
        SegmentDisplay display(DisplayKind::main);
        const auto image = drawn(display, fullScale);
        const int right = display.getWidth() - 1;
        const int bottom = display.getHeight() - 1;
        const int bevelMiddle = static_cast<int>(design::displayBevel / 2);
        const auto frame = static_cast<int>(design::displayBevel);

        THEN("each of its four bevels has its colour")
        {
            CHECK(image.getPixelAt(right / 2, bevelMiddle) == toJuce(design::surfaceBezelTop));
            CHECK(image.getPixelAt(bevelMiddle, bottom / 2) == toJuce(design::surfaceBezelSide));
            CHECK(image.getPixelAt(right - bevelMiddle, bottom / 2) == toJuce(design::surfaceBezelBottom));
            CHECK(image.getPixelAt(right / 2, bottom - bevelMiddle) == toJuce(design::surfaceBezelBottom));
        }
        THEN("both strips are grey, darker at the bottom, with a grain")
        {
            const auto width = static_cast<int>(design::displayStrip);
            const auto height = static_cast<int>(design::displayGlassHeight);
            for (const int left : {frame, right + 1 - frame - width})
            {
                const auto meanOf = [&](int top) {
                    int sum = 0;
                    for (int y = top; y < top + width; ++y)
                        for (int x = left; x < left + width; ++x)
                            sum += image.getPixelAt(x, y).getGreen();
                    return sum / (width * width);
                };
                CHECK(meanOf(frame) > meanOf(frame + height - width));
                CHECK(meanOf(frame + height - width) > toJuce(design::surfaceBezelTop).getGreen());
                int rough = 0;
                for (int y = frame; y < frame + height; ++y)
                    for (int x = left + 1; x < left + width; ++x)
                        rough += distance(image.getPixelAt(x, y), image.getPixelAt(x - 1, y)) > 3 ? 1 : 0;
                CHECK(rough > width * height / 10);
            }
        }
        THEN("its upper edge is lit, and so is a line below the glass")
        {
            const auto lit = [](design::Colour below, design::Colour light, float strength) {
                return toJuce(below).overlaidWith(toJuce(light).withAlpha(strength));
            };
            CHECK(distance(image.getPixelAt(right / 2, 0),
                           lit(design::surfaceBezelTop, design::borderHighlight, design::materialHighlight)) <= 2);
            const int belowGlass = frame + static_cast<int>(design::displayGlassHeight);
            CHECK(distance(image.getPixelAt(right / 2, belowGlass),
                           lit(design::surfaceBezelBottom, design::borderControl, design::materialLip)) <= 2);
        }
        THEN("the reflection has the place that it has on the mockup")
        {
            // Units of docs/mockup/superjx-window-v2.svg: glass at 395, 24; corners at 698.6, 830.16, 769.44 and 637.88
            constexpr float glassLeft = 395;
            const auto texture = textureOf(fullScale); // its dust and smears are not the reflection
            const auto glassX = frame + static_cast<int>(design::displayStrip);
            const auto height = static_cast<int>(design::displayGlassHeight);
            for (const int row : {2, height - 3}) // above and below the characters
            {
                INFO("row " << row);
                const int y = frame + row;
                int free = glassX + 2;
                while (!texture.getPixelAt(free, y).isTransparent())
                    ++free;
                const int plain = image.getPixelAt(free, y).getGreen();
                int first = 0;
                int last = 0;
                for (int x = glassX; x < glassX + static_cast<int>(552 - 2 * 23); ++x)
                    if (texture.getPixelAt(x, y).isTransparent() && image.getPixelAt(x, y).getGreen() >= plain + 4)
                    {
                        first = first == 0 ? x : first;
                        last = x;
                    }
                const float part = (static_cast<float>(row) + 0.5F) / static_cast<float>(height);
                const float start = 698.6F + part * (637.88F - 698.6F) - glassLeft;
                const float end = 830.16F + part * (769.44F - 830.16F) - glassLeft;
                CHECK(static_cast<float>(first - glassX) == Catch::Approx(start).margin(1.5));
                CHECK(static_cast<float>(last + 1 - glassX) == Catch::Approx(end).margin(1.5));
            }
        }
        THEN("a reflection crosses the right half of its glass")
        {
            const int y = frame + 2;
            const int reflected = image.getPixelAt(right / 2 + 2 * static_cast<int>(design::displayGlassHeight), y).getGreen();
            const int plain = image.getPixelAt(right / 4, y).getGreen();
            CHECK(reflected > plain);
            CHECK(reflected - plain < 10);
        }
    }
    GIVEN("a small display")
    {
        const auto kind = GENERATE(from_range(smallKinds));
        SegmentDisplay display(kind);
        const auto image = drawn(display, fullScale);

        THEN("inside its edge there is only a glass, of one colour along each row above the characters")
        {
            const auto first = image.getPixelAt(display.getWidth() / 2, 1);
            CHECK(distance(first, toJuce(design::displayGlassTop)) <= 1);
            for (int y = 2; y < 4; ++y)
                for (int x = 2; x < display.getWidth() - 2; ++x)
                    CHECK(image.getPixelAt(x, y) == image.getPixelAt(2, y));
        }
    }
}

SCENARIO("The main display alone casts a shadow on the panel", "[RQ-DSN-013][DEC-DSN-010]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    constexpr int space = 20;
    const auto surroundingsOf = [](SegmentDisplay& display) {
        display.setTopLeftPosition(space, space);
        juce::Image image(juce::Image::ARGB, display.getWidth() + 2 * space, display.getHeight() + 2 * space, true,
                          juce::SoftwareImageType());
        juce::Graphics g(image);
        display.paintSurroundings(g);
        return image;
    };
    GIVEN("the main display")
    {
        SegmentDisplay display(DisplayKind::main);
        const auto image = surroundingsOf(display);
        const auto bounds = display.getBounds();

        THEN("a dark shadow goes out of its frame, further below than above")
        {
            constexpr int near = 3;
            const auto below = image.getPixelAt(bounds.getCentreX(), bounds.getBottom() + near);
            const auto above = image.getPixelAt(bounds.getCentreX(), bounds.getY() - near);
            const auto after = image.getPixelAt(bounds.getRight() + near, bounds.getCentreY());
            const auto before = image.getPixelAt(bounds.getX() - near, bounds.getCentreY());
            CHECK(below.getAlpha() > above.getAlpha());
            CHECK(after.getAlpha() > before.getAlpha());
            CHECK(below.getAlpha() > 0);
            CHECK(below.getFloatAlpha() <= design::materialShadow + 0.01F);
            CHECK(below.getBrightness() < 0.2F);
        }
        THEN("the image has nothing at its limits, so that no shadow is cut")
        {
            CHECK(image.getPixelAt(bounds.getCentreX(), image.getHeight() - 1).isTransparent());
            CHECK(image.getPixelAt(image.getWidth() - 1, bounds.getCentreY()).isTransparent());
        }
    }
    GIVEN("a small display")
    {
        const auto kind = GENERATE(from_range(smallKinds));
        SegmentDisplay display(kind);
        const auto image = surroundingsOf(display);
        const auto bounds = display.getBounds();

        THEN("it adds only a lit line below its edge")
        {
            const juce::Rectangle<int> line(bounds.getX(), bounds.getBottom(), bounds.getWidth(), 1);
            const auto expected = toJuce(design::borderControl).withAlpha(design::materialLip);
            int others = 0;
            for (int y = 0; y < image.getHeight(); ++y)
                for (int x = 0; x < image.getWidth(); ++x)
                    if (!line.contains(x, y) && !image.getPixelAt(x, y).isTransparent())
                        ++others;
            CHECK(others == 0);
            CHECK(distance(image.getPixelAt(line.getCentreX(), line.getY()), expected) <= 2);
        }
    }
}

SCENARIO("A small display answers to the pointer by its edge", "[RQ-DSN-014][RQ-DSN-005]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("a small display")
    {
        const auto kind = GENERATE(from_range(smallKinds));
        SegmentDisplay display(kind);
        const auto event = pointerEvent(display);
        const std::vector<juce::Colour> idle(4, toJuce(design::surfaceGroove));
        const std::vector<juce::Colour> hovered(4, toJuce(design::textPrimary));
        REQUIRE(edges(drawn(display, fullScale), display) == idle);

        WHEN("the pointer comes over it")
        {
            display.mouseEnter(event);
            THEN("its whole edge uses text.primary, until the pointer leaves")
            {
                CHECK(edges(drawn(display, fullScale), display) == hovered);
                display.mouseExit(event);
                CHECK(edges(drawn(display, fullScale), display) == idle);
            }
            THEN("it does not once the display is unavailable")
            {
                display.setEnabled(false);
                CHECK(edges(drawn(display, fullScale), display) == idle);
            }
        }
    }
    GIVEN("the main display")
    {
        SegmentDisplay display(DisplayKind::main);
        const auto before = drawn(display, fullScale);
        WHEN("the pointer comes over it")
        {
            display.mouseEnter(pointerEvent(display));
            THEN("nothing changes")
            {
                CHECK(distance(before, drawn(display, fullScale)) == 0);
            }
        }
    }
}

SCENARIO("A display asks to be drawn again when its image changes", "[RQ-GUI-016][RQ-DSN-005][RQ-DSN-014]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("a visible display with a text")
    {
        const auto kind = GENERATE(from_range(everyKind));
        SegmentDisplay display(kind);
        display.setLine(0, "SOFT BRASS");
        display.setVisible(true);
        int requests = 0;
        display.setCachedComponentImage(std::make_unique<RequestCounter>(requests).release());
        requests = 0; // JUCE has asked for a first drawing

        WHEN("its text changes")
        {
            display.setLine(0, "WARM PAD");
            THEN("it asks once")
            {
                CHECK(requests == 1);
            }
        }
        WHEN("it receives the same text again")
        {
            display.setLine(0, "SOFT BRASS");
            THEN("it asks nothing")
            {
                CHECK(requests == 0);
            }
        }
        WHEN("it becomes unavailable, then available")
        {
            display.setEnabled(false);
            const int afterFirst = requests;
            display.setEnabled(true);
            THEN("it asks each time")
            {
                CHECK(afterFirst == 1);
                CHECK(requests == 2);
            }
        }
        WHEN("the pointer comes, then leaves")
        {
            const auto event = pointerEvent(display);
            display.mouseEnter(event);
            const int afterEnter = requests;
            display.mouseExit(event);
            THEN("a small display asks each time, the main one never")
            {
                const bool reacts = kind != DisplayKind::main;
                CHECK(afterEnter == (reacts ? 1 : 0));
                CHECK(requests == (reacts ? 2 : 0));
            }
        }
    }
}

SCENARIO("An unavailable display has no light", "[RQ-DSN-005][RQ-DSN-007]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("an unavailable display with a text")
    {
        SegmentDisplay display(DisplayKind::toneName);
        display.setLine(0, "8");
        const auto available = drawn(display, doubleScale);
        display.setEnabled(false);
        const auto image = drawn(display, doubleScale);

        THEN("its characters use text.disabled, without the colours of the phosphor")
        {
            const auto uses = [](const juce::Image& where, design::Colour colour) {
                for (int y = 0; y < where.getHeight(); ++y)
                    for (int x = 0; x < where.getWidth(); ++x)
                        if (where.getPixelAt(x, y) == toJuce(colour))
                            return true;
                return false;
            };
            CHECK(uses(available, design::displayPhosphorCore));
            CHECK_FALSE(uses(image, design::displayPhosphorCore));
            CHECK(uses(image, design::textDisabled));
        }
        THEN("it comes back as it was")
        {
            display.setEnabled(true);
            CHECK(distance(available, drawn(display, doubleScale)) == 0);
        }
    }
}

SCENARIO("A text is shown from the first cell of its line", "[RQ-GUI-008][RQ-GUI-010]")
{
    const juce::ScopedJuceInitialiser_GUI juceLibrary;
    GIVEN("the Tone name")
    {
        THEN("what goes beyond its last cell is not shown")
        {
            CHECK(distance(drawnText(DisplayKind::toneName, "SOFT BRASS", fullScale),
                           drawnText(DisplayKind::toneName, "SOFT BRASS 2", fullScale)) == 0);
        }
        THEN("a character that a display cannot draw leaves its cell unlit, and the others at their place")
        {
            const auto expected = drawnText(DisplayKind::toneName, "A B C", fullScale);
            const auto accented = juce::String::charToString(juce::juce_wchar{0xE9});
            const auto deleted = juce::String::charToString(juce::juce_wchar{0x7F});
            CHECK(distance(expected, drawnText(DisplayKind::toneName, "A" + accented + "B" + deleted + "C", fullScale)) == 0);
        }
    }
    GIVEN("the main display with a text on its second line")
    {
        SegmentDisplay display(DisplayKind::main);
        display.setEnabled(false); // no haze, which goes from a line to the other
        const auto empty = drawn(display, fullScale);
        display.setLine(1, "8");
        const auto image = drawn(display, fullScale);
        const auto grid = gridAt(measuresOf(DisplayKind::main), fullScale);

        THEN("the second line alone changes, and shows a new text at the next drawing")
        {
            const auto below = cellOf(image, grid, 1, 0);
            CHECK(distance(cellOf(image, grid, 0, 0), cellOf(empty, grid, 0, 0)) == 0);
            CHECK(distance(below, cellOf(empty, grid, 1, 0)) > 0);
            display.setLine(1, "0");
            CHECK(distance(below, cellOf(drawn(display, fullScale), grid, 1, 0)) > 0);
        }
    }
}
