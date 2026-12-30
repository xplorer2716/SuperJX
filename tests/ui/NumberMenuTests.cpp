// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PendingMessages.hpp"
#include "WindowBench.hpp"
#include "design/Tokens.hpp"
#include "editor/SoundMessages.hpp"
#include "plugin/MidiSettings.hpp"
#include "plugin/ProjectState.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/ConnectionMenu.hpp"
#include "plugin/ui/NumberMenu.hpp"
#include "plugin/ui/SoundText.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <chrono>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

using namespace superjx;
using namespace superjx::plugin;
using namespace superjx::plugin::ui;
using namespace superjx::tests;
using editor::Target;
using editor::Transport;

namespace
{

constexpr auto confirmation = "Confirm the loss of edits";
constexpr int soundValue = 5;
constexpr int editedValue = 64;
constexpr int otherNumber = 20;
constexpr std::chrono::seconds sendingLimit{5};

using Messages = std::vector<midi::Bytes>;

/// Every item of a menu, those of its submenus included (RQ-SYC-002).
std::vector<juce::PopupMenu::Item> itemsOf(const juce::PopupMenu& menu)
{
    std::vector<juce::PopupMenu::Item> items;
    juce::PopupMenu::MenuItemIterator iterator(menu, true);
    while (iterator.next())
        items.push_back(iterator.getItem());
    return items;
}

/// Item of a menu that has a text; a failure without it (RQ-SYC-002).
juce::PopupMenu::Item itemNamed(const juce::PopupMenu& menu, const juce::String& text)
{
    for (const auto& item : itemsOf(menu))
        if (item.text == text && item.subMenu == nullptr)
            return item;
    throw std::logic_error(("no item " + juce::String(text)).toStdString());
}

/// Items that choose a number: neither a submenu nor another line (RQ-SYC-002).
std::vector<juce::PopupMenu::Item> numbersOf(const juce::PopupMenu& menu)
{
    std::vector<juce::PopupMenu::Item> numbers;
    juce::PopupMenu::MenuItemIterator iterator(menu, false);
    while (iterator.next())
        if (const auto& item = iterator.getItem(); item.subMenu != nullptr)
            for (const auto& each : itemsOf(*item.subMenu))
                numbers.push_back(each);
    return numbers;
}

/// Window whose sound was sent by the JX-10: Patch A1, Tone A 11, Tone B 10 (FACT-HWT-005).
struct NumberBench : WindowBench
{
    // RQ-SYC-004
    NumberBench()
    {
        for (const auto& [target, number] : {std::pair{Target::patch, 0}, {Target::toneA, 10}, {Target::toneB, 9}})
        {
            REQUIRE(ports.receive(input.identifier, pgr(target, number)));
            REQUIRE(ports.receive(input.identifier, apr(target, soundValue)));
        }
        relay->session().dispatch();
    }

    /// Display that has the number of a target (RQ-SYC-001).
    [[nodiscard]] SegmentDisplay& display(Target target) const
    {
        return target == Target::patch ? canvas().mainDisplay() : canvas().column(target).nameDisplay();
    }

    /// The three numbers shown: Patch, Tone A, Tone B (RQ-SYC-001).
    [[nodiscard]] std::vector<juce::String> numbers() const
    {
        return {display(Target::patch).number(), display(Target::toneA).number(), display(Target::toneB).number()};
    }

    /// Edits a value of a Tone in the session (RQ-SYC-005).
    void edit(Target tone) const { REQUIRE(relay->session().change({tone, resonanceA.number}, editedValue, editor::Origin::user)); }
};

using Texts = std::vector<juce::String>;

/// Click of the pointer at a place of a component (RQ-SYC-002).
void click(juce::Component& component, juce::Point<float> place, bool isDouble = false)
{
    const auto now = juce::Time::getCurrentTime();
    const juce::MouseEvent event(juce::Desktop::getInstance().getMainMouseSource(), place, juce::ModifierKeys::leftButtonModifier,
                                 juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation,
                                 juce::MouseInputSource::defaultRotation, juce::MouseInputSource::defaultTiltX,
                                 juce::MouseInputSource::defaultTiltY, &component, &component, now, place, now, isDouble ? 2 : 1, false);
    if (isDouble)
        component.mouseDoubleClick(event);
    else
        component.mouseUp(event);
}

} // namespace

