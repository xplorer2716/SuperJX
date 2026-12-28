// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/Tokens.hpp"
#include "WindowBench.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/PlotDisplay.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <tuple>
#include <vector>

namespace design = superjx::design;
using namespace superjx;
using namespace superjx::tests;
using namespace superjx::plugin::ui;
using editor::Target;

namespace
{

constexpr std::size_t toneControls = 44;

/// Value that a control must show for a raw one (RQ-PRM-004).
int expected(const jx10::Parameter& parameter, int raw)
{
    return parameter.steps.empty() ? raw : static_cast<int>(parameter.stepAt(raw));
}

/// Moves a control as the user does, to its highest value, or to its lowest one if it is already there; gives the raw value
/// (RQ-GUI-003).
int move(ParameterControl& control)
{
    const auto& parameter = control.parameter();
    if (parameter.steps.empty())
    {
        const int value = shownBy(control) == parameter.maximum ? parameter.minimum : parameter.maximum;
        moveTo(control, value);
        return value;
    }
    const std::size_t last = parameter.steps.size() - 1;
    const std::size_t step = shownBy(control) == static_cast<int>(last) ? 0 : last;
    pressKey(control, step);
    return parameter.steps[step].value;
}

/// Head of a column, from its left edge to the display of its name (RQ-GUI-001, RQ-DSN-006).
juce::Rectangle<int> titleOf(ToneColumn& column)
{
    const int left = static_cast<int>(design::layoutToneTitleInset);
    return {left, static_cast<int>(design::layoutToneTitleOffset), column.nameDisplay().getX() - left,
            static_cast<int>(design::sizeToneTitleHeight)};
}

} // namespace

SCENARIO("Both columns show the sound of the session", "[RQ-GUI-001][RQ-GUI-002][DEC-GUI-004]")
{
    GIVEN("a window that opens")
    {
        const WindowBench bench;
        THEN("each column has 44 controls, which show the values of its Tone")
        {
            for (const auto tone : {Target::toneA, Target::toneB})
            {
                const auto& controls = bench.canvas().column(tone).controls();
                CHECK(controls.size() == toneControls);
                for (const auto& control : controls)
                {
                    const auto& parameter = control->parameter();
                    INFO(parameter.id);
                    const auto value = bench.relay->session().value({tone, parameter.sysexNumber});
                    REQUIRE(value.has_value());
                    CHECK(shownBy(*control) == expected(parameter, *value));
                }
            }
        }
        THEN("each control is at the same place in both columns, Tone B on the left, inside the window")
        {
            auto& canvas = bench.canvas();
            const auto& first = canvas.column(Target::toneB).controls();
            const auto& second = canvas.column(Target::toneA).controls();
            REQUIRE(first.size() == second.size());
            for (std::size_t index = 0; index < first.size(); ++index)
            {
                CHECK(first[index]->parameter().id == second[index]->parameter().id);
                const auto left = canvas.getLocalArea(&first[index]->component(), first[index]->component().getLocalBounds());
                const auto right =
                    canvas.getLocalArea(&second[index]->component(), second[index]->component().getLocalBounds());
                CHECK(left.translated(columnDistance(), 0) == right);
                CHECK(canvas.getLocalBounds().contains(right));
            }
        }
    }
}

SCENARIO("A control changes its own parameter only", "[RQ-TON-001][RQ-GUI-003][DEC-GUI-004]")
{
    GIVEN("a window on the starting sound")
    {
        const WindowBench bench;
        const auto tone = GENERATE(Target::toneA, Target::toneB);
        WHEN("each control of a Tone is moved in turn")
        {
            THEN("its value alone changes in the session, and the control shows it")
            {
                for (const auto& control : bench.canvas().column(tone).controls())
                {
                    INFO(control->parameter().id);
                    auto values = bench.values();
                    const int raw = move(*control);
                    values[{tone, control->parameter().id}] = raw;
                    CHECK(bench.values() == values);
                    CHECK(shownBy(*control) == expected(control->parameter(), raw));
                }
            }
        }
    }
}

SCENARIO("A control follows the synthesizer", "[RQ-MID-007][RQ-MID-008][RQ-PRM-004]")
{
    GIVEN("a window with open ports")
    {
        WindowBench bench;
        const auto& waveform = bench.control(Target::toneB, "tone.dco1.waveform");
        const auto& other = bench.control(Target::toneA, "tone.dco1.waveform");
        const int before = shownBy(other);
        constexpr int betweenPulseAndSaw = 0x5F;
        constexpr int pulse = 2;
        WHEN("a value between two steps is received")
        {
            const auto message = jx10::encode(jx10::ParameterMessage{
                {0, jx10::Level::tone, jx10::Group::lower}, {{waveform.parameter().sysexNumber, betweenPulseAndSaw}}});
            bench.receive(message);
            THEN("the light of the lower step is on, the value is kept, the other Tone does not change, and nothing is sent")
            {
                CHECK(shownBy(waveform) == pulse);
                CHECK(bench.relay->session().value({Target::toneB, waveform.parameter().sysexNumber}) == betweenPulseAndSaw);
                CHECK(shownBy(other) == before);
                CHECK(bench.ports.sent(WindowBench::output.identifier).empty());
            }
        }
    }
}

