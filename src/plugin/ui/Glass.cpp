// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Glass.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Blur.hpp"
#include "plugin/ui/Colours.hpp"

#include <algorithm>

namespace superjx::plugin::ui
{

namespace
{

// Drawing of the dust and of the smears, by eye beside the photograph `jx-10-display.jpg`: lengths in units of the canvas,
// shares of the glass. Only their strength is a token (RQ-DSN-013).
constexpr int textureSeed = 10;
constexpr int speckCount = 260;
constexpr float smallestSpeck = 0.25F;
constexpr float largestSpeck = 0.6F;
constexpr int smearCount = 7;
constexpr float shortestSmear = 30;
constexpr float longestSmear = 90;
constexpr float smearThickness = 5;
constexpr float smearLean = 0.35F;   ///< greatest angle, in radians
constexpr float smearSoftness = 2.5F; ///< deviation of the blur

/// Number between two others (RQ-DSN-013).
float between(juce::Random& random, float lowest, float highest)
{
    return lowest + (highest - lowest) * random.nextFloat();
}

} // namespace

// RQ-DSN-007, RQ-DSN-013, FACT-PHO-014: a generator that always starts at the same number.
juce::Image glassTexture(int width, int height, float scale)
{
    juce::Random random(textureSeed);
    const auto toPixels = juce::AffineTransform::scale(scale);
    const float right = static_cast<float>(width) / scale;
    const float bottom = static_cast<float>(height) / scale;
    const auto ink = toJuce(design::textPrimary);
    auto smears = emptyImage(juce::Image::SingleChannel, width, height);
    {
        juce::Graphics g(smears);
        for (int index = 0; index < smearCount; ++index)
        {
            const float length = between(random, shortestSmear, longestSmear);
            const juce::Point<float> centre{between(random, 0, right), between(random, 0, bottom)};
            juce::Path path;
            path.addEllipse(centre.x - length / 2, centre.y - smearThickness / 2, length, smearThickness);
            path.applyTransform(juce::AffineTransform::rotation(between(random, -smearLean, smearLean), centre.x, centre.y));
            g.setColour(ink.withAlpha(random.nextFloat()));
            g.fillPath(path, toPixels);
        }
    }
    blur(smears, smearSoftness * scale);

    auto image = emptyImage(juce::Image::ARGB, width, height);
    juce::Graphics g(image);
    g.setColour(ink.withAlpha(design::materialSmear));
    g.drawImageAt(smears, 0, 0, true);
    for (int index = 0; index < speckCount; ++index)
    {
        // A product of two draws makes strong specks rare
        const float level = random.nextFloat() * random.nextFloat();
        const float radius = between(random, smallestSpeck, largestSpeck);
        const juce::Point<float> centre{between(random, 0, right), between(random, 0, bottom)};
        juce::Path path;
        path.addEllipse(centre.x - radius, centre.y - radius, 2 * radius, 2 * radius);
        g.setColour(ink.withAlpha(level * design::materialDust));
        g.fillPath(path, toPixels);
    }
    return image;
}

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
