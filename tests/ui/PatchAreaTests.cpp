// SPDX-License-Identifier: AGPL-3.0-or-later
#include "WindowBench.hpp"
#include "design/Tokens.hpp"
#include "jx10/SysEx.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/ControlLayout.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cstdint>
#include <tuple>
#include <utility>

namespace design = superjx::design;
using namespace superjx;
using namespace superjx::tests;
using namespace superjx::plugin::ui;
using editor::Target;
using editor::Transport;

namespace
{

constexpr auto keyMode = "patch.common.keyMode";
constexpr auto keyModeExtension = "patch.common.keyModeExtension";
constexpr auto bendRange = "patch.common.bendRange";
constexpr auto bendRangeExtension = "patch.common.bendRangeExtension";
constexpr auto shift = "patch.upper.chromaticShift";
constexpr auto portamentoTime = "patch.common.portamentoTime";
constexpr std::size_t patchControls = 29;
constexpr std::size_t patchSize = 53;
constexpr std::size_t oldPatchSize = 51;

/// Number of pixels of a colour in the area (RQ-DSN-005).
int count(PatchArea& area, design::Colour colour)
{
    constexpr float scale = 2;
    const auto image = area.createComponentSnapshot(area.getLocalBounds(), true, scale);
    int found = 0;
    for (int y = 0; y < image.getHeight(); ++y)
        for (int x = 0; x < image.getWidth(); ++x)
            found += image.getPixelAt(x, y) == toJuce(colour) ? 1 : 0;
    return found;
}

/// Whole Patch with its first data bytes only, 51 in an old file, and with a key mode (RQ-SYX-004, FACT-HWT-134).
midi::Bytes patchMessage(std::size_t size, int keyModeValue, int extensionValue)
{
    const auto& descriptions = jx10::ParameterSet::vecoven3();
    jx10::Bytes data;
    for (const int value : descriptions.startingValues(jx10::Level::patch))
        data.push_back(static_cast<std::uint8_t>(value));
    data[static_cast<std::size_t>(descriptions.find(keyMode)->sysexNumber)] = static_cast<std::uint8_t>(keyModeValue);
    data[static_cast<std::size_t>(descriptions.find(keyModeExtension)->sysexNumber)] =
        static_cast<std::uint8_t>(extensionValue);
    data.resize(size);
    return jx10::encode(jx10::SoundMessage{editor::addressOf(Target::patch, 0), data});
}

} // namespace

SCENARIO("The key mode is one control for two parameters", "[RQ-GUI-007][RQ-PAT-002]")
{
    GIVEN("the area of the Patch")
    {
        const WindowBench bench;
        const auto& control = bench.control(Target::patch, keyMode);
        const auto [step, value, extension] =
            GENERATE(std::tuple{std::size_t{0}, 0, 0}, std::tuple{std::size_t{1}, 1, 0}, std::tuple{std::size_t{2}, 2, 0},
                     std::tuple{std::size_t{3}, 3, 0}, std::tuple{std::size_t{4}, 0, 1}, std::tuple{std::size_t{5}, 0, 2});
        WHEN("each of its keys is pressed")
        {
            pressKey(control, step);
            THEN("both parameters are set, and its light alone is on")
            {
                CHECK(bench.value(Target::patch, keyMode) == value);
                CHECK(bench.value(Target::patch, keyModeExtension) == extension);
                const auto& keys = dynamic_cast<const StepSelector&>(control.component()).keys();
                for (std::size_t key = 0; key < keys.size(); ++key)
                    CHECK(keys[key]->isLit() == (key == step));
            }
        }
    }
}

SCENARIO("The bend range is one control for two parameters", "[RQ-GUI-007][RQ-PAT-003]")
{
    GIVEN("a bend range of 7 chosen in the window")
    {
        const WindowBench bench;
        const auto& control = bench.control(Target::patch, bendRange);
        constexpr std::size_t seven = 3;
        constexpr std::size_t twelve = 4;
        constexpr int sevenValue = 0x60;
        pressKey(control, seven);
        CHECK(shownBy(control) == static_cast<int>(seven));
        CHECK(bench.value(Target::patch, bendRange) == sevenValue);
        CHECK(bench.value(Target::patch, bendRangeExtension) == 0);
        WHEN("12 is pressed")
        {
            pressKey(control, twelve);
            THEN("its light is on, and only the second parameter changes")
            {
                CHECK(shownBy(control) == static_cast<int>(twelve));
                CHECK(bench.value(Target::patch, bendRange) == sevenValue);
                CHECK(bench.value(Target::patch, bendRangeExtension) == 1);
            }
        }
    }
}

