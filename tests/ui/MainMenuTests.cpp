// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/Tokens.hpp"
#include "midi/SimulatedPorts.hpp"
#include "plugin/Processor.hpp"
#include "plugin/SessionRelay.hpp"
#include "plugin/ui/ApplicationContent.hpp"
#include "plugin/ui/Canvas.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/ConnectionMenu.hpp"
#include "plugin/ui/ControlLookAndFeel.hpp"
#include "plugin/ui/EditorWindow.hpp"
#include "plugin/ui/MainMenu.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace design = superjx::design;
using namespace superjx;
using namespace superjx::plugin;
using namespace superjx::plugin::ui;
using editor::PortDirection;
using editor::Transport;
using namespace std::chrono_literals;

namespace
{

/// Tells whether the menus are in the bar of the system, not in the window (RQ-STA-016, DEC-STA-003).
#if JUCE_MAC
constexpr bool systemHasMenus = true;
#else
constexpr bool systemHasMenus = false;
#endif

const midi::PortInfo input{"in-1", "JX-10 IN"};
const midi::PortInfo output{"out-1", "JX-10 OUT"};
const midi::PortInfo otherOutput{"out-2", "Second"};
constexpr std::chrono::seconds timeLimit{10};

/// Window size that the test decides (RQ-STA-016).
struct FakeSize final : WindowSize
{
    int current = 100;
    int largest = 200;

    bool hasSize(int percent) const override { return percent == current; }
    bool fits(int percent) const override { return percent <= largest; }
    void chooseSize(int percent) override { current = percent; }
};

/// Menus on a relay with simulated ports, and the window that shows the connection (RQ-STA-016).
struct Bench
{
    const juce::ScopedJuceInitialiser_GUI gui;
    midi::SimulatedPorts ports;
    Processor processor;
    std::unique_ptr<SessionRelay> relay;
    std::unique_ptr<EditorWindow> window;
    FakeSize size;
    std::unique_ptr<MainMenu> menu;

    Bench()
    {
        ports.addInput(input);
        ports.addOutput(output);
        ports.addOutput(otherOutput);
        relay = std::make_unique<SessionRelay>(jx10::ParameterSet::vecoven3(), ports);
        window = std::make_unique<EditorWindow>(processor, *relay);
        menu = std::make_unique<MainMenu>(*relay, size);
    }

    /// Line of the connection state of the window (RQ-GUI-012).
    [[nodiscard]] juce::String line(PortDirection direction) const { return window->content().connection().line(direction); }
};

/// Submenu with a title, in a menu of the bar (RQ-STA-016).
juce::PopupMenu submenu(MainMenu& menu, int index, const juce::String& title)
{
    const auto top = menu.getMenuForIndex(index, menu.getMenuBarNames()[index]);
    juce::PopupMenu::MenuItemIterator iterator(top);
    while (iterator.next())
        if (iterator.getItem().text == title && iterator.getItem().subMenu != nullptr)
            return *iterator.getItem().subMenu;
    throw std::logic_error(("no submenu " + title).toStdString());
}

/// Items of a menu without submenus (RQ-STA-016).
std::vector<juce::PopupMenu::Item> itemsOf(const juce::PopupMenu& menu)
{
    std::vector<juce::PopupMenu::Item> items;
    juce::PopupMenu::MenuItemIterator iterator(menu);
    while (iterator.next())
        items.push_back(iterator.getItem());
    return items;
}

/// Texts of the items of a menu (RQ-STA-016).
std::vector<juce::String> textsOf(const juce::PopupMenu& menu)
{
    std::vector<juce::String> texts;
    for (const auto& item : itemsOf(menu))
        texts.push_back(item.text);
    return texts;
}

/// Texts of the ticked items (RQ-STA-016).
std::vector<juce::String> ticked(const juce::PopupMenu& menu)
{
    std::vector<juce::String> texts;
    for (const auto& item : itemsOf(menu))
        if (item.isTicked)
            texts.push_back(item.text);
    return texts;
}

/// Chooses an item as the user does (RQ-STA-016).
void choose(const juce::PopupMenu& menu, const juce::String& text)
{
    for (const auto& item : itemsOf(menu))
        if (item.text == text)
        {
            REQUIRE(item.isEnabled);
            item.action();
            return;
        }
    FAIL("no item " << text);
}

constexpr int midiIndex = 0;
constexpr int optionsIndex = 1;
constexpr int helpIndex = 2;

using Texts = std::vector<juce::String>;

/// Canvas of an editor (DEC-DSN-007).
Canvas& canvasOf(juce::AudioProcessorEditor& editor)
{
    return dynamic_cast<EditorWindow&>(editor).content();
}

/// Width in pixels of the text of a menu entry drawn in an area (RQ-DSN-015).
int entryTextWidth(ControlLookAndFeel& look, const juce::String& text, juce::Rectangle<int> area)
{
    juce::Image image(juce::Image::ARGB, area.getWidth(), area.getHeight(), true);
    {
        juce::Graphics g(image);
        look.drawPopupMenuItem(g, area, false, true, false, false, false, text, {}, nullptr, nullptr);
    }
    int first = image.getWidth();
    int last = -1;
    for (int y = 0; y < image.getHeight(); ++y)
        for (int x = 0; x < image.getWidth(); ++x)
            if (image.getPixelAt(x, y).getAlpha() > 0)
            {
                first = std::min(first, x);
                last = std::max(last, x);
            }
    return last - first + 1;
}

} // namespace

