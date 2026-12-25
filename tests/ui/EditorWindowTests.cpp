// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/Tokens.hpp"
#include "plugin/Processor.hpp"
#include "plugin/ui/Canvas.hpp"
#include "plugin/ui/EditorWindow.hpp"
#include "plugin/ui/Panel.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cmath>
#include <memory>

namespace design = superjx::design;
using namespace superjx::plugin::ui;
using Catch::Approx;

namespace
{

constexpr int canvasWidth = static_cast<int>(design::canvasWidth);
constexpr int canvasHeight = static_cast<int>(design::canvasHeight);

/// A plugin with its window, as a host opens it (RQ-GUI-015).
struct Bench
{
    juce::ScopedJuceInitialiser_GUI gui;
    superjx::plugin::Processor processor;
    std::unique_ptr<juce::AudioProcessorEditor> window{processor.createEditorAndMakeActive()};

    /// The only child of the window that holds its content (DEC-DSN-007).
    [[nodiscard]] Canvas& canvas() const
    {
        for (auto* child : window->getChildren())
            if (auto* found = dynamic_cast<Canvas*>(child))
                return *found;
        throw std::logic_error("no canvas");
    }
};

/// Pixel of an image at a place given in canvas units (RQ-DSN-013).
juce::Colour pixel(const juce::Image& image, float x, float y, float scale = 1)
{
    return image.getPixelAt(static_cast<int>(x * scale), static_cast<int>(y * scale));
}

} // namespace

SCENARIO("The window keeps its proportions and scales its whole content", "[RQ-DSN-008][DEC-DSN-007]")
{
    GIVEN("a new window")
    {
        const Bench bench;
        THEN("it is that of the plugin, at 100 %")
        {
            CHECK(dynamic_cast<EditorWindow*>(bench.window.get()) != nullptr);
            CHECK(bench.window->getWidth() == canvasWidth);
            CHECK(bench.window->getHeight() == canvasHeight);
            CHECK(bench.window->isResizable());
        }
        WHEN("its width is doubled")
        {
            bench.window->setBoundsConstrained(bench.window->getBounds().withWidth(2 * canvasWidth));
            THEN("its height is doubled, and the canvas keeps its logical size, drawn twice as large")
            {
                CHECK(bench.window->getHeight() == 2 * canvasHeight);
                CHECK(bench.canvas().getWidth() == canvasWidth);
                CHECK(bench.canvas().getHeight() == canvasHeight);
                CHECK(bench.canvas().getTransform().mat00 == Approx(2));
                CHECK(bench.canvas().getTransform().mat11 == Approx(2));
                CHECK(bench.window->getLocalArea(&bench.canvas(), bench.canvas().getLocalBounds()) ==
                      bench.window->getLocalBounds());
            }
        }
        WHEN("a size below or above the limits is requested")
        {
            const auto [requested, limit] = GENERATE(std::pair{0.1F, design::canvasScaleMinimum},
                                                     std::pair{5.0F, design::canvasScaleMaximum});
            bench.window->setBoundsConstrained({juce::roundToInt(design::canvasWidth * requested),
                                                juce::roundToInt(design::canvasHeight * requested)});
            THEN("the limit is used")
            {
                CHECK(bench.window->getWidth() == juce::roundToInt(design::canvasWidth * limit));
                CHECK(bench.window->getHeight() == juce::roundToInt(design::canvasHeight * limit));
            }
        }
    }
}

SCENARIO("The panel is computed once for each size", "[RQ-DSN-013][RQ-DSN-008][DEC-DSN-010]")
{
    GIVEN("a panel")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        Panel panel;
        const auto first = panel.imageAt(1);

        WHEN("it is asked for again at the same scale")
        {
            THEN("it is the same image")
            {
                CHECK(panel.imageAt(1).getPixelData() == first.getPixelData());
            }
        }
        WHEN("the scale changes")
        {
            const auto larger = panel.imageAt(design::canvasScaleMaximum);
            THEN("another image is computed, with the pixels of the screen")
            {
                CHECK(larger.getPixelData() != first.getPixelData());
                CHECK(larger.getWidth() == juce::roundToInt(design::canvasWidth * design::canvasScaleMaximum));
                CHECK(larger.getHeight() == juce::roundToInt(design::canvasHeight * design::canvasScaleMaximum));
            }
        }
    }
}