SCENARIO("A number is written as the JX-10 shows it", "[RQ-SYC-001]")
{
    GIVEN("numbers counted from 0")
    {
        const auto [target, number, text] = GENERATE(
            std::tuple{Target::patch, std::optional{0}, "A1"}, std::tuple{Target::patch, std::optional{2}, "A3"},
            std::tuple{Target::patch, std::optional{12}, "B5"}, std::tuple{Target::patch, std::optional{63}, "H8"},
            std::tuple{Target::patch, std::optional{64}, "--"}, std::tuple{Target::patch, std::optional<int>{}, "--"},
            std::tuple{Target::toneA, std::optional{0}, "1"}, std::tuple{Target::toneB, std::optional{99}, "100"},
            std::tuple{Target::toneB, std::optional{100}, "--"}, std::tuple{Target::toneA, std::optional<int>{}, "--"});
        THEN("the text is that of the panel")
        {
            CHECK(numberText(target, number) == text);
        }
    }
}

SCENARIO("The numbers are at the right of the names", "[RQ-SYC-001][RQ-GUI-008]")
{
    GIVEN("a window just opened")
    {
        const WindowBench bench;
        THEN("no number is known, and the names stay")
        {
            CHECK(bench.canvas().mainDisplay().number() == "--");
            CHECK(bench.canvas().column(Target::toneA).nameDisplay().number() == "--");
            CHECK(bench.canvas().column(Target::toneB).nameDisplay().number() == "--");
            CHECK(bench.canvas().mainDisplay().shownLine(0) == "INIT PATCH                    --");
            CHECK(bench.canvas().column(Target::toneA).nameDisplay().shownLine(0) == "INIT TONE   --");
        }
    }
    GIVEN("a Patch received, with names of the greatest length")
    {
        NumberBench bench;
        CHECK(bench.numbers() == Texts{"A1", "11", "10"});
        REQUIRE(bench.relay->session().setName(Target::patch, "STEREO POLYSYNTH 2"));
        REQUIRE(bench.relay->session().setName(Target::toneA, "SOFT BRASS"));
        THEN("names and numbers are whole")
        {
            CHECK(bench.display(Target::patch).shownLine(0) == "STEREO POLYSYNTH 2            A1");
            CHECK(bench.display(Target::toneA).shownLine(0) == "SOFT BRASS  11");
        }
        WHEN("a name is typed")
        {
            auto& display = bench.display(Target::patch);
            click(display, {display.getWidth() / 3.0F, display.getHeight() / 4.0F}, true);
            REQUIRE(display.entry().has_value());
            display.keyPressed(juce::KeyPress(juce::KeyPress::backspaceKey));
            THEN("the number stays at its place")
            {
                CHECK(display.shownLine(0) == "STEREO POLYSYNTH              A1");
            }
        }
        WHEN("a project is loaded")
        {
            REQUIRE(bench.relay->loadProject(bench.relay->projectText()));
            THEN("no number is known")
            {
                CHECK(bench.numbers() == Texts{"--", "--", "--"});
            }
        }
    }
}

