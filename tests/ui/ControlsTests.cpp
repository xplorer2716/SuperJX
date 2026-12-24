// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/ControlLayout.hpp"
#include "plugin/ui/ControlLookAndFeel.hpp"
#include "plugin/ui/Controls.hpp"
#include "plugin/ui/Light.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

namespace design = superjx::design;
using namespace superjx::plugin::ui;
using superjx::jx10::ParameterSet;

namespace
{

/// Large enough for each colour to fill whole pixels (RQ-DSN-005).
constexpr float scale = 4;
/// Largest difference between a pixel and the colour that it is said to hold.
constexpr int colourTolerance = 3;

/// Image of a drawing of a size in canvas units (RQ-DSN-005).
juce::Image drawn(float width, float height, const std::function<void(juce::Graphics&)>& draw)
{
    juce::Image image(juce::Image::ARGB, juce::roundToInt(width * scale), juce::roundToInt(height * scale), true,
                      juce::SoftwareImageType());
    juce::Graphics g(image);
    g.fillAll(toJuce(design::surfacePanel));
    g.addTransform(juce::AffineTransform::scale(scale));
    draw(g);
    return image;
}

/// Image of a component with its children (RQ-DSN-005).
juce::Image drawn(juce::Component& component)
{
    return drawn(static_cast<float>(component.getWidth()), static_cast<float>(component.getHeight()),
                 [&component](juce::Graphics& g) { component.paintEntireComponent(g, true); });
}

/// Number of pixels of a colour (RQ-DSN-005).
int count(const juce::Image& image, design::Colour colour)
{
    const auto wanted = toJuce(colour);
    int found = 0;
    for (int y = 0; y < image.getHeight(); ++y)
        for (int x = 0; x < image.getWidth(); ++x)
        {
            const auto pixel = image.getPixelAt(x, y);
            if (std::max({std::abs(pixel.getRed() - wanted.getRed()), std::abs(pixel.getGreen() - wanted.getGreen()),
                          std::abs(pixel.getBlue() - wanted.getBlue())}) <= colourTolerance)
                ++found;
        }
    return found;
}

/// Number of pixels that differ between two images of the same size (RQ-DSN-005).
int differences(const juce::Image& first, const juce::Image& second)
{
    REQUIRE(first.getBounds() == second.getBounds());
    int found = 0;
    for (int y = 0; y < first.getHeight(); ++y)
        for (int x = 0; x < first.getWidth(); ++x)
            found += first.getPixelAt(x, y) != second.getPixelAt(x, y) ? 1 : 0;
    return found;
}

/// Place of a control found by the identifier of its parameter (RQ-GUI-003).
ControlPlace placeOf(const std::string& identifier)
{
    const auto& descriptions = ParameterSet::vecoven3();
    for (const auto& sections : {toneSections(descriptions), patchSections(descriptions)})
        for (const auto& section : sections)
            for (const auto& control : section.controls)
                if (control.parameter->id == identifier)
                    return control;
    throw std::invalid_argument(identifier);
}

constexpr auto cutoff = "tone.vcf.cutoff";
constexpr auto waveform = "tone.dco1.waveform";
constexpr auto keyMode = "patch.common.keyMode";
constexpr auto hold = "patch.upper.hold";
constexpr auto dualDetune = "patch.common.dualDetune";
constexpr int highestValue = 127;

/// One drawing for each kind of control, in a state (RQ-DSN-005, section 4 of FTR-DSN-001).
std::vector<juce::Image> everyControl(ControlState state)
{
    const juce::SharedResourcePointer<ControlLookAndFeel> look;
    const float height = design::spaceLoose + design::sizeControlHeight;
    const float dialSide = design::sizeDialDiameter + design::spaceLoose;
    const auto key = [&](LightPlace light)
    {
        const KeyFigure figure{"SAW", {}, design::accentToneA, light, true};
        return drawn(design::sizeStepWidth, 2 * design::sizeKeyPitch, [&, figure](juce::Graphics& g)
                     { look->drawKey(g, {0, 0, design::sizeStepWidth, 2 * design::sizeKeyPitch}, figure, state); });
    };
    return {drawn(design::sizeSliderWidth, height, [&](juce::Graphics& g)
                  { look->drawSlider(g, {0, 0, design::sizeSliderWidth, height}, {"CUT", false, true, true}, 0.5F, state); }),
            key(LightPlace::left), key(LightPlace::above), key(LightPlace::none),
            drawn(dialSide, dialSide, [&](juce::Graphics& g) { look->drawDial(g, {0, 0, dialSide, dialSide}, 0, state); })};
}

} // namespace

