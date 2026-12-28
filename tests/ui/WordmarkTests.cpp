// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/Tokens.hpp"
#include "plugin/ui/Wordmark.hpp"

#include <catch2/catch_test_macros.hpp>

#include <juce_gui_basics/juce_gui_basics.h>

#include <algorithm>
#include <cstdlib>

namespace design = superjx::design;
using namespace superjx::plugin::ui;

namespace
{

constexpr int width = 300;
constexpr int height = 70;
/// Pixels for each unit of the letters, enough to see their corners (RQ-DSN-013).
constexpr int detail = 10;
/// Difference of the edges, out of 255, that nobody sees: a place changes the rounding of their smoothing (RQ-DSN-013).
constexpr int edgeRounding = 8;

/// The wordmark drawn alone with its corner at a place (RQ-DSN-013).
juce::Image drawnAt(juce::Point<int> corner)
{
    juce::Image image(juce::Image::ARGB, corner.x + width, corner.y + height, true);
    juce::Graphics g(image);
    drawWordmark(g, corner.toFloat());
    return image;
}

/// The wordmark, enlarged so that one unit of its letters has as many pixels as the detail (RQ-DSN-013).
juce::Image enlarged()
{
    constexpr float letterHeight = 19;
    juce::Image image(juce::Image::ARGB, width * detail, height * detail, true);
    juce::Graphics g(image);
    g.addTransform(juce::AffineTransform::scale(detail * letterHeight / design::sizeWordmarkHeight));
    drawWordmark(g, {});
    return image;
}

/// Tells whether the letters cover a place, given in their units (RQ-DSN-013).
bool isInk(const juce::Image& image, float x, float y)
{
    return image.getPixelAt(static_cast<int>(x * detail), static_cast<int>(y * detail)).getAlpha() > 127;
}

} // namespace

SCENARIO("The wordmark is the same wherever it is drawn", "[RQ-DSN-013][RQ-GUI-022][DEC-GUI-011]")
{
    GIVEN("two drawings, at two places")
    {
        constexpr juce::Point<int> first{4, 2};
        constexpr juce::Point<int> second{31, 17};
        const auto one = drawnAt(first);
        const auto other = drawnAt(second);
        THEN("each pixel is the same, except the rounding of the edges")
        {
            int inked = 0;
            int different = 0;
            int largest = 0;
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < width; ++x)
                {
                    const auto colour = one.getPixelAt(first.x + x, first.y + y);
                    inked += colour.getAlpha() > 0 ? 1 : 0;
                    const auto otherColour = other.getPixelAt(second.x + x, second.y + y);
                    const int difference = std::abs(colour.getAlpha() - otherColour.getAlpha());
                    largest = std::max(largest, difference);
                    const bool bothOpaque = colour.isOpaque() && otherColour.isOpaque();
                    different += difference > edgeRounding || (bothOpaque && colour != otherColour) ? 1 : 0;
                }
            INFO("largest difference " << largest);
            CHECK(inked > 0);
            CHECK(different == 0);
        }
    }
}

SCENARIO("The strokes of the wordmark end at a right angle", "[RQ-DSN-013]")
{
    // Places of the R and of the J in the word, and the thickness of their strokes, in the units of the letters
    constexpr float legLeft = 122 + 21.4F;
    constexpr float legRight = 122 + 26;
    constexpr float barLeft = 157;
    constexpr float barTop = 14.4F;
    constexpr float bottom = 19;
    constexpr float margin = 0.4F;
    const juce::ScopedJuceInitialiser_GUI gui;
    GIVEN("the wordmark, enlarged")
    {
        const auto image = enlarged();
        THEN("the leg of the R goes straight down to its end")
        {
            for (const float y : {14.0F, 16.0F, bottom - margin})
            {
                INFO("height " << y);
                CHECK_FALSE(isInk(image, legLeft - margin, y));
                CHECK(isInk(image, legLeft + margin, y));
                CHECK(isInk(image, legRight - margin, y));
                CHECK_FALSE(isInk(image, legRight + margin, y));
            }
        }
        THEN("the lower bar of the J ends with a straight cut")
        {
            for (const float y : {barTop + margin, 16.7F, bottom - margin})
            {
                INFO("height " << y);
                CHECK_FALSE(isInk(image, barLeft - margin, y));
                CHECK(isInk(image, barLeft + margin, y));
            }
        }
    }
}
