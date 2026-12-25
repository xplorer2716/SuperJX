// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Grain.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"

namespace superjx::plugin::ui
{

// RQ-DSN-013, FACT-PHO-013, FACT-PHO-014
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

} // namespace superjx::plugin::ui