SCENARIO("A sound that is replaced closes the entry of its name", "[RQ-GUI-011][RQ-GUI-008][RQ-SYC-004]")
{
    GIVEN("a name typed on its display")
    {
        NumberBench bench;
        const auto target = GENERATE(Target::toneA, Target::toneB, Target::patch);
        auto& display = bench.display(target);
        click(display, {display.getWidth() / 3.0F, display.getHeight() / 4.0F}, true);
        REQUIRE(display.entry().has_value());
        display.keyPressed(juce::KeyPress('X', {}, 'X'));
        REQUIRE(display.shownLine(0).startsWith("X"));
        const auto receivePatch = [&bench]
        {
            for (const auto each : {Target::patch, Target::toneA, Target::toneB})
            {
                REQUIRE(bench.ports.receive(WindowBench::input.identifier, pgr(each, otherNumber)));
                REQUIRE(bench.ports.receive(WindowBench::input.identifier, apr(each, 'Z')));
            }
            bench.relay->session().dispatch();
        };
        WHEN("another Patch is received before the Enter key")
        {
            receivePatch();
            THEN("the entry is given up, the name received is shown and nothing typed is sent")
            {
                CHECK_FALSE(display.entry().has_value());
                CHECK(display.shownLine(0).startsWith("ZZZZZZZZZZ"));
                CHECK(bench.ports.sent(WindowBench::output.identifier).empty());
            }
        }
        WHEN("a project is loaded")
        {
            REQUIRE(bench.relay->loadProject(bench.relay->projectText()));
            THEN("the entry is given up")
            {
                CHECK_FALSE(display.entry().has_value());
            }
        }
    }
}

SCENARIO("A click on a number opens its list", "[RQ-SYC-002][RQ-SYC-003][RQ-DSN-012]")
{
    GIVEN("the display of each number")
    {
        const NumberBench bench;
        const auto target = GENERATE(Target::patch, Target::toneA, Target::toneB);
        auto& display = bench.display(target);
        const auto area = display.numberArea().toFloat();
        const int children = bench.canvas().getNumChildComponents();
        THEN("the area of the number is large enough for the pointer")
        {
            CHECK(area.getWidth() >= design::sizeTargetMinimum);
            CHECK(area.getHeight() >= design::sizeTargetMinimum);
        }
        WHEN("it is clicked")
        {
            click(display, area.getCentre());
            THEN("a menu is shown in the window")
            {
                CHECK(bench.canvas().getNumChildComponents() == children + 1);
            }
        }
        WHEN("it is clicked twice")
        {
            click(display, area.getCentre(), true);
            THEN("no name is typed")
            {
                CHECK_FALSE(display.entry().has_value());
            }
        }
        WHEN("the name is clicked")
        {
            click(display, {area.getX() / 2, area.getCentreY()});
            THEN("no menu is shown")
            {
                CHECK(bench.canvas().getNumChildComponents() == children);
            }
        }
        WHEN("NRPN is chosen, and the number is clicked")
        {
            bench.relay->chooseTransport(Transport::nrpn);
            click(display, area.getCentre());
            THEN("the list of the Patches alone opens")
            {
                CHECK(bench.canvas().getNumChildComponents() == children + (target == Target::patch ? 1 : 0));
            }
        }
    }
}

SCENARIO("A list gives every number, and ticks the present one", "[RQ-SYC-002][RQ-SYC-003][RQ-GUI-015]")
{
    GIVEN("a known sound")
    {
        const NumberBench bench;
        const auto [target, count, first, last, present] =
            GENERATE(std::tuple{Target::patch, std::size_t{64}, "A1", "H8", "A1"}, std::tuple{Target::toneA, std::size_t{100}, "1", "100", "11"},
                     std::tuple{Target::toneB, std::size_t{100}, "1", "100", "10"});
        const auto numbers = numbersOf(numberMenu(*bench.relay, target, [](int) {}));
        THEN("they are in their order")
        {
            REQUIRE(numbers.size() == count);
            CHECK(numbers.front().text == first);
            CHECK(numbers.back().text == last);
            for (const auto& item : numbers)
            {
                CHECK(item.isEnabled);
                CHECK(item.isTicked == (item.text == present));
            }
        }
    }
    GIVEN("no open output")
    {
        const NumberBench bench;
        bench.relay->closePort(editor::PortDirection::output);
        const auto target = GENERATE(Target::patch, Target::toneA);
        const auto menu = numberMenu(*bench.relay, target, [](int) {});
        THEN("no number can be chosen, and a line gives the reason")
        {
            for (const auto& item : numbersOf(menu))
                CHECK_FALSE(item.isEnabled);
            CHECK_FALSE(itemNamed(menu, "It needs an open MIDI output").isEnabled);
        }
    }
}