SCENARIO("The menu bar has the menus and the entries of the settings", "[RQ-STA-016][RQ-STA-017][RQ-STA-013][DEC-STA-002]")
{
    GIVEN("the menus")
    {
        Bench bench;
        THEN("they are MIDI, Options and Help, with these entries only, and no audio setting")
        {
            CHECK(bench.menu->getMenuBarNames() == juce::StringArray{"MIDI", "Options", "Help"});
            CHECK(textsOf(bench.menu->getMenuForIndex(midiIndex, "MIDI")) ==
                  Texts{"Input", "Output", "Control channel", "Transport", "Delay between messages", "Settings..."});
            CHECK(textsOf(bench.menu->getMenuForIndex(optionsIndex, "Options")) == Texts{"Window size", "Confirm the loss of edits"});
            CHECK(textsOf(submenu(*bench.menu, midiIndex, "Input")) == Texts{"None", input.name});
            CHECK(textsOf(submenu(*bench.menu, midiIndex, "Output")) == Texts{"None", output.name, otherOutput.name});
            CHECK(textsOf(submenu(*bench.menu, midiIndex, "Control channel")).size() == 16);
            CHECK(textsOf(submenu(*bench.menu, midiIndex, "Transport")) == Texts{"SysEx", "NRPN"});
            CHECK(textsOf(submenu(*bench.menu, midiIndex, "Delay between messages")) ==
                  Texts{"10 ms", "20 ms", "30 ms", "50 ms", "100 ms"});
            CHECK(textsOf(submenu(*bench.menu, optionsIndex, "Window size")) ==
                  Texts{"75 %", "100 %", "125 %", "150 %", "175 %", "200 %"});
        }
        THEN("the choices in use at the start are ticked")
        {
            CHECK(ticked(submenu(*bench.menu, midiIndex, "Input")) == Texts{"None"});
            CHECK(ticked(submenu(*bench.menu, midiIndex, "Control channel")) == Texts{"1"});
            CHECK(ticked(submenu(*bench.menu, midiIndex, "Transport")) == Texts{"SysEx"});
            CHECK(ticked(submenu(*bench.menu, midiIndex, "Delay between messages")) == Texts{"20 ms"});
            CHECK(ticked(submenu(*bench.menu, optionsIndex, "Window size")) == Texts{"100 %"});
        }
        WHEN("an input is chosen in the menu of the connection state")
        {
            const auto connection = connectionMenu(*bench.relay); // the iterator keeps a reference to it
            juce::PopupMenu::MenuItemIterator iterator(connection, true);
            while (iterator.next())
                if (iterator.getItem().text == juce::String(input.name))
                    iterator.getItem().action();
            THEN("this input alone is ticked")
            {
                CHECK(ticked(submenu(*bench.menu, midiIndex, "Input")) == Texts{input.name});
            }
        }
        WHEN("the settings are asked for")
        {
            int openings = 0;
            bench.menu->onSettings = [&openings] { ++openings; };
            choose(bench.menu->getMenuForIndex(midiIndex, "MIDI"), "Settings...");
            THEN("the application is told")
            {
                CHECK(openings == 1);
            }
        }
        WHEN("the About window is asked for")
        {
            int openings = 0;
            bench.menu->onAbout = [&openings] { ++openings; };
            choose(bench.menu->getMenuForIndex(helpIndex, "Help"), "About SuperJX...");
            THEN("the application is told")
            {
                CHECK(openings == 1);
            }
        }
        WHEN("a port is connected after the start")
        {
            bench.ports.addInput({"in-2", "Later"});
            THEN("it is listed")
            {
                CHECK(textsOf(submenu(*bench.menu, midiIndex, "Input")) == Texts{"None", input.name, "Later"});
            }
        }
    }
}