SCENARIO("An unavailable control has no light and no accent", "[RQ-DSN-005][RQ-DSN-006]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const auto accent = GENERATE(design::accentToneA, design::accentToneB);

    GIVEN("a slider and a selector")
    {
        ValueSlider slider(placeOf(cutoff), 0, highestValue);
        StepSelector selector(placeOf(waveform), accent);
        selector.show(1);

        WHEN("they are available")
        {
            THEN("their captions, the light and the dot have their colours")
            {
                CHECK(count(drawn(slider), design::textPrimary) > 0);
                CHECK(count(drawn(slider), design::sliderDot) > 0);
                CHECK(count(drawn(selector), design::textPrimary) > 0);
                CHECK(count(drawn(selector), design::lightOn) > 0);
                CHECK(count(drawn(selector), accent) > 0);
            }
        }
        WHEN("they are unavailable")
        {
            slider.setEnabled(false);
            selector.setEnabled(false);
            THEN("their captions have the colours of an unavailable function, and nothing is lit")
            {
                const auto sliderImage = drawn(slider);
                const auto selectorImage = drawn(selector);
                CHECK(count(sliderImage, design::textDisabled) > 0);
                CHECK(count(selectorImage, design::textDisabled) > 0);
                CHECK(count(selectorImage, design::textDisabledKey) > 0);
                CHECK(count(sliderImage, design::lightOff) > 0);
                for (const auto& image : {sliderImage, selectorImage})
                {
                    CHECK(count(image, design::lightOn) == 0);
                    CHECK(count(image, design::sliderDot) == 0);
                    CHECK(count(image, accent) == 0);
                    CHECK(count(image, design::textPrimary) == 0);
                }
            }
        }
    }
}

SCENARIO("Every control follows the same rule in each state", "[RQ-DSN-005][RQ-GUI-017][DEC-DSN-005]")
{
    const juce::ScopedJuceInitialiser_GUI gui;

    GIVEN("a slider, the three sorts of keys and the dial, at rest")
    {
        const auto idle = everyControl({});
        WHEN("the pointer is over them")
        {
            const auto over = everyControl({.isOver = true});
            THEN("an edge takes the colour of the texts")
            {
                for (std::size_t index = 0; index < idle.size(); ++index)
                    CHECK(count(over[index], design::textPrimary) > count(idle[index], design::textPrimary));
            }
        }
        WHEN("they are pressed")
        {
            const auto pressed = everyControl({.isPressed = true});
            THEN("the cap is darker, in one colour")
            {
                for (std::size_t index = 0; index < idle.size(); ++index)
                    CHECK(count(pressed[index], design::surfaceKeyDark) > 2 * count(idle[index], design::surfaceKeyDark));
            }
        }
        WHEN("the keyboard operates them")
        {
            const auto focused = everyControl({.isFocused = true});
            THEN("a ring is drawn around them, and the rest does not change")
            {
                for (std::size_t index = 0; index < idle.size(); ++index)
                {
                    const int ring = count(focused[index], design::textPrimary) - count(idle[index], design::textPrimary);
                    CHECK(ring > 0);
                    CHECK(count(focused[index], design::surfaceKeyDark) <= count(idle[index], design::surfaceKeyDark));
                }
            }
        }
        WHEN("they are unavailable with the pointer over them")
        {
            const auto unavailable = everyControl({.isEnabled = false});
            const auto over = everyControl({.isEnabled = false, .isOver = true});
            THEN("they do not answer")
            {
                for (std::size_t index = 0; index < idle.size(); ++index)
                    CHECK(differences(unavailable[index], over[index]) == 0);
            }
        }
    }
}