SCENARIO("The title of a list names its sound, without capitals", "[RQ-GUI-015][RQ-SYC-002][RQ-SYC-003]")
{
    GIVEN("the lists of the Patch and of both Tones")
    {
        const NumberBench bench;
        const auto [target, title] =
            GENERATE(std::tuple{Target::patch, "Patch"}, std::tuple{Target::toneA, "Tone A"}, std::tuple{Target::toneB, "Tone B"});
        THEN("the title is that of the sound")
        {
            CHECK(itemNamed(numberMenu(*bench.relay, target, [](int) {}), title).isSectionHeader);
        }
    }
}

SCENARIO("A choice without an edit is applied at once", "[RQ-SYC-002][RQ-SYC-003][RQ-SYC-005]")
{
    GIVEN("a known sound")
    {
        const NumberBench bench;
        std::optional<int> asked;
        const auto ask = [&asked](int number) { asked = number; };
        WHEN("a Patch is chosen")
        {
            itemNamed(numberMenu(*bench.relay, Target::patch, ask), "A3").action();
            THEN("it is loaded without a question")
            {
                CHECK_FALSE(asked.has_value());
                CHECK(bench.numbers() == Texts{"A3", "--", "--"});
            }
        }
        WHEN("Tone B is edited, and a Tone is chosen for A")
        {
            bench.edit(Target::toneB);
            itemNamed(numberMenu(*bench.relay, Target::toneA, ask), "18").action();
            THEN("it is loaded without a question")
            {
                CHECK_FALSE(asked.has_value());
                CHECK(bench.numbers() == Texts{"A1", "18", "10"});
            }
        }
    }
}

SCENARIO("A choice that would lose an edit is confirmed first", "[RQ-SYC-005][RQ-SYC-006][DEC-SYC-004]")
{
    GIVEN("an edit of Tone B")
    {
        const NumberBench bench;
        bench.edit(Target::toneB);
        const auto earlier = bench.values();
        const auto [target, chosen, number, question, answer] =
            GENERATE(std::tuple{Target::patch, "A3", 2, "Lose the edits of the sound?", "Load Patch A3"},
                     std::tuple{Target::toneB, "18", 17, "Lose the edits of Tone B?", "Load Tone 18"});
        std::optional<int> asked;
        const auto ask = [&asked](int each) { asked = each; };
        WHEN("a number is chosen")
        {
            itemNamed(numberMenu(*bench.relay, target, ask), chosen).action();
            THEN("the question is asked, and nothing changes")
            {
                CHECK(asked == number);
                CHECK(bench.numbers() == Texts{"A1", "11", "10"});
                CHECK(bench.values() == earlier);
            }
        }
        WHEN("the user refuses")
        {
            const auto menu = lossMenu(*bench.relay, target, number);
            CHECK(itemNamed(menu, question).isSectionHeader);
            itemNamed(menu, "Cancel").action();
            THEN("nothing changes")
            {
                CHECK(bench.numbers() == Texts{"A1", "11", "10"});
                CHECK(bench.values() == earlier);
            }
        }
        WHEN("the user accepts")
        {
            itemNamed(lossMenu(*bench.relay, target, number), answer).action();
            THEN("the number is that of the choice")
            {
                CHECK(bench.display(target).number() == chosen);
            }
        }
        WHEN("the confirmation is turned off, then a number is chosen")
        {
            const auto entry = itemNamed(numberMenu(*bench.relay, target, ask), confirmation);
            CHECK(entry.isTicked);
            entry.action();
            CHECK_FALSE(itemNamed(numberMenu(*bench.relay, target, ask), confirmation).isTicked);
            itemNamed(numberMenu(*bench.relay, target, ask), chosen).action();
            THEN("it is applied without a question")
            {
                CHECK_FALSE(asked.has_value());
                CHECK(bench.display(target).number() == chosen);
            }
        }
    }
}

