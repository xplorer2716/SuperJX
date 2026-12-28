// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/EnvelopeDisplay.hpp"
#include "plugin/ui/EnvelopeShape.hpp"
#include "WindowBench.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <vector>

namespace design = superjx::design;
using namespace superjx::plugin::ui;

namespace
{

constexpr int width = 154; // that of ENV-1 on the mockup
constexpr EnvelopeValues values{0.3F, 0.5F, 0.6F, 0.4F};

/// Image of an envelope, drawn at 200 % (RQ-GUI-004).
juce::Image imageOf(const EnvelopeValues& shown)
{
    EnvelopeDisplay display;
    display.setSize(width, static_cast<int>(design::sizeEnvelopeHeight));
    display.show(shown);
    return display.createComponentSnapshot(display.getLocalBounds(), true, 2);
}

/// Column of the highest lit pixel, the first one from the left, or -1 (RQ-GUI-004).
int highestPointOf(const juce::Image& image)
{
    for (int y = 0; y < image.getHeight(); ++y)
        for (int x = 0; x < image.getWidth(); ++x)
            if (image.getPixelAt(x, y) == toJuce(design::envelopeLine))
                return x;
    return -1;
}

} // namespace

SCENARIO("The line of an envelope follows its four values", "[RQ-GUI-004]")
{
    GIVEN("a sustain at its maximum")
    {
        const auto line = envelopeLine({0.3F, 0.5F, 1, 0.4F});
        THEN("the line does not go down between the attack and the release")
        {
            CHECK(line[1].y == 1);
            CHECK(line[2].y == 1);
            CHECK(line[3].y == 1);
            CHECK(line[4].y == 0);
        }
    }
    GIVEN("any values")
    {
        const float attack = GENERATE(0.0F, 0.5F, 1.0F);
        const float decay = GENERATE(0.0F, 0.5F, 1.0F);
        const float release = GENERATE(0.0F, 1.0F);
        const auto line = envelopeLine({attack, decay, 0.5F, release});
        THEN("the line goes from left to right, inside the drawing")
        {
            CHECK(std::ranges::is_sorted(line, {}, &EnvelopePoint::x));
            CHECK(line.front().x == 0);
            CHECK(line.back().x <= 1);
        }
    }
    GIVEN("two attacks")
    {
        THEN("the highest point of the longer one is on the right of the other")
        {
            auto longer = values;
            longer.attack = 0.8F;
            CHECK(envelopeLine(longer)[1].x > envelopeLine(values)[1].x);
            const int first = highestPointOf(imageOf(values));
            CHECK(first >= 0);
            CHECK(highestPointOf(imageOf(longer)) > first);
        }
    }
}

SCENARIO("The same values give the same drawing", "[RQ-GUI-004][RQ-DSN-007]")
{
    GIVEN("two envelopes with the same values, and one with others")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const auto first = imageOf(values);
        const auto second = imageOf(values);
        const auto other = imageOf({0, 0, 0, 0});
        const auto differences = [&first](const juce::Image& image)
        {
            int found = 0;
            for (int y = 0; y < image.getHeight(); ++y)
                for (int x = 0; x < image.getWidth(); ++x)
                    found += image.getPixelAt(x, y) != first.getPixelAt(x, y) ? 1 : 0;
            return found;
        };
        THEN("the images of the first two are the same, and the third one differs")
        {
            CHECK(differences(second) == 0);
            CHECK(differences(other) > 0);
        }
    }
}

SCENARIO("An unavailable envelope has no light", "[RQ-GUI-004][RQ-DSN-005]")
{
    GIVEN("an envelope that becomes unavailable")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        EnvelopeDisplay display;
        display.setSize(width, static_cast<int>(design::sizeEnvelopeHeight));
        display.show(values);
        display.setVisible(true);
        const auto& counter = superjx::tests::DrawingCounter::on(display);
        display.setEnabled(false);
        CHECK(counter.requests > 0);
        display.setCachedComponentImage(nullptr);
        const auto image = display.createComponentSnapshot(display.getLocalBounds(), true, 2);
        THEN("its line has the colour of an unavailable caption, without any glow")
        {
            const auto count = [&image](juce::Colour colour)
            {
                int found = 0;
                for (int y = 0; y < image.getHeight(); ++y)
                    for (int x = 0; x < image.getWidth(); ++x)
                        found += image.getPixelAt(x, y) == colour ? 1 : 0;
                return found;
            };
            CHECK(count(toJuce(design::textDisabled)) > 0);
            CHECK(count(toJuce(design::envelopeLine)) == 0);
        }
    }
}