SCENARIO("A selector has the keys that its steps ask for", "[RQ-GUI-003][RQ-DSN-012]")
{
    const juce::ScopedJuceInitialiser_GUI gui;

    GIVEN("selectors of 2, 4 and 6 steps")
    {
        const auto [identifier, keys, columns] =
            GENERATE(std::tuple{hold, 1, 1}, std::tuple{waveform, 4, 1}, std::tuple{keyMode, 6, 2});
        StepSelector selector(placeOf(identifier), design::accentPatch);
        THEN("they have one key, one column and two columns, large enough for the pointer")
        {
            std::vector<int> lefts;
            for (const auto& key : selector.keys())
            {
                lefts.push_back(key->getX());
                CHECK(key->getWidth() >= static_cast<int>(design::sizeTargetMinimum));
                CHECK(key->getHeight() >= static_cast<int>(design::sizeTargetMinimum));
                CHECK(selector.getLocalBounds().contains(key->getBounds()));
            }
            CHECK(selector.keys().size() == static_cast<std::size_t>(keys));
            std::ranges::sort(lefts);
            const auto repeated = std::ranges::unique(lefts);
            CHECK(std::distance(lefts.begin(), repeated.begin()) == columns);
        }
    }
    GIVEN("a selector that shows its second step")
    {
        StepSelector selector(placeOf(waveform), design::accentToneA);
        std::vector<int> chosen;
        selector.onChoice = [&chosen](int step) { chosen.push_back(step); };
        selector.show(1);
        THEN("the light of this key alone is on, and nothing is told")
        {
            CHECK(selector.shownStep() == 1);
            for (std::size_t index = 0; index < selector.keys().size(); ++index)
                CHECK(selector.keys()[index]->isLit() == (index == 1));
            CHECK(chosen.empty());
        }
        WHEN("the last key is pressed")
        {
            selector.keys().back()->onClick();
            THEN("its step is told, and the light waits for the answer")
            {
                CHECK(chosen == std::vector{3});
                CHECK(selector.shownStep() == 1);
            }
        }
        WHEN("no step is known")
        {
            selector.show(-1);
            THEN("no light is on")
            {
                CHECK(std::ranges::none_of(selector.keys(), [](const auto& key) { return key->isLit(); }));
            }
        }
    }
    GIVEN("a single key")
    {
        StepSelector selector(placeOf(hold), design::accentPatch);
        std::vector<int> chosen;
        selector.onChoice = [&chosen](int step) { chosen.push_back(step); };
        THEN("it goes from Off to On, then back")
        {
            selector.show(0);
            CHECK_FALSE(selector.keys().front()->isLit());
            selector.keys().front()->onClick();
            selector.show(1);
            CHECK(selector.keys().front()->isLit());
            selector.keys().front()->onClick();
            CHECK(chosen == std::vector{1, 0});
        }
    }
}