SCENARIO("A number picked in the list opens the question", "[RQ-SYC-005][DEC-SYC-004]")
{
    GIVEN("an edit, and the list of the Patches open")
    {
        NumberBench bench;
        bench.edit(Target::toneB);
        const auto last = [&] { return bench.canvas().getChildComponent(bench.canvas().getNumChildComponents() - 1); };
        const int children = bench.canvas().getNumChildComponents();
        auto& display = bench.display(Target::patch);
        click(display, display.numberArea().toFloat().getCentre());
        REQUIRE(bench.canvas().getNumChildComponents() == children + 1);
        // The second Patch of the first bank
        const auto press = [](juce::Component* menu, int key) { menu->keyPressed(juce::KeyPress(key)); };
        auto* const list = last();
        press(list, juce::KeyPress::downKey);
        press(list, juce::KeyPress::rightKey);
        auto* const bank = last();
        REQUIRE(bank != list);
        press(bank, juce::KeyPress::downKey);
        press(bank, juce::KeyPress::returnKey);
        WHEN("the choice is applied")
        {
            WindowBench::runPending();
            THEN("the question is shown, and nothing changes")
            {
                CHECK(bench.canvas().getNumChildComponents() == children + 1);
                CHECK(bench.numbers() == Texts{"A1", "11", "10"});
            }
        }
        WHEN("the window closes before")
        {
            bench.window.reset();
            WindowBench::runPending();
            THEN("nothing changes")
            {
                CHECK(bench.relay->session().program(Target::patch) == 0);
            }
        }
    }
}