SCENARIO("An envelope is a mark", "[RQ-DSN-014]")
{
    GIVEN("an envelope in a component")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        juce::Component parent;
        EnvelopeDisplay display;
        display.setSize(width, static_cast<int>(design::sizeEnvelopeHeight));
        parent.setSize(width, width);
        parent.setVisible(true);
        parent.addAndMakeVisible(display);
        THEN("the pointer goes through it")
        {
            CHECK(parent.getComponentAt(display.getBounds().getCentre()) == &parent);
        }
    }
}

SCENARIO("The envelopes of the window follow the sound", "[RQ-GUI-004][RQ-GUI-016][RQ-TON-002]")
{
    using superjx::editor::Target;
    using superjx::tests::DrawingCounter;
    using superjx::tests::WindowBench;
    constexpr int movedValue = 100;
    GIVEN("a window")
    {
        WindowBench bench;
        const auto& ofA = bench.canvas().column(Target::toneA).envelopes();
        const auto& ofB = bench.canvas().column(Target::toneB).envelopes();
        THEN("each Tone has two envelopes, above the controls of their sections")
        {
            REQUIRE(ofA.size() == 2);
            REQUIRE(ofB.size() == 2);
            const auto above = bench.control(Target::toneA, "tone.env1.attack").component().getBounds();
            CHECK(ofA[0]->getX() == above.getX() + static_cast<int>(design::layoutEnvelopeInset));
            CHECK(ofA[0]->getBottom() <= above.getY());
            CHECK(ofA[0]->getBounds() == ofB[0]->getBounds());
        }
        AND_GIVEN("counters of their drawings")
        {
            std::vector<DrawingCounter*> counters;
            for (const auto* envelopes : {&ofA, &ofB})
                for (const auto& envelope : *envelopes)
                    counters.push_back(&DrawingCounter::on(*envelope));
            const auto requests = [&counters]
            {
                std::vector<int> found;
                for (const auto* counter : counters)
                    found.push_back(counter->requests);
                return found;
            };
            WHEN("the attack of envelope 1 of Tone A is moved")
            {
                superjx::tests::moveTo(bench.control(Target::toneA, "tone.env1.attack"), movedValue);
                THEN("this envelope alone is drawn again")
                {
                    CHECK(requests() == std::vector{1, 0, 0, 0});
                    CHECK(ofA[0]->shown().attack > 0);
                }
            }
            WHEN("the attack of envelope 2 of Tone B is received")
            {
                const int number = bench.relay->descriptions().find("tone.env2.attack")->sysexNumber;
                bench.receive(superjx::jx10::encode(superjx::jx10::ParameterMessage{superjx::editor::addressOf(Target::toneB, 0), {{number, movedValue}}}));
                THEN("this envelope alone is drawn again")
                {
                    CHECK(requests() == std::vector{0, 0, 0, 1});
                }
            }
            WHEN("another parameter is moved")
            {
                superjx::tests::moveTo(bench.control(Target::toneA, "tone.vcf.resonance"), movedValue);
                THEN("no envelope is drawn again")
                {
                    CHECK(requests() == std::vector{0, 0, 0, 0});
                }
            }
        }
        WHEN("the envelopes of Tone A are changed, then copied to Tone B")
        {
            superjx::tests::moveTo(bench.control(Target::toneA, "tone.env1.decay"), movedValue);
            superjx::tests::moveTo(bench.control(Target::toneA, "tone.env2.release"), movedValue);
            REQUIRE_FALSE(ofA[0]->shown() == ofB[0]->shown());
            REQUIRE(bench.relay->session().copyTone(Target::toneA));
            THEN("those of B are those of A")
            {
                CHECK(ofA[0]->shown() == ofB[0]->shown());
                CHECK(ofA[1]->shown() == ofB[1]->shown());
            }
        }
    }
}
