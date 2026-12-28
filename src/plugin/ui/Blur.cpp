// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Blur.hpp"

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

/// Weights of a Gaussian blur, from its centre to its end; the whole curve adds up to 1 (RQ-DSN-007, FACT-XPC-1171).
std::vector<float> gaussianWeights(float deviation)
{
    const int reach = blurReach(deviation);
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

} // namespace

// RQ-DSN-007, FACT-XPC-1171
int blurReach(float deviation)
{
    return static_cast<int>(std::ceil(visibleDeviations * deviation));
}

// RQ-DSN-008
juce::Image emptyImage(juce::Image::PixelFormat format, int width, int height)
{
    return juce::Image(format, width, height, true, juce::SoftwareImageType());
}

// RQ-DSN-007, FACT-XPC-1174: one direction after the other. The blurs of JUCE are a box blur, or cut the curve and work in
// both directions at once, which is much longer.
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

} // namespace superjx::plugin::ui