SCENARIO("Two keys go through the Patches", "[RQ-SYC-008][RQ-SYC-002][RQ-SYC-004]")
{
    GIVEN("the Patch A1 of the JX-10")
    {
        NumberBench bench;
        auto& up = bench.canvas().commands().stepKey(StepWay::up);
        auto& down = bench.canvas().commands().stepKey(StepWay::down);
        const auto press = [](KeyButton& key)
        {
            REQUIRE(key.onClick);
            REQUIRE(key.isEnabled());
            key.onClick();
        };
        const auto shown = [&bench] { return bench.display(Target::patch).number(); };
        const auto sent = [&bench](std::size_t count)
        {
            REQUIRE(bench.ports.waitUntilSent(WindowBench::output.identifier, count, sendingLimit));
            return bench.ports.sent(WindowBench::output.identifier);
        };
        THEN("the first Patch has a next one only")
        {
            CHECK(up.isEnabled());
            CHECK_FALSE(down.isEnabled());
        }
        WHEN("UP is pressed three times before any answer")
        {
            for (int count = 0; count < 3; ++count)
                press(up);
            THEN("the display holds A4, and DOWN can be pressed")
            {
                CHECK(shown() == "A4");
                CHECK(down.isEnabled());
            }
        }
        WHEN("the JX-10 is on A8, and UP then DOWN are pressed")
        {
            bench.receive(pgr(Target::patch, 7));
            press(up);
            const auto after = shown();
            const auto first = sent(1);
            press(down);
            THEN("the next bank is loaded, then A8 again")
            {
                CHECK(after == "B1");
                CHECK(first == Messages{{0xC0, 8}});
                CHECK(shown() == "A8");
                CHECK(sent(2) == Messages{{0xC0, 8}, {0xC0, 7}});
            }
        }
        WHEN("the JX-10 is on H8")
        {
            bench.receive(pgr(Target::patch, 63));
            THEN("the last Patch has a previous one only")
            {
                CHECK_FALSE(up.isEnabled());
                CHECK(down.isEnabled());
            }
        }
        WHEN("NRPN is chosen")
        {
            bench.relay->chooseTransport(Transport::nrpn);
            THEN("the steps stay available")
            {
                CHECK(up.isEnabled());
            }
        }
        WHEN("the output is closed")
        {
            bench.relay->closePort(editor::PortDirection::output);
            THEN("no step is available")
            {
                CHECK_FALSE(up.isEnabled());
                CHECK_FALSE(down.isEnabled());
            }
        }
        WHEN("a Tone is edited, and UP is pressed")
        {
            bench.edit(Target::toneB);
            const int children = bench.canvas().getNumChildComponents();
            press(up);
            THEN("the question is shown, and nothing changes")
            {
                CHECK(bench.canvas().getNumChildComponents() == children + 1);
                CHECK(shown() == "A1");
            }
        }
        WHEN("a Tone is edited, the confirmation is off, and UP is pressed")
        {
            bench.edit(Target::toneB);
            bench.relay->chooseLossConfirmation(false);
            press(up);
            THEN("the next Patch is loaded at once")
            {
                CHECK(shown() == "A2");
            }
        }
    }
    GIVEN("a Patch whose number is not known")
    {
        const WindowBench bench;
        const auto way = GENERATE(StepWay::up, StepWay::down);
        auto& key = bench.canvas().commands().stepKey(way);
        REQUIRE(bench.canvas().mainDisplay().number() == "--");
        WHEN("a key is pressed")
        {
            REQUIRE(key.isEnabled());
            REQUIRE(key.onClick);
            key.onClick();
            THEN("A1 is loaded")
            {
                CHECK(bench.canvas().mainDisplay().number() == "A1");
                REQUIRE(bench.ports.waitUntilSent(WindowBench::output.identifier, 1, sendingLimit));
                CHECK(bench.ports.sent(WindowBench::output.identifier) == Messages{{0xC0, 0}});
            }
        }
    }
}

SCENARIO("The keys of the steps look like those of the copies", "[RQ-SYC-008][RQ-DSN-012]")
{
    GIVEN("the strip of commands")
    {
        WindowBench bench;
        auto& strip = bench.canvas().commands();
        const auto up = strip.stepKey(StepWay::up).getBounds();
        const auto down = strip.stepKey(StepWay::down).getBounds();
        const auto copy = strip.copyKey(Target::toneA).getBounds();
        THEN("they are side by side in the strip, DOWN on the left, above the copies and as high as them")
        {
            CHECK(down.getY() == up.getY());
            CHECK(down.getRight() < up.getX());
            CHECK(down.getX() == strip.getWidth() - up.getRight());
            CHECK(strip.getLocalBounds().contains(down.getUnion(up)));
            CHECK(up.getHeight() == copy.getHeight());
            CHECK(up.getBottom() < copy.getY());
            CHECK(std::min(up.getWidth(), up.getHeight()) >= static_cast<int>(design::sizeTargetMinimum));
        }
        THEN("the arrow of DOWN points left and that of UP points right, in the colour of the copies")
        {
            // Rows of the colour on each side of the middle of a key: the base of a triangle has more of them
            const auto coloured = [](KeyButton& key, int side)
            {
                constexpr float scale = 4;
                const auto image = key.createComponentSnapshot(key.getLocalBounds(), true, scale);
                const int x = image.getWidth() / 2 + side * (static_cast<int>(design::spaceDefault * scale) / 2 - 2);
                int found = 0;
                for (int y = 0; y < image.getHeight(); ++y)
                    found += image.getPixelAt(x, y) == toJuce(design::accentTransfer) ? 1 : 0;
                return found;
            };
            bench.receive(pgr(Target::patch, 7));
            auto& downKey = strip.stepKey(StepWay::down);
            auto& upKey = strip.stepKey(StepWay::up);
            CHECK(coloured(downKey, 1) > coloured(downKey, -1));
            CHECK(coloured(upKey, -1) > coloured(upKey, 1));
        }
        THEN("the titles are on the lines of those of the first three rows")
        {
            const float firstRow = design::layoutToneHeaderHeight + design::layoutTitleOffset;
            CHECK(design::layoutStepOffset == firstRow);
            CHECK(design::layoutCopyOffset == firstRow + design::layoutRowHeight);
            CHECK(design::layoutLinkOffset == firstRow + 2 * design::layoutRowHeight);
        }
    }
}

