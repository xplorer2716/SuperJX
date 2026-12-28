// SPDX-License-Identifier: AGPL-3.0-or-later
#include "WindowBench.hpp"
#include "plugin/ui/SoundText.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace superjx;
using namespace superjx::tests;
using namespace superjx::plugin::ui;
using editor::Target;

namespace
{

constexpr auto lfoModDepth = "tone.dco1.lfoDepth";
constexpr auto cutoff = "tone.vcf.cutoff";
constexpr auto editedLfoModDepth = "B DCO1 LFO MOD DEPTH          80";
constexpr int nameLine = 0;
constexpr int editedValueLine = 1;
constexpr std::size_t columns = 32;

/// First raw value that a parameter shows as a text (RQ-PRM-006).
int rawShownAs(const std::string& identifier, const std::string& text)
{
    const auto& parameter = *jx10::ParameterSet::vecoven3().find(identifier);
    for (int raw = parameter.minimum; raw <= parameter.maximum; ++raw)
        if (parameter.displayText(raw) == text)
            return raw;
    throw std::logic_error(("no value shown as " + juce::String(text)).toStdString());
}

/// Second line of the main display (RQ-GUI-009).
juce::String editedLineOf(const WindowBench& bench)
{
    return bench.canvas().mainDisplay().line(editedValueLine);
}

/// Whole Tone with a name and the same value everywhere else (RQ-SYX-003).
midi::Bytes toneMessage(Target tone, std::string_view name, std::uint8_t value)
{
    constexpr std::size_t size = 59;
    jx10::Bytes data(size, value);
    std::ranges::copy(name, data.begin());
    return jx10::encode(jx10::SoundMessage{editor::addressOf(tone, 0), data});
}

} // namespace

SCENARIO("The three names are complete and visible together", "[RQ-GUI-008]")
{
    GIVEN("names of the greatest length")
    {
        const WindowBench bench;
        auto& canvas = bench.canvas();
        CHECK(canvas.mainDisplay().line(nameLine).trimEnd() == "INIT PATCH");
        CHECK(canvas.column(Target::toneA).nameDisplay().line(0).trimEnd() == "INIT TONE");
        REQUIRE(bench.relay->session().setName(Target::patch, "STEREO POLYSYNTH 2"));
        REQUIRE(bench.relay->session().setName(Target::toneA, "SOFT BRASS"));
        REQUIRE(bench.relay->session().setName(Target::toneB, "WARM PAD 2"));
        THEN("each display holds its own, and no display hides another component")
        {
            CHECK(canvas.mainDisplay().line(nameLine) == "STEREO POLYSYNTH 2");
            CHECK(canvas.column(Target::toneA).nameDisplay().line(0) == "SOFT BRASS");
            CHECK(canvas.column(Target::toneB).nameDisplay().line(0) == "WARM PAD 2");
            CHECK(canvas.getLocalBounds().contains(canvas.mainDisplay().getBounds()));
            CHECK_FALSE(canvas.mainDisplay().getBounds().intersects(canvas.connection().getBounds()));
            for (const auto tone : {Target::toneA, Target::toneB})
            {
                auto& column = canvas.column(tone);
                CHECK(column.getLocalBounds().contains(column.nameDisplay().getBounds()));
                for (const auto& control : column.controls())
                    CHECK_FALSE(column.nameDisplay().getBounds().intersects(control->component().getBounds()));
            }
        }
        THEN("a name does not change the line of the edited value")
        {
            CHECK(editedLineOf(bench).isEmpty());
        }
    }
}

SCENARIO("The last edited value is on the main display", "[RQ-GUI-009][RQ-PRM-006]")
{
    GIVEN("the DCO1 LFO mod depth of Tone B")
    {
        WindowBench bench;
        const auto& control = bench.control(Target::toneB, lfoModDepth);
        const int raw = rawShownAs(lfoModDepth, "80");
        WHEN("it is moved to the displayed value 80")
        {
            moveTo(control, raw);
            THEN("the second line has its name and this value")
            {
                CHECK(editedLineOf(bench) == editedLfoModDepth);
            }
        }
        WHEN("it is received with this value")
        {
            bench.receive(jx10::encode(jx10::ParameterMessage{editor::addressOf(Target::toneB, 0),
                                                              {{control.parameter().sysexNumber, raw}}}));
            THEN("the second line is the same")
            {
                CHECK(editedLineOf(bench) == editedLfoModDepth);
            }
        }
        WHEN("the link is on, and the parameter of A is moved")
        {
            bench.relay->session().setLink(true);
            moveTo(bench.control(Target::toneA, lfoModDepth), raw);
            THEN("the line names both Tones, and both controls show the value")
            {
                CHECK(editedLineOf(bench) == "A+B DCO1 LFO MOD DEPTH        80");
                CHECK(shownBy(control) == raw);
            }
            THEN("a parameter of the Patch is still named alone")
            {
                pressKey(bench.control(Target::patch, "patch.common.keyMode"), 4);
                CHECK(editedLineOf(bench) == "P KEY MODE                X-FADE");
            }
        }
    }
    GIVEN("a cutoff at one end")
    {
        const WindowBench bench;
        const auto& control = bench.control(Target::toneA, cutoff);
        THEN("the display shows 00 at the bottom and 99 at the top")
        {
            moveTo(control, control.parameter().minimum);
            CHECK(editedLineOf(bench).endsWith(" 00"));
            moveTo(control, control.parameter().maximum);
            CHECK(editedLineOf(bench).endsWith(" 99"));
        }
    }
}