SCENARIO("A Patch without its last two values shows what the others give", "[RQ-GUI-007][RQ-SYX-004][RQ-MID-007]")
{
    GIVEN("a Patch in T-Voice mode received")
    {
        WindowBench bench;
        const auto& control = bench.control(Target::patch, keyMode);
        constexpr int tVoice = 5;
        constexpr int tVoiceExtension = 2;
        constexpr int split = 1;
        REQUIRE(bench.ports.receive(WindowBench::input.identifier, patchMessage(patchSize, 0, tVoiceExtension)));
        WHEN("nothing else comes")
        {
            WindowBench::runPending();
            THEN("T-Voice is shown")
            {
                CHECK(shownBy(control) == tVoice);
            }
        }
        WHEN("an old Patch in Split mode is received")
        {
            bench.receive(patchMessage(oldPatchSize, split, 0));
            THEN("Split is shown, and the extension is unknown")
            {
                CHECK_FALSE(bench.value(Target::patch, keyModeExtension).has_value());
                CHECK(shownBy(control) == split);
            }
        }
    }
}

SCENARIO("Each control of the Patch changes its own parameter", "[RQ-GUI-007][RQ-PAT-001][RQ-GUI-003]")
{
    GIVEN("the 29 controls")
    {
        const WindowBench bench;
        const auto& controls = bench.canvas().patch().controls();
        REQUIRE(controls.size() == patchControls);
        WHEN("each one that holds a single parameter is moved")
        {
            THEN("this parameter alone changes, with a value of its description, which the control shows")
            {
                for (const auto& control : controls)
                {
                    const auto& parameter = control->parameter();
                    if (parameter.id == keyMode || parameter.id == bendRange)
                        continue;
                    INFO(parameter.id);
                    auto expected = bench.values();
                    int position = 0;
                    if (auto* slider = dynamic_cast<ValueSlider*>(&control->component()))
                    {
                        const auto top = juce::roundToInt(slider->getMaximum());
                        position = shownBy(*control) == top ? juce::roundToInt(slider->getMinimum()) : top;
                        moveTo(*control, position);
                    }
                    else
                    {
                        const int last = static_cast<int>(parameter.steps.size()) - 1;
                        position = shownBy(*control) == last ? 0 : last;
                        pressKey(*control, last == 1 ? 0 : static_cast<std::size_t>(position));
                    }
                    const auto value = bench.value(Target::patch, parameter.id);
                    REQUIRE(value.has_value());
                    CHECK(value != expected[{Target::patch, parameter.id}]);
                    expected[{Target::patch, parameter.id}] = value;
                    CHECK(bench.values() == expected);
                    CHECK(shownBy(*control) == position);
                }
            }
        }
    }
}

SCENARIO("The chromatic shift goes up with its slider", "[RQ-GUI-003][RQ-PRM-004]")
{
    GIVEN("the slider of the shift of A, at zero in its middle")
    {
        const WindowBench bench;
        const auto& control = bench.control(Target::patch, shift);
        const auto& slider = dynamic_cast<const ValueSlider&>(control.component());
        CHECK(slider.getMinimum() + slider.getMaximum() == 2 * shownBy(control));
        WHEN("it is moved")
        {
            // Raw values of -24, -1, 0, +1 and +24 (FACT-VEC-227)
            const auto [position, raw] = GENERATE(std::pair{0, 104}, std::pair{23, 127}, std::pair{25, 1}, std::pair{48, 24});
            moveTo(control, position);
            THEN("the session has the value of the step at this place")
            {
                CHECK(bench.value(Target::patch, shift) == raw);
                CHECK(shownBy(control) == position);
            }
        }
    }
}