SCENARIO("The title of a Tone is a mark", "[RQ-DSN-006][RQ-DSN-014]")
{
    GIVEN("a column")
    {
        const WindowBench bench;
        const auto [tone, accent, otherAccent] =
            GENERATE(std::tuple{Target::toneA, design::accentToneA, design::accentToneB},
                     std::tuple{Target::toneB, design::accentToneB, design::accentToneA});
        auto& column = bench.canvas().column(tone);
        THEN("the word and the letter have the accent of its Tone only, and no component takes the pointer there")
        {
            constexpr float scale = 4;
            const auto title = titleOf(column);
            const auto image = column.createComponentSnapshot(title, true, scale);
            const auto count = [&image](design::Colour colour)
            {
                int found = 0;
                for (int y = 0; y < image.getHeight(); ++y)
                    for (int x = 0; x < image.getWidth(); ++x)
                        found += image.getPixelAt(x, y) == toJuce(colour) ? 1 : 0;
                return found;
            };
            CHECK(count(accent) > 0);
            CHECK(count(otherAccent) == 0);
            CHECK(count(design::textPrimary) == 0);
            CHECK(column.getComponentAt(title.getCentre()) == &column);
        }
        THEN("the pointer over it, pressed or not, changes nothing")
        {
            const auto area = titleOf(column);
            const auto idle = column.createComponentSnapshot(area);
            const auto place = area.getCentre().toFloat();
            const juce::MouseEvent event{juce::Desktop::getInstance().getMainMouseSource(), place,
                                         juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 0, 0, 0, 0, 0, &column,
                                         &column, juce::Time(), place, juce::Time(), 1, false};
            column.mouseEnter(event);
            column.mouseDown(event);
            const auto pressed = column.createComponentSnapshot(area);
            int differences = 0;
            for (int y = 0; y < idle.getHeight(); ++y)
                for (int x = 0; x < idle.getWidth(); ++x)
                    differences += idle.getPixelAt(x, y) != pressed.getPixelAt(x, y) ? 1 : 0;
            CHECK(differences == 0);
        }
    }
}

SCENARIO("The envelopes are the only drawings of a column", "[RQ-GUI-004][RQ-GUI-019]")
{
    const juce::ScopedJuceInitialiser_GUI gui;

    GIVEN("the column of each Tone")
    {
        const WindowBench bench;
        const auto tone = GENERATE(Target::toneA, Target::toneB);
        const auto& column = bench.canvas().column(tone);
        THEN("it has the drawings of its two envelopes and no other")
        {
            std::vector<const juce::Component*> drawings;
            for (const auto* child : column.getChildren())
                if (dynamic_cast<const PlotDisplay*>(child) != nullptr)
                    drawings.push_back(child);
            REQUIRE(drawings.size() == 2);
            CHECK(drawings.front() == column.envelopes().front().get());
            CHECK(drawings.back() == column.envelopes().back().get());
        }
        THEN("the sliders of the LFO are at the height of those of the envelopes")
        {
            CHECK(bench.control(tone, "tone.lfo.rate").component().getY() ==
                  bench.control(tone, "tone.env1.attack").component().getY());
        }
    }
}

SCENARIO("A slider that the user holds does not follow its controller", "[RQ-STA-010]")
{
    GIVEN("controller 20 assigned to \"LPF Cutoff\" of Tone A, whose slider is held")
    {
        WindowBench bench;
        const midi::PortInfo keyboard{"in-2", "Keyboard"};
        bench.ports.addInput(keyboard);
        auto& session = bench.relay->session();
        session.chooseController(keyboard.identifier);
        const auto all = editor::soundChoices(bench.relay->descriptions());
        session.assignControllers({{*std::ranges::find(all, "a.tone.vcf.cutoff", &editor::SoundChoice::identifier), 20}});
        const auto& control = bench.control(Target::toneA, "tone.vcf.cutoff");
        auto& slider = dynamic_cast<ValueSlider&>(control.component());
        moveTo(control, 30);
        slider.onDragStart();
        REQUIRE(bench.ports.receive(keyboard.identifier, midi::Bytes{0xB0, 20, 64}));
        SECTION("it arrives during the move")
        {
            WindowBench::runPending();
            CHECK(shownBy(control) == 30);
        }
        SECTION("the slider is released, or its window gone, before it is applied")
        {
            if (GENERATE(true, false))
                slider.onDragEnd();
            else
                bench.window.reset();
            WindowBench::runPending();
            CHECK(session.value({Target::toneA, 0x22}) == 64);
        }
    }
}
