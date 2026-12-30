// SPDX-License-Identifier: AGPL-3.0-or-later
#include "WindowBench.hpp"
#include "design/Tokens.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <set>
#include <string>

namespace design = superjx::design;
using namespace superjx;
using namespace superjx::tests;
using namespace superjx::plugin::ui;
using editor::Target;
using editor::Transport;
using namespace std::chrono_literals;

namespace
{

constexpr int captionMiddle = 8;

/// Place of the canvas that is on a component (RQ-GUI-024).
juce::Point<int> placeOn(const Canvas& canvas, const juce::Component& component, juce::Point<int> local)
{
    return canvas.getLocalPoint(&component, local);
}

/// Middle of the caption of a control, above its keys and not above their lights (RQ-GUI-024).
juce::Point<int> captionOf(const Canvas& canvas, const ParameterControl& control)
{
    const auto& component = control.component();
    return placeOn(canvas, component, {component.getWidth() / 2 + 4, captionMiddle});
}

} // namespace

SCENARIO("Each caption of a parameter has its help text", "[RQ-GUI-024][RQ-PRM-007]")
{
    GIVEN("the window")
    {
        const WindowBench bench;
        const auto& canvas = bench.canvas();
        const std::set<std::string> singleKeys{"HOLD", "PORTA", "BEND", "PLAY"};
        THEN("the caption gives the text of the parameter, and what is below gives none, except a key that holds its caption")
        {
            for (const auto target : {Target::toneA, Target::toneB, Target::patch})
                for (const auto& control : canvas.controls(target))
                {
                    INFO(control->parameter().id);
                    const auto& component = control->component();
                    const auto help = juce::String::fromUTF8(control->parameter().help.c_str());
                    CHECK(help.isNotEmpty());
                    CHECK(canvas.helpAt(captionOf(canvas, *control)) == help);
                    const auto below = canvas.helpAt(placeOn(canvas, component, {component.getWidth() / 2 + 4, component.getHeight() - 10}));
                    CHECK(below == (singleKeys.contains(control->parameter().caption) ? help : juce::String()));
                }
        }
        WHEN("NRPN makes the Patch unavailable")
        {
            bench.relay->chooseTransport(Transport::nrpn);
            THEN("its captions keep their texts")
            {
                CHECK(canvas.helpAt(captionOf(canvas, bench.control(Target::patch, "patch.common.balance"))).isNotEmpty());
            }
        }
    }
}

SCENARIO("The displays and the commands tell what a click does", "[RQ-GUI-024][RQ-GUI-011][RQ-SYC-002][RQ-SYC-003]")
{
    GIVEN("the window")
    {
        const WindowBench bench;
        auto& canvas = bench.canvas();
        const auto onName = [&canvas](const SegmentDisplay& display) { return canvas.helpAt(placeOn(canvas, display, {40, 12})); };
        const auto onNumber = [&canvas](const SegmentDisplay& display)
        { return canvas.helpAt(placeOn(canvas, display, display.numberArea().getCentre())); };
        THEN("a name gives the double click, and a number the click")
        {
            CHECK(onName(canvas.mainDisplay()).startsWith("Double-click to change the name of the Patch"));
            CHECK(onNumber(canvas.mainDisplay()).startsWith("Click to load another Patch"));
            for (const auto tone : {Target::toneA, Target::toneB})
            {
                CHECK(onName(canvas.column(tone).nameDisplay()).startsWith("Double-click to change the name of the Tone"));
                CHECK(onNumber(canvas.column(tone).nameDisplay()).startsWith("Click to load another Tone"));
            }
            const auto& display = canvas.mainDisplay();
            CHECK(canvas.helpAt(placeOn(canvas, display, {40, display.getHeight() - 12})).isEmpty());
        }
        THEN("the titles and the captions of the commands have a text, and their keys have none")
        {
            auto& strip = canvas.commands();
            const auto inStrip = [&canvas, &strip](juce::Point<int> place) { return canvas.helpAt(placeOn(canvas, strip, place)); };
            const auto above = [](const juce::Component& key) { return juce::Point<int>{key.getBounds().getCentreX(), key.getY() - captionMiddle}; };
            CHECK(inStrip(above(strip.stepKey(StepWay::down))) == "Loads the previous Patch.");
            CHECK(inStrip(above(strip.stepKey(StepWay::up))) == "Loads the next Patch.");
            const int middle = strip.getWidth() / 2;
            CHECK(inStrip({middle, static_cast<int>(design::layoutCopyOffset)}).startsWith("Copies a Tone"));
            CHECK(inStrip({middle, static_cast<int>(design::layoutLinkOffset)}).startsWith("While it is lit"));
            for (const auto* key : {&strip.stepKey(StepWay::up), &strip.copyKey(Target::toneA), &strip.linkKey()})
                CHECK(inStrip(key->getBounds().getCentre()).isEmpty());
        }
        THEN("so do the ports, the transport and the dial")
        {
            auto& connection = canvas.connection();
            CHECK(canvas.helpAt(placeOn(canvas, connection, connection.menuArea().getCentre())).startsWith("Click to choose the MIDI ports"));
            const auto& key = connection.transportKey(Transport::sysEx);
            CHECK(canvas.helpAt(placeOn(canvas, connection, {key.getBounds().getCentreX(), key.getY() - captionMiddle}))
                      .startsWith("Messages sent to the JX-10"));
            CHECK(canvas.helpAt({static_cast<int>(design::layoutDialNameInset) + 10, static_cast<int>(design::layoutDialNameOffset) - 4})
                      .startsWith("Changes step by step"));
        }
    }
}

