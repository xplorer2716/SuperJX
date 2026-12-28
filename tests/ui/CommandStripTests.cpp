// SPDX-License-Identifier: AGPL-3.0-or-later
#include "WindowBench.hpp"
#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/CopyMenu.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <string>
#include <tuple>

namespace design = superjx::design;
using namespace superjx;
using namespace superjx::tests;
using namespace superjx::plugin::ui;
using editor::Target;
using editor::Transport;

namespace
{

constexpr auto resonance = "tone.vcf.resonance";
constexpr int movedValue = 80;

/// Texts of the items of a menu, and action of one of them (RQ-GUI-006).
struct MenuContent
{
    juce::StringArray texts;
    std::vector<std::function<void()>> actions;

    explicit MenuContent(const juce::PopupMenu& menu)
    {
        juce::PopupMenu::MenuItemIterator iterator(menu);
        while (iterator.next())
        {
            texts.add(iterator.getItem().text);
            actions.push_back(iterator.getItem().action);
        }
    }
};

/// Gives different values and names to both Tones (RQ-TON-002).
void makeTonesDifferent(const WindowBench& bench)
{
    auto& session = bench.relay->session();
    REQUIRE(session.setName(Target::toneA, "SOFT BRASS"));
    REQUIRE(session.setName(Target::toneB, "WARM PAD"));
    moveTo(bench.control(Target::toneA, resonance), movedValue);
}

} // namespace

SCENARIO("The link key links both Tones", "[RQ-GUI-005][RQ-TON-003]")
{
    GIVEN("two different Tones without link")
    {
        const WindowBench bench;
        makeTonesDifferent(bench);
        auto& key = bench.canvas().commands().linkKey();
        CHECK_FALSE(key.isLit());
        const auto earlier = bench.values();
        WHEN("the key is pressed")
        {
            key.onClick();
            THEN("its light is on, and no value changes")
            {
                CHECK(key.isLit());
                CHECK(bench.values() == earlier);
            }
            AND_WHEN("the resonance of A is moved")
            {
                moveTo(bench.control(Target::toneA, resonance), movedValue + 1);
                THEN("that of B moves with it")
                {
                    CHECK(shownBy(bench.control(Target::toneB, resonance)) == movedValue + 1);
                    CHECK(bench.value(Target::toneB, resonance) == movedValue + 1);
                }
            }
            AND_WHEN("it is pressed again, and the resonance of A is moved")
            {
                key.onClick();
                moveTo(bench.control(Target::toneA, resonance), movedValue + 1);
                THEN("the light is off, and that of B stays")
                {
                    CHECK_FALSE(key.isLit());
                    CHECK(bench.value(Target::toneB, resonance) == earlier.at({Target::toneB, resonance}));
                }
            }
        }
    }
    GIVEN("a link on, and the window closed then opened")
    {
        WindowBench bench;
        bench.canvas().commands().linkKey().onClick();
        bench.window.reset();
        bench.window = std::make_unique<EditorWindow>(bench.processor, *bench.relay);
        THEN("the light is still on")
        {
            CHECK(bench.canvas().commands().linkKey().isLit());
        }
    }
}

SCENARIO("A copy key shows its direction", "[RQ-GUI-006]")
{
    GIVEN("the copy keys")
    {
        const WindowBench bench;
        auto& strip = bench.canvas().commands();
        // Columns of the red pixels of the arrow, in the middle of a key, and the highest of each: the base of a triangle
        const auto baseIsLeft = [&strip](Target source)
        {
            constexpr float scale = 4;
            auto& key = strip.copyKey(source);
            const auto image = key.createComponentSnapshot(key.getLocalBounds(), true, scale);
            const int middle = image.getWidth() / 2;
            const int reach = static_cast<int>(design::spaceDefault * scale) / 2 - 1;
            const auto heightOf = [&image](int x)
            {
                int found = 0;
                for (int y = 0; y < image.getHeight(); ++y)
                    found += image.getPixelAt(x, y) == toJuce(design::accentTransfer) ? 1 : 0;
                return found;
            };
            return heightOf(middle - reach) > heightOf(middle + reach);
        };
        THEN("B is on the left of both, and the arrow of the copy of A alone points left")
        {
            CHECK(baseIsLeft(Target::toneB));
            CHECK_FALSE(baseIsLeft(Target::toneA));
        }
    }
}

SCENARIO("The caption of the link has the colour of the copy keys", "[RQ-GUI-005][RQ-DSN-003]")
{
    GIVEN("the link key")
    {
        const WindowBench bench;
        auto& key = bench.canvas().commands().linkKey();
        THEN("its caption uses the accent of the transfers")
        {
            constexpr float scale = 2;
            const auto image = key.createComponentSnapshot(key.getLocalBounds(), true, scale);
            int found = 0;
            for (int y = 0; y < image.getHeight(); ++y)
                for (int x = 0; x < image.getWidth(); ++x)
                    found += image.getPixelAt(x, y) == toJuce(design::accentTransfer) ? 1 : 0;
            CHECK(found > 0);
        }
    }
}

