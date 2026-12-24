// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/LfoDisplay.hpp"
#include "plugin/ui/LfoShape.hpp"
#include "WindowBench.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <vector>

namespace design = superjx::design;
using namespace superjx::plugin::ui;

namespace
{

constexpr int width = 120; // about that of the LFO section
constexpr float rest = 0.5F;

/// Image of an LFO, drawn at 200 % (RQ-GUI-019).
juce::Image imageOf(const LfoValues& shown, bool isAvailable = true)
{
    LfoDisplay display;
    display.setSize(width, static_cast<int>(design::sizeEnvelopeHeight));
    display.setEnabled(isAvailable);
    display.show(shown);
    return display.createComponentSnapshot(display.getLocalBounds(), true, 2);
}

/// Pixels of a colour in an image (RQ-GUI-019).
int pixelsOf(const juce::Image& image, juce::Colour colour)
{
    int found = 0;
    for (int y = 0; y < image.getHeight(); ++y)
        for (int x = 0; x < image.getWidth(); ++x)
            found += image.getPixelAt(x, y) == colour ? 1 : 0;
    return found;
}

/// Number of times that a line goes up to the top (RQ-GUI-019).
int topsOf(const std::vector<PlotPoint>& line)
{
    int found = 0;
    for (std::size_t index = 1; index < line.size(); ++index)
        found += line[index].y == 1 && line[index - 1].y < 1 ? 1 : 0;
    return found;
}

/// Place where the line leaves the middle level (RQ-GUI-019).
float startOf(const std::vector<PlotPoint>& line)
{
    const auto moved = std::ranges::find_if(line, [](const PlotPoint& point) { return point.y != rest; });
    REQUIRE(moved != line.begin());
    REQUIRE(moved != line.end());
    // A vertical edge starts at its own place; a slope starts at the point before
    return (moved - 1)->x;
}

} // namespace

SCENARIO("The line of an LFO follows its three values", "[RQ-GUI-019]")
{
    GIVEN("any values")
    {
        const auto wave = GENERATE(LfoWave::random, LfoWave::square, LfoWave::triangle);
        const float delay = GENERATE(0.0F, 0.5F, 1.0F);
        const float rate = GENERATE(0.0F, 0.37F, 1.0F);
        const auto line = lfoLine({wave, delay, rate});
        THEN("the line goes from the left end to the right one, inside the drawing, after a flat part for the delay")
        {
            CHECK(std::ranges::is_sorted(line, {}, &PlotPoint::x));
            CHECK(line.front().x == 0);
            CHECK(line.back().x == 1);
            CHECK(std::ranges::all_of(line, [](const PlotPoint& point) { return point.y >= 0 && point.y <= 1; }));
            CHECK(line[0].y == rest);
            CHECK(line[1].y == rest);
            CHECK(line[1].x == Catch::Approx(delay * lfoLongestDelay));
            CHECK(startOf(line) == Catch::Approx(delay * lfoLongestDelay));
        }
    }
    GIVEN("a triangle without delay")
    {
        THEN("it has one period at the lowest rate and eight at the highest, and more periods for a higher rate")
        {
            CHECK(topsOf(lfoLine({LfoWave::triangle, 0, 0})) == 1);
            CHECK(topsOf(lfoLine({LfoWave::triangle, 0, 1})) == 8);
            CHECK(topsOf(lfoLine({LfoWave::triangle, 0, 0.5F})) > 1);
        }
    }
    GIVEN("a square wave")
    {
        const auto line = lfoLine({LfoWave::square, 0, 0.5F});
        THEN("each change of level is vertical")
        {
            for (std::size_t index = 2; index + 1 < line.size(); ++index)
                CHECK((line[index].y == line[index - 1].y || line[index].x == line[index - 1].x));
        }
    }
    GIVEN("the three waves with the same delay and rate")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        THEN("their drawings differ, and the same values give the same drawing")
        {
            const auto differences = [](const juce::Image& first, const juce::Image& second)
            {
                int found = 0;
                for (int y = 0; y < first.getHeight(); ++y)
                    for (int x = 0; x < first.getWidth(); ++x)
                        found += first.getPixelAt(x, y) != second.getPixelAt(x, y) ? 1 : 0;
                return found;
            };
            const LfoValues random{LfoWave::random, rest, rest};
            const LfoValues square{LfoWave::square, rest, rest};
            const LfoValues triangle{LfoWave::triangle, rest, rest};
            CHECK(differences(imageOf(random), imageOf(random)) == 0);
            CHECK(differences(imageOf(random), imageOf(square)) > 0);
            CHECK(differences(imageOf(random), imageOf(triangle)) > 0);
            CHECK(differences(imageOf(square), imageOf(triangle)) > 0);
        }
    }
}