SCENARIO("A help text waits for one second", "[RQ-GUI-024][DEC-GUI-012]")
{
    GIVEN("the pointer on a caption")
    {
        const WindowBench bench;
        auto& canvas = bench.canvas();
        auto& tip = canvas.help();
        const auto& cutoff = bench.control(Target::toneB, "tone.vcf.cutoff");
        const auto& resonance = bench.control(Target::toneB, "tone.vcf.resonance");
        const auto place = captionOf(canvas, cutoff);
        const auto textOf = [](const ParameterControl& control) { return juce::String::fromUTF8(control.parameter().help.c_str()); };
        const midi::TimePoint start{100s};
        tip.update(place, start);
        tip.update(place, start + 999ms);
        const auto before = tip.shownText();
        tip.update(place, start + 1s);
        THEN("its text is shown after one second, not before")
        {
            CHECK(before.isEmpty());
            CHECK(tip.shownText() == textOf(cutoff));
            CHECK(tip.isVisible());
            CHECK_FALSE(tip.getBounds().contains(place));
        }
        WHEN("the pointer goes to the next caption")
        {
            const auto next = captionOf(canvas, resonance);
            tip.update(next, start + 1100ms);
            const auto atOnce = tip.shownText();
            tip.update(next, start + 2100ms);
            THEN("the text goes, and that of the other one waits for a second too")
            {
                CHECK(atOnce.isEmpty());
                CHECK(tip.shownText() == textOf(resonance));
            }
        }
        WHEN("a button is pressed, or the pointer leaves the window")
        {
            tip.update(std::nullopt, start + 1100ms);
            THEN("the text goes")
            {
                CHECK(tip.shownText().isEmpty());
                CHECK_FALSE(tip.isVisible());
            }
        }
    }
}

SCENARIO("Every help text is whole and inside the window", "[RQ-GUI-024][RQ-DSN-009]")
{
    GIVEN("the window")
    {
        const WindowBench bench;
        auto& canvas = bench.canvas();
        auto& tip = canvas.help();
        THEN("each text fits in its frame, beside the pointer")
        {
            midi::TimePoint now{100s};
            for (const auto target : {Target::toneA, Target::toneB, Target::patch})
                for (const auto& control : canvas.controls(target))
                {
                    INFO(control->parameter().id);
                    const auto place = captionOf(canvas, *control);
                    tip.update(std::nullopt, now);
                    tip.update(place, now);
                    now += 1s;
                    tip.update(place, now);
                    REQUIRE(tip.isVisible());
                    CHECK(canvas.getLocalBounds().contains(tip.getBounds()));
                    CHECK_FALSE(tip.getBounds().contains(place));
                    juce::AttributedString text(tip.shownText());
                    text.setFont(tip.getLookAndFeel().getPopupMenuFont());
                    juce::TextLayout lines;
                    const auto room = tip.getLocalBounds().reduced(static_cast<int>(design::spaceDefault));
                    lines.createLayout(text, static_cast<float>(room.getWidth()));
                    CHECK(lines.getHeight() <= static_cast<float>(room.getHeight()));
                }
        }
        THEN("it takes no click")
        {
            bool isTaken = true;
            bool isTakenByParts = true;
            tip.getInterceptsMouseClicks(isTaken, isTakenByParts);
            CHECK_FALSE(isTaken);
        }
    }
}
