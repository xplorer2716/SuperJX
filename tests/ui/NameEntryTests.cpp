// SPDX-License-Identifier: AGPL-3.0-or-later
#include "WindowBench.hpp"
#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/NameEntry.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <string>
#include <string_view>

namespace design = superjx::design;
using namespace superjx;
using namespace superjx::tests;
using namespace superjx::plugin::ui;
using editor::Target;
using editor::Transport;

namespace
{

constexpr std::size_t toneNameLength = 10;

/// Double click on a display, at a height given as a part of its own (RQ-GUI-011).
void doubleClick(SegmentDisplay& display, float heightPart)
{
    const juce::Point<float> place{static_cast<float>(display.getWidth()) / 2,
                                   heightPart * static_cast<float>(display.getHeight())};
    display.mouseDoubleClick({juce::Desktop::getInstance().getMainMouseSource(), place, juce::ModifierKeys(), 0, 0, 0, 0, 0,
                              &display, &display, juce::Time(), place, juce::Time(), 2, false});
}

constexpr float firstLine = 0.3F;
constexpr float secondLine = 0.7F;

/// Types a text on a display (RQ-GUI-011).
void type(SegmentDisplay& display, const juce::String& text)
{
    for (const auto character : text)
        CHECK(display.keyPressed(juce::KeyPress(static_cast<int>(character), {}, character)));
}

/// Presses a key that types nothing (RQ-GUI-011).
void press(SegmentDisplay& display, int key)
{
    CHECK(display.keyPressed(juce::KeyPress(key)));
}

/// Erases the whole name being typed (RQ-GUI-011).
void eraseAll(SegmentDisplay& display)
{
    while (!display.entry()->text().empty())
        press(display, juce::KeyPress::backspaceKey);
}

/// Name of a target in the session, with its final spaces (RQ-TON-004, RQ-PAT-005).
std::string nameIn(const WindowBench& bench, Target target)
{
    const auto& field = bench.relay->descriptions().nameField(editor::levelOf(target));
    std::string name;
    for (int index = 0; index < field.length; ++index)
        name += static_cast<char>(*bench.relay->session().value({target, field.firstSysexNumber + index}));
    return name;
}

} // namespace

SCENARIO("A name is typed character by character", "[RQ-GUI-011][RQ-TON-004][DEC-GUI-006]")
{
    GIVEN("a name with final spaces")
    {
        NameEntry entry("AB CD     ", toneNameLength);
        THEN("the entry starts at the end of what can be seen")
        {
            CHECK(entry.text() == "AB CD");
            CHECK(entry.cursor() == entry.text().size());
        }
        WHEN("characters are inserted and erased at several places")
        {
            entry.moveToStart();
            entry.type(U'x');
            entry.moveRight();
            entry.eraseAfter();
            entry.moveToEnd();
            entry.moveLeft();
            entry.eraseBefore();
            THEN("each one is at the cursor")
            {
                CHECK(entry.text() == "XA D");
                CHECK(entry.cursor() == 3);
            }
        }
        WHEN("the cursor is moved or characters are erased beyond the ends")
        {
            entry.moveRight();
            entry.eraseAfter();
            entry.moveToStart();
            entry.moveLeft();
            entry.eraseBefore();
            THEN("nothing changes")
            {
                CHECK(entry.text() == "AB CD");
                CHECK(entry.cursor() == 0);
            }
        }
    }
    GIVEN("a name received with lower case letters")
    {
        NameEntry entry("Pad", toneNameLength);
        WHEN("lower case letters are typed")
        {
            for (const char32_t typed : {U'a', U'z'})
                entry.type(typed);
            THEN("they are entered as capitals, and the others stay as received")
            {
                CHECK(entry.text() == "PadAZ");
            }
        }
    }
    GIVEN("a name of ten characters")
    {
        NameEntry entry("0123456789", toneNameLength);
        WHEN("an eleventh one is typed")
        {
            entry.type(U'A');
            THEN("it is not added")
            {
                CHECK(entry.text() == "0123456789");
            }
        }
    }
    GIVEN("an empty name")
    {
        NameEntry entry("          ", toneNameLength);
        CHECK(entry.text().empty());
        THEN("the characters from 20H to 7EH alone are added")
        {
            entry.type(U' ');
            entry.type(U'~');
            for (const char32_t refused : {U'\x1F', U'\x7F', U'é', U'\0', U'€'})
                entry.type(refused);
            CHECK(entry.text() == " ~");
        }
    }
}