SCENARIO("A value that changes does not draw the panel again", "[RQ-DSN-013][RQ-GUI-016][DEC-DSN-010]")
{
    GIVEN("a panel below a component that is drawn several times")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        int drawings = 0;
        juce::Component parent;
        Panel panel([&drawings](juce::Graphics&) { ++drawings; });
        juce::Slider above;
        parent.addAndMakeVisible(panel);
        parent.addAndMakeVisible(above);
        parent.setBounds(panel.getBounds());
        above.setBounds(0, 0, panel.getWidth(), panel.getHeight() / 2);
        for (const double value : {1.0, 2.0, 3.0})
        {
            above.setValue(value);
            juce::ignoreUnused(parent.createComponentSnapshot(parent.getLocalBounds()));
        }
        THEN("its marks were drawn once, with its image")
        {
            CHECK(drawings == 1);
        }
    }
}

SCENARIO("The panel has the gradient and the grooves of the JX-10", "[RQ-DSN-013]")
{
    GIVEN("the image of the panel")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        Panel panel;
        const float scale = GENERATE(1.0F, 2.0F);
        const auto image = panel.imageAt(scale);
        const float middleX = design::canvasWidth / 4;
        const float middleY = design::canvasHeight / 2;
        // Mean of a column of pixels, since the metal has a grain
        const auto columnBrightness = [&](float x, float top) {
            constexpr int count = 40;
            float sum = 0;
            for (int index = 0; index < count; ++index)
                sum += pixel(image, x, top + static_cast<float>(index), scale).getPerceivedBrightness();
            return sum / count;
        };
        const float patchTop = design::canvasHeight - design::layoutPatchHeight;

        THEN("it is lighter on the upper left than on the lower right")
        {
            CHECK(pixel(image, 2, 2, scale).getPerceivedBrightness() >
                  pixel(image, design::canvasWidth - 2, design::canvasHeight - 2, scale).getPerceivedBrightness());
        }
        THEN("a dark line goes below the header and above the Patch")
        {
            const auto metal = pixel(image, middleX, middleY, scale).getPerceivedBrightness();
            for (const float y : {design::layoutHeaderHeight, patchTop})
                CHECK(pixel(image, middleX, y, scale).getPerceivedBrightness() < metal / 2);
        }
        THEN("a dark line goes on each side of the strip of commands, and stops at the Patch")
        {
            const float left = design::spaceLoose + design::layoutColumnWidth + design::spaceTight;
            for (const float x : {left, design::canvasWidth - left})
            {
                CHECK(pixel(image, x, middleY, scale).getPerceivedBrightness() <
                      pixel(image, x - design::spaceDefault, middleY, scale).getPerceivedBrightness() / 2);
                CHECK(columnBrightness(x, patchTop + design::spaceLoose) ==
                      Approx(columnBrightness(x - design::spaceDefault, patchTop + design::spaceLoose)).margin(0.02));
            }
        }
    }
}

SCENARIO("The metal of the panel has the grain of the mockup", "[RQ-DSN-013][RQ-DSN-008]")
{
    GIVEN("a plain part of the panel, at a scale")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const float scale = GENERATE(design::canvasScaleMinimum, 1.0F, design::canvasScaleMaximum);
        Panel panel;
        const auto image = panel.imageAt(scale);
        const auto part = (juce::Rectangle<float>{300, 20, 60, 40} * scale).toNearestInt();
        const auto lightAt = [&](int x, int y) { return static_cast<double>(image.getPixelAt(x, y).getGreen()); };
        const double count = part.getWidth() * part.getHeight();
        double mean = 0;
        for (int y = part.getY(); y < part.getBottom(); ++y)
            for (int x = part.getX(); x < part.getRight(); ++x)
                mean += lightAt(x, y) / count;
        double variance = 0;
        double neighbours = 0;
        for (int y = part.getY(); y < part.getBottom(); ++y)
            for (int x = part.getX(); x < part.getRight(); ++x)
            {
                variance += (lightAt(x, y) - mean) * (lightAt(x, y) - mean) / count;
                neighbours += (lightAt(x, y) - mean) * (lightAt(x + 1, y) - mean) / count;
            }

        THEN("its mean and its spread are those of the same part of the mockup")
        {
            // Measured on docs/mockup/superjx-window-v2.svg at 100 and 200 %, from 0 to 255
            constexpr double mockupMean = 110.7;
            constexpr double mockupSpread = 4.1;
            CHECK(mean == Approx(mockupMean).margin(1.5));
            CHECK(std::sqrt(variance) == Approx(mockupSpread).epsilon(0.15));
        }
        THEN("a pixel does not depend on the one beside it")
        {
            REQUIRE(variance > 1);
            CHECK(std::abs(neighbours / variance) < 0.15);
        }
        THEN("another panel has the same grain")
        {
            Panel other;
            const auto same = other.imageAt(scale);
            bool isSame = true;
            for (int y = part.getY(); y < part.getBottom(); ++y)
                for (int x = part.getX(); x < part.getRight(); ++x)
                    isSame = isSame && same.getPixelAt(x, y) == image.getPixelAt(x, y);
            CHECK(isSame);
        }
    }
}