SCENARIO("An unavailable LFO drawing has no light", "[RQ-GUI-019][RQ-DSN-005]")
{
    GIVEN("the drawing of an LFO, available and not")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const LfoValues values{LfoWave::triangle, rest, rest};
        const auto available = imageOf(values);
        const auto unavailable = imageOf(values, false);
        THEN("the unavailable line has the colour of an unavailable caption, without the colour of a lit one")
        {
            CHECK(pixelsOf(available, toJuce(design::envelopeLine)) > 0);
            CHECK(pixelsOf(unavailable, toJuce(design::textDisabled)) > 0);
            CHECK(pixelsOf(unavailable, toJuce(design::envelopeLine)) == 0);
        }
    }
}

SCENARIO("The drawing of an LFO is a mark", "[RQ-DSN-014]")
{
    GIVEN("a drawing in a component")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        juce::Component parent;
        LfoDisplay display;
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

SCENARIO("The LFO drawings of the window follow the sound", "[RQ-GUI-019][RQ-GUI-016][RQ-TON-002]")
{
    using superjx::editor::Target;
    using superjx::tests::DrawingCounter;
    using superjx::tests::WindowBench;
    constexpr int movedValue = 100;
    constexpr int betweenSquareAndTriangle = 50;
    GIVEN("a window")
    {
        WindowBench bench;
        const auto& ofA = bench.canvas().column(Target::toneA).lfos();
        const auto& ofB = bench.canvas().column(Target::toneB).lfos();
        const auto send = [&bench](Target target, const char* identifier, int value)
        {
            const int number = bench.relay->descriptions().find(identifier)->sysexNumber;
            bench.receive(superjx::jx10::encode(
                superjx::jx10::ParameterMessage{superjx::editor::addressOf(target, 0), {{number, value}}}));
        };
        THEN("each Tone has one, above its LFO controls, at the height of the envelopes")
        {
            REQUIRE(ofA.size() == 1);
            REQUIRE(ofB.size() == 1);
            const auto above = bench.control(Target::toneA, "tone.lfo.waveform").component().getBounds();
            const auto& envelope = *bench.canvas().column(Target::toneA).envelopes().front();
            CHECK(ofA[0]->getX() == above.getX() + static_cast<int>(design::layoutEnvelopeInset));
            CHECK(ofA[0]->getBottom() <= above.getY());
            CHECK(ofA[0]->getY() == envelope.getY());
            CHECK(ofA[0]->getHeight() == envelope.getHeight());
            CHECK(ofA[0]->getBounds() == ofB[0]->getBounds());
        }
        AND_GIVEN("counters of their drawings")
        {
            const auto& counterA = DrawingCounter::on(*ofA[0]);
            const auto& counterB = DrawingCounter::on(*ofB[0]);
            WHEN("the rate of the LFO of Tone A is moved")
            {
                superjx::tests::moveTo(bench.control(Target::toneA, "tone.lfo.rate"), movedValue);
                THEN("this drawing alone is drawn again")
                {
                    CHECK(counterA.requests == 1);
                    CHECK(counterB.requests == 0);
                }
            }
            WHEN("the delay of Tone B is received")
            {
                send(Target::toneB, "tone.lfo.delay", movedValue);
                THEN("this drawing alone is drawn again")
                {
                    CHECK(counterA.requests == 0);
                    CHECK(counterB.requests == 1);
                    CHECK(ofB[0]->shown().delay > 0);
                }
            }
            WHEN("a waveform value between two steps is received")
            {
                send(Target::toneA, "tone.lfo.waveform", betweenSquareAndTriangle);
                THEN("the wave is that of the step below")
                {
                    CHECK(ofA[0]->shown().wave == LfoWave::square);
                }
            }
            WHEN("another parameter is moved")
            {
                superjx::tests::moveTo(bench.control(Target::toneA, "tone.vcf.resonance"), movedValue);
                THEN("no LFO is drawn again")
                {
                    CHECK(counterA.requests == 0);
                    CHECK(counterB.requests == 0);
                }
            }
        }
    }
}