SCENARIO("The same control differs in both Tones by its accent only", "[RQ-DSN-006][RQ-GUI-001]")
{
    const juce::ScopedJuceInitialiser_GUI gui;

    GIVEN("a selector drawn for Tone A and for Tone B")
    {
        const auto place = placeOf(waveform);
        StepSelector first(place, design::accentToneA);
        StepSelector second(place, design::accentToneB);
        first.show(2);
        second.show(2);
        const auto imageA = drawn(first);
        const auto imageB = drawn(second);
        THEN("each pixel that differs is a mix of the same background with the same part of each accent")
        {
            CHECK(count(imageA, design::accentToneA) > 0);
            CHECK(count(imageA, design::accentToneB) == 0);
            CHECK(count(imageB, design::accentToneB) == count(imageA, design::accentToneA));
            CHECK(differences(imageA, imageB) > 0);
            constexpr auto redGap = static_cast<float>(design::accentToneA.red - design::accentToneB.red);
            constexpr auto blueGap = static_cast<float>(design::accentToneA.blue - design::accentToneB.blue);
            constexpr float rounding = 2;
            bool isMixOnly = true;
            for (int y = 0; y < imageA.getHeight(); ++y)
                for (int x = 0; x < imageA.getWidth(); ++x)
                {
                    const auto a = imageA.getPixelAt(x, y);
                    const auto b = imageB.getPixelAt(x, y);
                    const float share = static_cast<float>(a.getRed() - b.getRed()) / redGap;
                    const float blue = static_cast<float>(a.getBlue() - b.getBlue());
                    isMixOnly = isMixOnly && std::abs(share * blueGap - blue) <= rounding + std::abs(blueGap / redGap);
                }
            CHECK(isMixOnly);
        }
    }
}

SCENARIO("A slider follows the pointer unit for unit", "[RQ-GUI-003]")
{
    const juce::ScopedJuceInitialiser_GUI gui;

    GIVEN("a slider at one of its limits")
    {
        ValueSlider slider(placeOf(cutoff), 0, highestValue);
        const auto area = slider.getLocalBounds().toFloat();
        THEN("the middle of its cap is at the end of its path, where the pointer gives the same value")
        {
            const auto lowest = ControlLookAndFeel::sliderCap(area, 0);
            const auto highest = ControlLookAndFeel::sliderCap(area, 1);
            CHECK(lowest.getCentreY() == area.getBottom() - design::sizeSliderEnd);
            CHECK(highest.getCentreY() == design::spaceLoose + design::sizeSliderEnd);
            CHECK(static_cast<float>(slider.getPositionOfValue(0)) == Catch::Approx(lowest.getCentreY()));
            CHECK(static_cast<float>(slider.getPositionOfValue(highestValue)) == Catch::Approx(highest.getCentreY()));
            CHECK(area.contains(lowest));
            CHECK(area.contains(highest));
        }
    }
    GIVEN("a slider whose values have a sign")
    {
        ValueSlider plain(placeOf(cutoff), 0, highestValue);
        const auto place = placeOf(dualDetune);
        THEN("its place says so, and the middle of its scale is thicker")
        {
            CHECK(place.isSigned);
            const juce::SharedResourcePointer<ControlLookAndFeel> look;
            const auto image = [&](bool isSigned)
            {
                return drawn(design::sizeSliderWidth, design::spaceLoose + design::sizeControlHeight, [&](juce::Graphics& g)
                             { look->drawSlider(g, plain.getLocalBounds().toFloat(), {{}, isSigned, true, true}, 0, {}); });
            };
            CHECK(count(image(true), design::textPrimary) > count(image(false), design::textPrimary));
        }
    }
}

SCENARIO("Each state of a light has its own colours", "[RQ-DSN-005][RQ-GUI-012]")
{
    const juce::ScopedJuceInitialiser_GUI gui;

    GIVEN("a light in each state")
    {
        const auto image = [](LightState state)
        {
            const float side = 2 * design::sizeLightWidth;
            return drawn(side, side, [state](juce::Graphics& g)
                         { drawLight(g, {design::spaceTight, design::spaceTight}, state); });
        };
        THEN("off, on, open and failure hold their token")
        {
            CHECK(count(image(LightState::off), design::lightOff) > 0);
            CHECK(count(image(LightState::on), design::lightOn) > 0);
            CHECK(count(image(LightState::on), design::lightOnCore) > 0);
            CHECK(count(image(LightState::open), design::lightOpen) > 0);
            CHECK(count(image(LightState::open), design::lightOpenCore) > 0);
            CHECK(count(image(LightState::failure), design::lightFailure) > 0);
            CHECK(count(image(LightState::off), design::lightOn) == 0);
        }
    }
}