SCENARIO("A copy is confirmed first", "[RQ-GUI-006][RQ-TON-002][RQ-GUI-015][DEC-GUI-005]")
{
    GIVEN("two different Tones")
    {
        WindowBench bench;
        makeTonesDifferent(bench);
        const auto earlier = bench.values();
        const auto [source, destination, question] =
            GENERATE(std::tuple{Target::toneA, Target::toneB, "REPLACE TONE B WITH TONE A?"},
                     std::tuple{Target::toneB, Target::toneA, "REPLACE TONE A WITH TONE B?"});
        const MenuContent menu(copyMenu(*bench.relay, source));
        THEN("the question names the Tone that is replaced, before two answers")
        {
            CHECK(menu.texts.size() == 3);
            CHECK(menu.texts[0] == question);
        }
        WHEN("the user accepts")
        {
            menu.actions[1]();
            THEN("the column of the other Tone shows the values and the name of the first one")
            {
                for (const auto& control : bench.canvas().controls(source))
                    CHECK(shownBy(bench.control(destination, control->parameter().id)) == shownBy(*control));
                CHECK(bench.canvas().column(destination).nameDisplay().line(0) ==
                      bench.canvas().column(source).nameDisplay().line(0));
            }
        }
        WHEN("the user refuses")
        {
            menu.actions[2]();
            THEN("no value changes")
            {
                CHECK(bench.values() == earlier);
            }
        }
        WHEN("the key is pressed")
        {
            const int children = bench.canvas().getNumChildComponents();
            bench.canvas().commands().copyKey(source).onClick();
            THEN("the question is shown in the window, and nothing changes until the answer")
            {
                CHECK(bench.canvas().getNumChildComponents() == children + 1);
                CHECK(bench.values() == earlier);
            }
            AND_WHEN("the window is closed while the question is shown")
            {
                bench.window.reset();
                WindowBench::runPending();
                THEN("no copy is made")
                {
                    CHECK(bench.values() == earlier);
                }
            }
        }
    }
}

SCENARIO("The copies are unavailable with NRPN", "[RQ-GUI-013][RQ-MID-004]")
{
    GIVEN("the strip of commands")
    {
        const WindowBench bench;
        auto& strip = bench.canvas().commands();
        const auto pixelsOf = [](juce::Component& component, design::Colour colour)
        {
            constexpr float scale = 2;
            const auto image = component.createComponentSnapshot(component.getLocalBounds(), true, scale);
            int found = 0;
            for (int y = 0; y < image.getHeight(); ++y)
                for (int x = 0; x < image.getWidth(); ++x)
                    found += image.getPixelAt(x, y) == toJuce(colour) ? 1 : 0;
            return found;
        };
        const auto shownPixels = [&strip, &pixelsOf](design::Colour colour) { return pixelsOf(strip, colour); };
        // Painted pixels between the lower copy key and the title LINK, where no text is (RQ-GUI-013)
        const auto pixelsBelowCopies = [&strip]
        {
            const auto image = strip.createComponentSnapshot(strip.getLocalBounds(), true, 1);
            const int from = strip.copyKey(Target::toneB).getBottom();
            const int to = static_cast<int>(design::layoutLinkOffset - design::typeLabel);
            int found = 0;
            for (int y = from; y < to; ++y)
                for (int x = 0; x < image.getWidth(); ++x)
                    found += image.getPixelAt(x, y).isTransparent() ? 0 : 1;
            return found;
        };
        CHECK(shownPixels(design::accentTransfer) > 0);
        CHECK(shownPixels(design::textDisabled) == 0);
        WHEN("NRPN is chosen")
        {
            bench.relay->chooseTransport(Transport::nrpn);
            THEN("the copy keys alone cannot be used, with their title in grey and no written reason")
            {
                CHECK_FALSE(strip.copyKey(Target::toneA).isEnabled());
                CHECK_FALSE(strip.copyKey(Target::toneB).isEnabled());
                CHECK(strip.linkKey().isEnabled());
                CHECK(pixelsOf(strip.copyKey(Target::toneA), design::accentTransfer) == 0);
                CHECK(pixelsOf(strip.copyKey(Target::toneB), design::accentTransfer) == 0);
                CHECK(shownPixels(design::textDisabled) > 0);
                CHECK(pixelsBelowCopies() == 0);
            }
            AND_WHEN("SysEx is chosen again")
            {
                bench.relay->chooseTransport(Transport::sysEx);
                THEN("they can be used")
                {
                    CHECK(strip.copyKey(Target::toneA).isEnabled());
                    CHECK(shownPixels(design::textDisabled) == 0);
                }
            }
        }
    }
}
