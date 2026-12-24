// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/Tokens.hpp"
#include "midi/SimulatedPorts.hpp"
#include "plugin/Processor.hpp"
#include "plugin/SessionRelay.hpp"
#include "plugin/ui/Canvas.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/EditorWindow.hpp"
#include "plugin/ui/ToneColumn.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace design = superjx::design;
using namespace superjx;
using namespace superjx::plugin;
using namespace superjx::plugin::ui;
using editor::Origin;
using editor::ParameterId;
using editor::PortDirection;
using editor::Target;

namespace
{

const midi::PortInfo input{"in-1", "JX-10 IN"};
const midi::PortInfo output{"out-1", "JX-10 OUT"};
constexpr std::size_t toneControls = 44;

/// Window on a relay with open simulated ports (RQ-GUI-001).
struct Bench
{
    const juce::ScopedJuceInitialiser_GUI gui;
    midi::SimulatedPorts ports;
    Processor processor;
    std::unique_ptr<SessionRelay> relay;
    std::unique_ptr<EditorWindow> window;

    /// Opens both ports, then the window (RQ-GUI-001).
    Bench()
    {
        ports.addInput(input);
        ports.addOutput(output);
        relay = std::make_unique<SessionRelay>(jx10::ParameterSet::vecoven3(), ports);
        relay->choosePort(PortDirection::input, input.identifier);
        relay->choosePort(PortDirection::output, output.identifier);
        window = std::make_unique<EditorWindow>(processor, *relay);
    }

    /// Control of a parameter (RQ-GUI-002).
    [[nodiscard]] ParameterControl& control(Target tone, const std::string& identifier) const
    {
        for (const auto& control : window->content().column(tone).controls())
            if (control->parameter().id == identifier)
                return *control;
        throw std::invalid_argument(identifier);
    }

    /// Every known value of both Tones (RQ-TON-001).
    [[nodiscard]] std::map<std::pair<Target, std::string>, std::optional<int>> values() const
    {
        std::map<std::pair<Target, std::string>, std::optional<int>> found;
        for (const auto tone : {Target::toneA, Target::toneB})
            for (const auto& parameter : relay->descriptions().parameters())
                if (parameter.level == jx10::Level::tone)
                    found[{tone, parameter.id}] = relay->session().value({tone, parameter.sysexNumber});
        return found;
    }

    /// Lets the message thread do all that was asked before; once for each bench (DEC-MID-006).
    static void runPending()
    {
        auto* const manager = juce::MessageManager::getInstance();
        manager->stopDispatchLoop();
        manager->runDispatchLoop();
    }
};

/// Value that a control shows: that of the slider, or the step whose light is on (RQ-GUI-003).
int shown(const ParameterControl& control)
{
    if (const auto* slider = dynamic_cast<const ValueSlider*>(&control.component()))
        return juce::roundToInt(slider->getValue());
    return dynamic_cast<const StepSelector&>(control.component()).shownStep();
}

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
    if (auto* slider = dynamic_cast<ValueSlider*>(&control.component()))
    {
        const int value = shown(control) == parameter.maximum ? parameter.minimum : parameter.maximum;
        slider->setValue(value, juce::sendNotificationSync);
        return value;
    }
    auto& selector = dynamic_cast<StepSelector&>(control.component());
    const std::size_t last = parameter.steps.size() - 1;
    const std::size_t step = selector.shownStep() == static_cast<int>(last) ? 0 : last;
    selector.keys()[selector.keys().size() == 1 ? 0 : step]->onClick();
    return parameter.steps[step].value;
}

} // namespace

SCENARIO("Both columns show the sound of the session", "[RQ-GUI-001][RQ-GUI-002][DEC-GUI-004]")
{
    GIVEN("a window that opens")
    {
        const Bench bench;
        THEN("each column has 44 controls, which show the values of its Tone")
        {
            for (const auto tone : {Target::toneA, Target::toneB})
            {
                const auto& controls = bench.window->content().column(tone).controls();
                CHECK(controls.size() == toneControls);
                for (const auto& control : controls)
                {
                    const auto& parameter = control->parameter();
                    INFO(parameter.id);
                    const auto value = bench.relay->session().value({tone, parameter.sysexNumber});
                    REQUIRE(value.has_value());
                    CHECK(shown(*control) == expected(parameter, *value));
                }
            }
        }
        THEN("each control is at the same place in both columns, inside the window")
        {
            auto& canvas = bench.window->content();
            const auto& first = canvas.column(Target::toneA).controls();
            const auto& second = canvas.column(Target::toneB).controls();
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
        const Bench bench;
        const auto tone = GENERATE(Target::toneA, Target::toneB);
        WHEN("each control of a Tone is moved in turn")
        {
            THEN("its value alone changes in the session, and the control shows it")
            {
                for (const auto& control : bench.window->content().column(tone).controls())
                {
                    INFO(control->parameter().id);
                    auto values = bench.values();
                    const int raw = move(*control);
                    values[{tone, control->parameter().id}] = raw;
                    CHECK(bench.values() == values);
                    CHECK(shown(*control) == expected(control->parameter(), raw));
                }
            }
        }
    }
}

SCENARIO("A control follows the synthesizer", "[RQ-MID-007][RQ-MID-008][RQ-PRM-004]")
{
    GIVEN("a window with open ports")
    {
        Bench bench;
        const auto& waveform = bench.control(Target::toneB, "tone.dco1.waveform");
        const auto& other = bench.control(Target::toneA, "tone.dco1.waveform");
        const int before = shown(other);
        constexpr int betweenPulseAndSquare = 0x5F;
        constexpr int pulse = 2;
        WHEN("a value between two steps is received")
        {
            const auto message = jx10::encode(jx10::ParameterMessage{
                {0, jx10::Level::tone, jx10::Group::lower}, {{waveform.parameter().sysexNumber, betweenPulseAndSquare}}});
            REQUIRE(bench.ports.receive(input.identifier, message));
            Bench::runPending();
            THEN("the light of the lower step is on, the value is kept, the other Tone does not change, and nothing is sent")
            {
                CHECK(shown(waveform) == pulse);
                CHECK(bench.relay->session().value({Target::toneB, waveform.parameter().sysexNumber}) == betweenPulseAndSquare);
                CHECK(shown(other) == before);
                CHECK(bench.ports.sent(output.identifier).empty());
            }
        }
    }
}

SCENARIO("The letter of a Tone is a mark", "[RQ-DSN-006][RQ-DSN-014]")
{
    GIVEN("a column")
    {
        const Bench bench;
        const auto [tone, accent, otherAccent] =
            GENERATE(std::tuple{Target::toneA, design::accentToneA, design::accentToneB},
                     std::tuple{Target::toneB, design::accentToneB, design::accentToneA});
        auto& column = bench.window->content().column(tone);
        THEN("the plate holds the accent of its Tone only, and no component takes the pointer there")
        {
            constexpr float scale = 4;
            const juce::Rectangle<float> plate{design::layoutLetterInset, design::layoutLetterOffset, design::sizeLetterPlate,
                                               design::sizeLetterPlate};
            const auto image = column.createComponentSnapshot(plate.toNearestInt(), true, scale);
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
            CHECK(count(design::surfacePlate) > 0);
            CHECK(column.getComponentAt(plate.getCentre().toInt()) == &column);
        }
    }
}