SCENARIO("A choice in the menu MIDI applies at once", "[RQ-STA-016][RQ-STA-017][DEC-STA-002]")
{
    GIVEN("the menus")
    {
        Bench bench;
        WHEN("an output, a channel and a transport are chosen")
        {
            choose(submenu(*bench.menu, midiIndex, "Output"), otherOutput.name);
            choose(submenu(*bench.menu, midiIndex, "Control channel"), "12");
            choose(submenu(*bench.menu, midiIndex, "Transport"), "NRPN");
            THEN("the session uses them, the window shows them and the menu ticks them")
            {
                CHECK(bench.relay->session().output() == otherOutput);
                CHECK(bench.relay->session().channel() == 12);
                CHECK(bench.relay->session().transport() == Transport::nrpn);
                CHECK(bench.line(PortDirection::input) == "IN No input CH 12");
                CHECK(bench.line(PortDirection::output) == "OUT Second");
                CHECK(bench.window->content().connection().transportKey(Transport::nrpn).isLit());
                CHECK(ticked(submenu(*bench.menu, midiIndex, "Output")) == Texts{otherOutput.name});
                CHECK(ticked(submenu(*bench.menu, midiIndex, "Control channel")) == Texts{"12"});
                CHECK(ticked(submenu(*bench.menu, midiIndex, "Transport")) == Texts{"NRPN"});
            }
        }
        WHEN("an input is chosen, then none")
        {
            choose(submenu(*bench.menu, midiIndex, "Input"), input.name);
            const bool isOpen = bench.ports.isInputOpen(input.identifier);
            choose(submenu(*bench.menu, midiIndex, "Input"), "None");
            THEN("it was opened, then closed")
            {
                CHECK(isOpen);
                CHECK_FALSE(bench.ports.isInputOpen(input.identifier));
            }
        }
        WHEN("a delay of 50 ms is chosen, then two messages are requested at the same time")
        {
            choose(submenu(*bench.menu, midiIndex, "Output"), output.name);
            choose(submenu(*bench.menu, midiIndex, "Delay between messages"), "50 ms");
            auto& session = bench.relay->session();
            const auto start = std::chrono::steady_clock::now();
            REQUIRE(session.change({editor::Target::toneA, 1}, 1, editor::Origin::user));
            REQUIRE(session.change({editor::Target::toneA, 2}, 1, editor::Origin::user));
            REQUIRE(bench.ports.waitUntilSent(output.identifier, 2, timeLimit));
            THEN("the second one starts at least 50 ms after the first one, and the delay is ticked")
            {
                CHECK(std::chrono::steady_clock::now() - start >= 50ms);
                CHECK(session.delay() == midi::Duration{50ms});
                CHECK(ticked(submenu(*bench.menu, midiIndex, "Delay between messages")) == Texts{"50 ms"});
            }
        }
    }
}