SCENARIO("A whole Tone leaves the last edited value", "[RQ-GUI-008][RQ-GUI-009]")
{
    GIVEN("a value edited in Tone B")
    {
        WindowBench bench;
        moveTo(bench.control(Target::toneB, lfoModDepth), rawShownAs(lfoModDepth, "80"));
        WHEN("a whole Tone A is received")
        {
            constexpr std::uint8_t value = 1;
            bench.receive(toneMessage(Target::toneA, "GLASS BELL", value));
            THEN("its name and its values are shown, and the second line stays")
            {
                CHECK(bench.canvas().column(Target::toneA).nameDisplay().line(0) == "GLASS BELL");
                CHECK(shownBy(bench.control(Target::toneA, cutoff)) == value);
                CHECK(editedLineOf(bench) == editedLfoModDepth);
            }
        }
        WHEN("Tone A, with another name, is copied to Tone B")
        {
            REQUIRE(bench.relay->session().setName(Target::toneA, "SOFT BRASS"));
            REQUIRE(bench.relay->session().copyTone(Target::toneA));
            THEN("the name of B changes, and the second line stays")
            {
                CHECK(bench.canvas().column(Target::toneB).nameDisplay().line(0) == "SOFT BRASS");
                CHECK(editedLineOf(bench) == editedLfoModDepth);
            }
        }
    }
}

SCENARIO("The line of any value holds in the main display", "[RQ-GUI-009]")
{
    GIVEN("every parameter with each of its values, and its longest target")
    {
        THEN("the text has 32 characters, with a space before the value at the right end")
        {
            for (const auto& parameter : jx10::ParameterSet::vecoven3().parameters())
                for (int raw = parameter.minimum; raw <= parameter.maximum; ++raw)
                {
                    const auto label = parameter.level == jx10::Level::tone ? labelOf(Target::toneA, true)
                                                                           : labelOf(Target::patch, true);
                    const auto value = parameter.displayText(raw);
                    const auto line = editedLine(label, parameter.name, value);
                    INFO(line);
                    REQUIRE(line.size() == columns);
                    REQUIRE(line[columns - value.size() - 1] == ' ');
                }
        }
    }
}

SCENARIO("What NRPN prevents from being sent is written on the main display", "[RQ-GUI-021][RQ-GUI-009][DEC-GUI-007]")
{
    constexpr auto warning = "NOT SENT: NEEDS SYSEX";
    GIVEN("a window with an edited value, then NRPN")
    {
        const WindowBench bench;
        moveTo(bench.control(Target::toneA, cutoff), 64);
        const auto edited = editedLineOf(bench);
        bench.relay->chooseTransport(editor::Transport::nrpn);
        CHECK(editedLineOf(bench) == edited);

        WHEN("a Patch parameter is changed by the host")
        {
            REQUIRE(bench.relay->session().change({Target::patch, 0x16}, 1, editor::Origin::host));
            const auto blocked = editedLineOf(bench);
            THEN("the warning takes the place of the value, whose control shows it")
            {
                CHECK(blocked.trimEnd() == warning);
                CHECK(shownBy(bench.control(Target::patch, "patch.common.portamentoTime")) == 1);
            }
            AND_WHEN("SysEx is chosen")
            {
                bench.relay->chooseTransport(editor::Transport::sysEx);
                THEN("the last edited value is shown again")
                {
                    CHECK(editedLineOf(bench).startsWith("P "));
                }
            }
        }
        WHEN("a project is loaded, then a new window opened")
        {
            REQUIRE(bench.relay->loadProject(bench.relay->projectText()));
            const auto shown = editedLineOf(bench);
            Canvas later(*bench.relay);
            THEN("both windows show the warning")
            {
                CHECK(shown.trimEnd() == warning);
                CHECK(later.mainDisplay().line(editedValueLine).trimEnd() == warning);
            }
        }
    }
}
