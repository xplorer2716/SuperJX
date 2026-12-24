// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/PixelImage.hpp"

namespace superjx::plugin::ui
{

// RQ-DSN-008, FACT-XPR-824
void drawPixels(juce::Graphics& g, const juce::Image& image, juce::Point<float> corner, float scale)
{
    const juce::Graphics::ScopedSaveState state(g);
    g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
    g.setOpacity(1); // otherwise JUCE gives the image the transparency of the last colour
    g.drawImageTransformed(image, juce::AffineTransform::translation(corner).scaled(1 / scale));
}

} // namespace superjx::plugin::ui