SCENARIO("A size that the screen cannot hold cannot be chosen", "[RQ-STA-016]")
{
    GIVEN("a screen that holds 125 % at most")
    {
        Bench bench;
        bench.size.largest = 125;
        THEN("the larger sizes are listed but cannot be chosen")
        {
            std::vector<juce::String> refused;
            for (const auto& item : itemsOf(submenu(*bench.menu, optionsIndex, "Window size")))
                if (!item.isEnabled)
                    refused.push_back(item.text);
            CHECK(refused == Texts{"150 %", "175 %", "200 %"});
        }
    }
}

SCENARIO("The window of the application holds the menu bar above the editor", "[RQ-STA-016][RQ-DSN-008][DEC-STA-003]")
{
    GIVEN("the content of the window, on a large screen")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        Processor processor;
        juce::Rectangle<int> screen{0, 0, 4000, 3000};
        ApplicationContent content(processor, [&screen] { return screen; });
        const auto* bar = content.menuBar();
        REQUIRE((bar == nullptr) == systemHasMenus);
        const int barHeight = systemHasMenus ? 0 : static_cast<int>(design::sizeTargetMinimum);
        const auto sizeChoices = [&content] { return submenu(content.menu(), optionsIndex, "Window size"); };

        THEN("the bar is above the editor at 100 %, outside of the canvas")
        {
            CHECK(content.getWidth() == 1440);
            CHECK(content.getHeight() == 848 + barHeight);
            if (bar != nullptr)
                CHECK(bar->getBounds() == juce::Rectangle<int>(0, 0, 1440, barHeight));
#if JUCE_MAC
            CHECK(juce::MenuBarModel::getMacMainMenu() == &content.menu());
#endif
            CHECK(content.editor().getBounds() == juce::Rectangle<int>(0, barHeight, 1440, 848));
            CHECK(ticked(sizeChoices()) == Texts{"100 %"});
        }
        WHEN("150 % is chosen")
        {
            choose(sizeChoices(), "150 %");
            THEN("the canvas is 2160 x 1272, whole, below the bar")
            {
                auto& editor = content.editor();
                auto& canvas = canvasOf(editor);
                CHECK(content.getLocalArea(&canvas, canvas.getLocalBounds()) ==
                      juce::Rectangle<int>(0, barHeight, 2160, 1272));
                CHECK(content.getWidth() == 2160);
                CHECK(content.getHeight() == 1272 + barHeight);
                if (bar != nullptr)
                    CHECK(bar->getBounds() == juce::Rectangle<int>(0, 0, 2160, barHeight));
                CHECK(ticked(sizeChoices()) == Texts{"150 %"});
            }
        }
        WHEN("the editor is resized by its corner to a size that is not in the list")
        {
            content.editor().setBoundsConstrained(content.editor().getBounds().withWidth(1600));
            THEN("the content follows, and no size is ticked")
            {
                CHECK(content.getWidth() == content.editor().getWidth());
                CHECK(content.getHeight() == content.editor().getHeight() + barHeight);
                CHECK(content.editor().getY() == barHeight);
                CHECK(ticked(sizeChoices()).empty());
            }
        }
        WHEN("the content is resized by the window")
        {
            content.setSize(1080, 636 + barHeight);
            THEN("the editor follows")
            {
                CHECK(content.editor().getBounds() == juce::Rectangle<int>(0, barHeight, 1080, 636));
                CHECK(ticked(sizeChoices()) == Texts{"75 %"});
            }
        }
        WHEN("the screen has the height of the editor at 100 %")
        {
            screen = {0, 0, 1440, 848};
            THEN("100 % cannot be chosen if the window has a bar")
            {
                for (const auto& item : itemsOf(sizeChoices()))
                    CHECK(item.isEnabled == (item.text == "75 %" || (systemHasMenus && item.text == "100 %")));
            }
        }
    }
}