SCENARIO("A name is entered on its display", "[RQ-GUI-011][RQ-TON-004][RQ-PAT-005][RQ-DSN-005]")
{
    GIVEN("the display of a name after a double click")
    {
        const WindowBench bench;
        const auto target = GENERATE(Target::toneA, Target::toneB, Target::patch);
        auto& display = target == Target::patch ? bench.canvas().mainDisplay() : bench.canvas().column(target).nameDisplay();
        const auto earlier = nameIn(bench, target);
        const auto idle = display.createComponentSnapshot(display.getLocalBounds());
        const float edgeOffset = design::strokeFocus / 2;
        const auto edge = [&display, edgeOffset](const juce::Image& image)
        { return image.getPixelAt(display.getWidth() / 2, static_cast<int>(edgeOffset)); };
        doubleClick(display, firstLine);
        REQUIRE(display.entry().has_value());
        THEN("the ring of the keyboard is drawn")
        {
            CHECK(edge(idle) != toJuce(design::textPrimary));
            CHECK(edge(display.createComponentSnapshot(display.getLocalBounds())) == toJuce(design::textPrimary));
        }
        WHEN("a new name is typed, then the Enter key is pressed")
        {
            eraseAll(display);
            type(display, juce::String::fromUTF8("Pad \xC3\xA9#2"));
            CHECK(nameIn(bench, target) == earlier);
            press(display, juce::KeyPress::returnKey);
            THEN("the session holds it, completed with spaces, and the display shows it")
            {
                std::string expected = "PAD #2";
                expected.resize(earlier.size(), ' ');
                CHECK(nameIn(bench, target) == expected);
                CHECK(display.line(0).toStdString() == expected);
                CHECK_FALSE(display.entry().has_value());
            }
        }
        WHEN("a new name is typed, then given up with the Escape key, or because the keyboard goes")
        {
            const bool isEscape = GENERATE(true, false);
            type(display, "X");
            if (isEscape)
                press(display, juce::KeyPress::escapeKey);
            else
                display.focusLost(juce::Component::focusChangedByMouseClick);
            THEN("the earlier name is shown and nothing is sent")
            {
                CHECK_FALSE(display.entry().has_value());
                CHECK(display.line(0).toStdString() == earlier);
                CHECK(nameIn(bench, target) == earlier);
                CHECK(bench.ports.sent(WindowBench::output.identifier).empty());
            }
        }
        WHEN("a name is received during the entry")
        {
            type(display, "X");
            const auto typed = display.entry()->text();
            REQUIRE(bench.relay->session().setName(target, "OTHER"));
            THEN("the entry goes on, and the new name is shown once it is given up")
            {
                CHECK(display.entry()->text() == typed);
                press(display, juce::KeyPress::escapeKey);
                CHECK(display.line(0).trimEnd() == "OTHER");
            }
        }
    }
}

SCENARIO("A name that cannot be sent cannot be typed", "[RQ-GUI-013][RQ-MID-004]")
{
    GIVEN("the displays of the names")
    {
        const WindowBench bench;
        const auto target = GENERATE(Target::toneA, Target::patch);
        auto& display = target == Target::patch ? bench.canvas().mainDisplay() : bench.canvas().column(target).nameDisplay();
        WHEN("NRPN is chosen, then a name is double-clicked")
        {
            bench.relay->chooseTransport(Transport::nrpn);
            doubleClick(display, firstLine);
            THEN("no entry opens, until SysEx is chosen again")
            {
                CHECK_FALSE(display.entry().has_value());
                bench.relay->chooseTransport(Transport::sysEx);
                doubleClick(display, firstLine);
                CHECK(display.entry().has_value());
            }
        }
        WHEN("NRPN is chosen during an entry")
        {
            doubleClick(display, firstLine);
            bench.relay->chooseTransport(Transport::nrpn);
            THEN("it is given up")
            {
                CHECK_FALSE(display.entry().has_value());
            }
        }
    }
    GIVEN("the line of the edited value and the connection state")
    {
        const WindowBench bench;
        THEN("a double click opens no entry")
        {
            auto& main = bench.canvas().mainDisplay();
            doubleClick(main, secondLine);
            CHECK_FALSE(main.entry().has_value());
            CHECK_FALSE(main.keyPressed(juce::KeyPress('A', {}, 'A')));
        }
    }
}