SCENARIO("The menu of the connection state has the choice of the confirmation", "[RQ-SYC-006][RQ-GUI-014]")
{
    GIVEN("the window of the plugin, with an edit of Tone B")
    {
        const NumberBench bench;
        bench.edit(Target::toneB);
        const auto isTicked = [&bench] { return itemNamed(connectionMenu(*bench.relay), confirmation).isTicked; };
        REQUIRE(isTicked());
        WHEN("the entry is chosen, then a Patch")
        {
            itemNamed(connectionMenu(*bench.relay), confirmation).action();
            const auto patches = numberMenu(*bench.relay, Target::patch, [](int) { FAIL("the question is asked"); });
            THEN("both menus show the choice, and the Patch is loaded without a question")
            {
                CHECK_FALSE(isTicked());
                CHECK_FALSE(itemNamed(patches, confirmation).isTicked);
                itemNamed(patches, "A3").action();
                CHECK(bench.display(Target::patch).number() == "A3");
            }
        }
        WHEN("the entry is chosen twice")
        {
            itemNamed(connectionMenu(*bench.relay), confirmation).action();
            itemNamed(connectionMenu(*bench.relay), confirmation).action();
            THEN("the confirmation is on again")
            {
                CHECK(isTicked());
                CHECK(bench.relay->confirmsLoss());
            }
        }
    }
}

SCENARIO("The choice of the confirmation is kept with the settings", "[RQ-SYC-006][DEC-SYC-005]")
{
    GIVEN("the confirmation turned off")
    {
        const WindowBench bench;
        CHECK(bench.relay->confirmsLoss());
        int choices = 0;
        bench.relay->onChoice([&choices] { ++choices; });
        bench.relay->chooseLossConfirmation(false);
        CHECK(choices == 1);
        THEN("the settings hold it, also in their text")
        {
            const auto read = midiSettingsFromJson(toJson(bench.relay->settings()));
            REQUIRE(std::holds_alternative<MidiSettings>(read));
            CHECK_FALSE(std::get<MidiSettings>(read).confirmsLoss);
        }
        THEN("a project gives it back")
        {
            const auto project = bench.relay->projectText();
            bench.relay->chooseLossConfirmation(true);
            REQUIRE(bench.relay->loadProject(project));
            CHECK_FALSE(bench.relay->confirmsLoss());
        }
        THEN("the window of the settings does not change it")
        {
            REQUIRE(bench.relay->accept(MidiSettings{}, bench.relay->controllerSettings()));
            CHECK_FALSE(bench.relay->confirmsLoss());
        }
    }
    GIVEN("a text of an earlier version, and texts with a wrong value")
    {
        const std::string start = R"({"format":1,"input":null,"output":null,"channel":2,"transport":"sysEx","delayMs":30)";
        THEN("the first one turns the confirmation on, and the others are refused")
        {
            const auto earlier = midiSettingsFromJson(start + "}");
            REQUIRE(std::holds_alternative<MidiSettings>(earlier));
            CHECK(std::get<MidiSettings>(earlier).confirmsLoss);
            const std::string wrong = GENERATE("1", "null", R"("off")");
            CHECK(std::holds_alternative<SettingsRefusal>(midiSettingsFromJson(start + R"(,"confirmLoss":)" + wrong + "}")));
        }
    }
}