SCENARIO("The plugin in a host has no menu bar", "[RQ-STA-016][DEC-STA-001]")
{
    GIVEN("the window of the plugin")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        Processor processor;
        const std::unique_ptr<juce::AudioProcessorEditor> editor{processor.createEditorAndMakeActive()};
        THEN("none of its parts is a menu bar")
        {
            for (auto* child : editor->getChildren())
                CHECK(dynamic_cast<juce::MenuBarComponent*>(child) == nullptr);
            CHECK(editor->getHeight() == static_cast<int>(design::canvasHeight));
        }
    }
}

#if !JUCE_MAC // The bar of the system is not drawn by SuperJX
SCENARIO("The menu bar is drawn with the colours of the design system", "[RQ-STA-016][RQ-DSN-005][DEC-STA-003]")
{
    GIVEN("the content of the window")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        Processor processor;
        ApplicationContent content(processor, [] { return juce::Rectangle<int>{0, 0, 4000, 3000}; });
        auto& bar = *content.menuBar();
        const auto image = bar.createComponentSnapshot(bar.getLocalBounds());
        THEN("its ground is that of the panel, with the names of the menus on it")
        {
            CHECK(image.getPixelAt(image.getWidth() - 1, 0) == toJuce(design::surfacePanel));
            std::set<juce::uint32> colours;
            for (int y = 0; y < image.getHeight(); ++y)
                for (int x = 0; x < image.getWidth(); ++x)
                    colours.insert(image.getPixelAt(x, y).getARGB());
            CHECK(colours.size() > 1);
        }
    }
}
#endif

SCENARIO("The texts of the menus have their own size, never reduced", "[RQ-DSN-015][RQ-STA-016]")
{
    GIVEN("the look of the window")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const juce::SharedResourcePointer<ControlLookAndFeel> look;
        juce::MenuBarComponent bar;
        const juce::String longest = "Delay between messages";

        THEN("the bar and the entries use the size of the token")
        {
            CHECK(look->getPopupMenuFont().getHeightInPoints() == design::typeMenu);
            CHECK(look->getMenuBarFont(bar, 0, "MIDI").getHeightInPoints() == design::typeMenu);
        }
        THEN("an entry of the lowest height shows its text as large as one that has room to spare")
        {
            int width = 0;
            int height = 0;
            look->getIdealPopupMenuItemSize(longest, false, 0, width, height);
            CHECK(height == static_cast<int>(design::sizeTargetMinimum));
            CHECK(entryTextWidth(*look, longest, {width, height}) > 0);
            CHECK(entryTextWidth(*look, longest, {width, height}) == entryTextWidth(*look, longest, {2 * width, 2 * height}));
        }
        THEN("a title of the bar is narrower than its place")
        {
            for (const juce::String title : {"MIDI", "Options"})
                CHECK(juce::GlyphArrangement::getStringWidth(look->getMenuBarFont(bar, 0, title), title) <
                      static_cast<float>(look->getMenuBarItemWidth(bar, 0, title)));
        }
    }
}

SCENARIO("Two plugins of one process keep their own settings", "[RQ-STA-018][DEC-STA-005]")
{
    GIVEN("two relays in one process")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        midi::SimulatedPorts ports;
        SessionRelay first(jx10::ParameterSet::vecoven3(), ports);
        SessionRelay second(jx10::ParameterSet::vecoven3(), ports);
        FakeSize size;
        MainMenu firstMenu(first, size);
        MainMenu secondMenu(second, size);
        WHEN("the channel of one is changed")
        {
            choose(submenu(firstMenu, midiIndex, "Control channel"), "12");
            THEN("that of the other does not change")
            {
                CHECK(first.session().channel() == 12);
                CHECK(second.session().channel() == 1);
                CHECK(ticked(submenu(secondMenu, midiIndex, "Control channel")) == Texts{"1"});
            }
        }
    }
}
