// SPDX-License-Identifier: AGPL-3.0-or-later
#include "WindowBench.hpp"
#include "design/Tokens.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <chrono>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace superjx;
using namespace superjx::plugin::ui;
using superjx::editor::Target;
using superjx::tests::moveTo;
using superjx::tests::pressKey;
using superjx::tests::shownBy;
using superjx::tests::WindowBench;

namespace
{

constexpr auto lfoModDepth = "tone.dco1.lfoDepth";
constexpr auto cutoff = "tone.vcf.cutoff";
constexpr auto waveform = "tone.dco1.waveform";
constexpr auto keyMode = "patch.common.keyMode";
constexpr int editedValueLine = 1;
const int right = juce::KeyPress::rightKey;
const int left = juce::KeyPress::leftKey;

/// Turns the dial of a window by one step (RQ-GUI-017).
void turn(const WindowBench& bench, int key)
{
    auto& dial = bench.canvas().alphaDial();
    if (dial.isEnabled())
        CHECK(dial.keyPressed(juce::KeyPress(key)));
    else
        static_cast<void>(dial.keyPressed(juce::KeyPress(key)));
}

/// Lowest raw value that the JX-10 shows with a text (RQ-PRM-006).
int rawShownAs(const ParameterControl& control, const std::string& text)
{
    int raw = control.parameter().minimum;
    while (control.parameter().displayText(raw) != text)
        ++raw;
    return raw;
}

/// Text of the last edited value (RQ-GUI-009).
juce::String editedLineOf(const WindowBench& bench)
{
    return bench.canvas().mainDisplay().line(editedValueLine);
}

/// Event of the mouse at an angle around the middle of a dial, clockwise from the top (RQ-GUI-017).
juce::MouseEvent eventAt(AlphaDial& dial, float degrees, float distance)
{
    const float angle = juce::degreesToRadians(degrees);
    const auto place = dial.getLocalBounds().toFloat().getCentre().getPointOnCircumference(distance, angle);
    return {juce::Desktop::getInstance().getMainMouseSource(), place, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier),
            0, 0, 0, 0, 0, &dial, &dial, juce::Time(), place, juce::Time(), 1, true};
}

} // namespace

SCENARIO("The dial changes the last parameter moved", "[RQ-GUI-017][RQ-GUI-009]")
{
    GIVEN("the DCO1 LFO mod depth of Tone B just moved to the displayed value 80")
    {
        WindowBench bench;
        const auto& control = bench.control(Target::toneB, lfoModDepth);
        moveTo(control, rawShownAs(control, "80"));
        const auto others = [&bench]
        {
            auto values = bench.values();
            values.erase({Target::toneB, lfoModDepth});
            return values;
        };
        const auto earlier = others();
        WHEN("the dial is turned one step to the right")
        {
            turn(bench, right);
            THEN("the display, the slider and the message hold the next value, and nothing else changes")
            {
                const int next = rawShownAs(control, "81");
                CHECK(editedLineOf(bench) == "B DCO1 LFO MOD DEPTH          81");
                CHECK(shownBy(control) == next);
                CHECK(others() == earlier);
                const auto isSent = [&]
                {
                    for (const auto& message : bench.ports.sent(WindowBench::output.identifier))
                        if (message == jx10::encode(jx10::ParameterMessage{editor::addressOf(Target::toneB, 0),
                                                                           {{control.parameter().sysexNumber, next}}}))
                            return true;
                    return false;
                };
                const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
                while (!isSent() && std::chrono::steady_clock::now() < end)
                    juce::Thread::sleep(1);
                CHECK(isSent());
            }
        }
        WHEN("the dial is turned one step to the left")
        {
            turn(bench, left);
            THEN("the earlier value is shown")
            {
                CHECK(control.valueText() == "79");
            }
        }
        WHEN("another parameter is received, then the dial is turned")
        {
            const auto& received = bench.control(Target::toneA, cutoff);
            bench.receive(jx10::encode(jx10::ParameterMessage{editor::addressOf(Target::toneA, 0),
                                                              {{received.parameter().sysexNumber, 10}}}));
            REQUIRE(shownBy(received) == 10);
            turn(bench, right);
            THEN("the first one changes, and the display shows it again")
            {
                CHECK(shownBy(received) == 10);
                CHECK(control.valueText() == "81");
                CHECK(editedLineOf(bench) == "B DCO1 LFO MOD DEPTH          81");
            }
        }
        WHEN("Tone A is copied to Tone B, then the dial is turned")
        {
            REQUIRE(bench.relay->session().change({Target::toneA, control.parameter().sysexNumber},
                                                  rawShownAs(control, "20"), editor::Origin::host));
            REQUIRE(bench.relay->session().copyTone(Target::toneA));
            turn(bench, right);
            THEN("the step starts from the copied value")
            {
                CHECK(control.valueText() == "21");
            }
        }
    }
    GIVEN("the link on, and a parameter of Tone A moved")
    {
        WindowBench bench;
        bench.relay->session().setLink(true);
        const auto& control = bench.control(Target::toneA, lfoModDepth);
        moveTo(control, rawShownAs(control, "80"));
        WHEN("the link is turned off, and the dial is turned")
        {
            bench.relay->session().setLink(false);
            turn(bench, right);
            THEN("the parameter that was moved changes, not the one that followed it")
            {
                CHECK(control.valueText() == "81");
                CHECK(bench.control(Target::toneB, lfoModDepth).valueText() == "80");
            }
        }
    }
    GIVEN("a parameter with keys")
    {
        WindowBench bench;
        const auto [target, identifier] = GENERATE(std::pair{Target::toneA, waveform}, std::pair{Target::patch, keyMode});
        const auto& control = bench.control(target, identifier);
        pressKey(control, 1);
        THEN("each step of the dial goes to the next key, and stops at the ends")
        {
            turn(bench, right);
            CHECK(shownBy(control) == 2);
            for (const int expected : {1, 0, 0})
            {
                turn(bench, left);
                CHECK(shownBy(control) == expected);
            }
        }
    }
}