SCENARIO("The Patch is unavailable with NRPN", "[RQ-GUI-013][RQ-MID-004][RQ-DSN-005]")
{
    GIVEN("a changed Patch, then NRPN chosen")
    {
        WindowBench bench;
        auto& area = bench.canvas().patch();
        constexpr int time = 64;
        moveTo(bench.control(Target::patch, portamentoTime), time);
        CHECK(area.reason().isEmpty());
        CHECK(count(area, design::lightOn) > 0);
        const auto earlier = bench.values();

        bench.relay->chooseTransport(Transport::nrpn);
        THEN("no control can be used, no light is on, no key has its accent, and the reason is written")
        {
            for (const auto& control : area.controls())
                CHECK_FALSE(control->component().isEnabled());
            CHECK(area.reason() == "NOT AVAILABLE WITH NRPN");
            CHECK(count(area, design::lightOn) == 0);
            CHECK(count(area, design::accentFunction) == 0);
            CHECK(count(area, design::accentToneA) == 0);
            CHECK(count(area, design::accentToneB) == 0);
            CHECK(count(area, design::textDisabled) > 0);
        }
        THEN("the controls of the Tones can still be used")
        {
            for (const auto& control : bench.canvas().column(Target::toneA).controls())
                CHECK(control->component().isEnabled());
        }
        WHEN("SysEx is chosen again")
        {
            bench.relay->chooseTransport(Transport::sysEx);
            THEN("the controls can be used, with their values")
            {
                for (const auto& control : area.controls())
                    CHECK(control->component().isEnabled());
                CHECK(area.reason().isEmpty());
                CHECK(bench.values() == earlier);
                CHECK(shownBy(bench.control(Target::patch, portamentoTime)) == time);
            }
        }
        WHEN("the window is opened again")
        {
            bench.window.reset();
            bench.window = std::make_unique<EditorWindow>(bench.processor, *bench.relay);
            THEN("the area is still unavailable")
            {
                CHECK_FALSE(bench.canvas().patch().reason().isEmpty());
            }
        }
    }
}

SCENARIO("Each part of the Patch has the colour of its Tone", "[RQ-DSN-006][RQ-GUI-007]")
{
    GIVEN("the area of the Patch")
    {
        const WindowBench bench;
        auto& area = bench.canvas().patch();
        const auto sections = patchSections(bench.relay->descriptions());
        constexpr float scale = 2;
        const auto image = area.createComponentSnapshot(area.getLocalBounds(), true, scale);
        // Pixels of a colour in the width of a section, from a height of the canvas to another one
        const auto countIn = [&](const SectionPlace& section, int top, int bottom, design::Colour colour)
        {
            const auto place = (juce::Rectangle<int>{section.titleLine.x, top, section.titleLine.width, bottom - top}
                                - area.getPosition())
                                   .toFloat()
                               * scale;
            const auto inside = place.toNearestInt().getIntersection(image.getBounds());
            int found = 0;
            for (int y = inside.getY(); y < inside.getBottom(); ++y)
                for (int x = inside.getX(); x < inside.getRight(); ++x)
                    found += image.getPixelAt(x, y) == toJuce(colour) ? 1 : 0;
            return found;
        };
        THEN("the title and the keys of a part use the accent of its Tone, and no other section uses one")
        {
            for (const auto& section : sections)
            {
                INFO(section.title);
                const int keysTop = section.controls.front().area.y;
                const int titleTop = area.getY();
                for (const auto& [part, accent] : {std::pair{"UPPER [A]", design::accentToneA}, {"LOWER [B]", design::accentToneB}})
                {
                    CHECK((countIn(section, titleTop, keysTop, accent) > 0) == (section.title == part));
                    CHECK((countIn(section, keysTop, area.getBottom(), accent) > 0) == (section.title == part));
                }
            }
        }
        THEN("the titles of the parts alone hold nothing in the colour of the other titles")
        {
            for (const auto& section : sections)
            {
                INFO(section.title);
                const bool isPart = section.title.ends_with("]");
                CHECK((countIn(section, area.getY(), section.controls.front().area.y, design::sectionTitle) == 0) == isPart);
            }
        }
    }
}