SCENARIO("The dial does nothing when it cannot", "[RQ-GUI-017][RQ-GUI-013][RQ-DSN-014]")
{
    GIVEN("a window just opened")
    {
        const WindowBench bench;
        const auto earlier = bench.values();
        WHEN("the dial is turned")
        {
            turn(bench, right);
            THEN("it is drawn as unavailable, no value changes, and nothing is sent")
            {
                CHECK_FALSE(bench.canvas().alphaDial().isEnabled());
                CHECK(bench.values() == earlier);
                CHECK(bench.ports.sent(WindowBench::output.identifier).empty());
            }
        }
    }
    GIVEN("a parameter at one of its limits")
    {
        const WindowBench bench;
        const auto& control = bench.control(Target::toneA, cutoff);
        const bool isAtTop = GENERATE(true, false);
        moveTo(control, control.parameter().maximum / 2);
        moveTo(control, isAtTop ? control.parameter().maximum : control.parameter().minimum);
        const auto earlier = bench.values();
        int changes = 0;
        bench.canvas().alphaDial().onStep = [&changes, inner = bench.canvas().alphaDial().onStep](int direction)
        {
            ++changes;
            inner(direction);
        };
        WHEN("the dial is turned beyond it")
        {
            turn(bench, isAtTop ? right : left);
            THEN("the step is given, and no value changes")
            {
                CHECK(changes == 1);
                CHECK(bench.values() == earlier);
            }
        }
    }
    GIVEN("a parameter of the Patch just changed, then NRPN chosen")
    {
        const WindowBench bench;
        pressKey(bench.control(Target::patch, keyMode), 1);
        CHECK(bench.canvas().alphaDial().isEnabled());
        (void)bench.relay->session().chooseTransport(editor::Transport::nrpn);
        bench.canvas().connectionChanged();
        const auto earlier = bench.values();
        WHEN("the dial is turned")
        {
            turn(bench, right);
            THEN("it is unavailable, and no value changes")
            {
                CHECK_FALSE(bench.canvas().alphaDial().isEnabled());
                CHECK(bench.values() == earlier);
            }
        }
        WHEN("a parameter of a Tone is moved")
        {
            const auto& counter = superjx::tests::DrawingCounter::on(bench.canvas().alphaDial());
            moveTo(bench.control(Target::toneA, cutoff), 10);
            THEN("it is available again, and drawn so")
            {
                CHECK(bench.canvas().alphaDial().isEnabled());
                CHECK(counter.requests > 0);
            }
        }
    }
}

SCENARIO("The dial is turned with the mouse", "[RQ-GUI-017]")
{
    GIVEN("a dial and the sum of its steps")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        AlphaDial dial;
        int sum = 0;
        dial.onStep = [&sum](int direction) { sum += direction; };
        constexpr float edge = design::sizeDialDiameter / 2 - design::spaceDefault;
        const auto dragThrough = [&dial](std::vector<float> degrees)
        {
            dial.mouseDown(eventAt(dial, degrees.front(), edge));
            for (const float angle : degrees)
                dial.mouseDrag(eventAt(dial, angle, edge));
        };
        THEN("a turn of 36 steps goes through the top and the bottom without any jump")
        {
            dragThrough({5, 95, 185, 275, 366});
            CHECK(sum == 36);
        }
        THEN("the other way gives steps to the left")
        {
            dragThrough({5, -46});
            CHECK(sum == -5);
        }
        THEN("small moves add up")
        {
            dragThrough({0, 4, 8, 12, 16, 21});
            CHECK(sum == 2);
        }
        THEN("a press, and a pointer that goes through the middle, give no step")
        {
            dial.mouseDown(eventAt(dial, 0, edge));
            dial.mouseDrag(eventAt(dial, 0, 1));
            dial.mouseDrag(eventAt(dial, 180, edge));
            CHECK(sum == 0);
        }
        THEN("each notch of the wheel gives one step, and a smooth wheel adds up")
        {
            const auto event = eventAt(dial, 0, edge);
            dial.mouseWheelMove(event, {0, 0.1F, false, false, false});
            CHECK(sum == 1);
            dial.mouseWheelMove(event, {0, -0.9F, false, false, false});
            CHECK(sum == 0);
            for (int part = 0; part < 5; ++part)
                dial.mouseWheelMove(event, {0, 0.1F, false, true, false});
            CHECK(sum == 1);
        }
        THEN("the pointer takes the disc only, not the corners")
        {
            CHECK(dial.hitTest(dial.getWidth() / 2, dial.getHeight() / 2));
            CHECK_FALSE(dial.hitTest(static_cast<int>(design::spaceDefault), static_cast<int>(design::spaceDefault)));
        }
        THEN("another key is left to the window")
        {
            CHECK_FALSE(dial.keyPressed(juce::KeyPress(juce::KeyPress::returnKey)));
        }
    }
}
