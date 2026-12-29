// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/Tokens.hpp"
#include "midi/SimulatedPorts.hpp"
#include "plugin/Processor.hpp"
#include "plugin/SessionRelay.hpp"
#include "plugin/ui/Canvas.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/ConnectionMenu.hpp"
#include "plugin/ui/ConnectionPanel.hpp"
#include "plugin/ui/ConnectionText.hpp"
#include "plugin/ui/EditorWindow.hpp"
#include "plugin/ui/Fonts.hpp"
#include "plugin/ui/Light.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace design = superjx::design;
using namespace superjx;
using namespace superjx::plugin;
using namespace superjx::plugin::ui;
using editor::PortDirection;
using editor::Transport;

namespace
{

const midi::PortInfo input{"in-1", "JX-10 IN"};
const midi::PortInfo output{"out-1", "JX-10 OUT"};
const midi::PortInfo otherOutput{"out-2", "Second"};
const midi::PortInfo keyboard{"in-2", "Keyboard"};
const juce::String longName = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
constexpr std::chrono::milliseconds activityTime{120};

/// Window on a relay with simulated ports (RQ-GUI-012).
struct Bench
{
    const juce::ScopedJuceInitialiser_GUI gui;
    midi::SimulatedPorts ports;
    Processor processor;
    std::unique_ptr<SessionRelay> relay;
    std::unique_ptr<EditorWindow> window;

    /// Adds the ports, then opens the window (RQ-GUI-012).
    Bench()
    {
        ports.addInput(input);
        ports.addOutput(output);
        ports.addOutput(otherOutput);
        relay = std::make_unique<SessionRelay>(jx10::ParameterSet::vecoven3(), ports);
        open();
    }

    /// Opens the window, after the earlier one is closed (RQ-GUI-012).
    void open()
    {
        window.reset();
        window = std::make_unique<EditorWindow>(processor, *relay);
    }

    /// Part of the window under test (RQ-GUI-012).
    [[nodiscard]] ConnectionPanel& panel() const { return window->content().connection(); }

    /// Line of a port (RQ-GUI-012).
    [[nodiscard]] juce::String line(PortDirection direction) const { return panel().line(direction); }

    /// Number of pixels of a colour on the lights, left of the captions (RQ-DSN-005).
    [[nodiscard]] int lightPixels(design::Colour colour) const
    {
        constexpr float scale = 4;
        auto& component = panel();
        const auto image = component.createComponentSnapshot(
            component.getLocalBounds().withRight(static_cast<int>(design::layoutPortLabelInset)), true, scale);
        int found = 0;
        for (int y = 0; y < image.getHeight(); ++y)
            for (int x = 0; x < image.getWidth(); ++x)
                found += image.getPixelAt(x, y) == toJuce(colour) ? 1 : 0;
        return found;
    }
};

/// Event of the mouse on the panel, pressed at a place (RQ-GUI-014).
juce::MouseEvent mouseAt(ConnectionPanel& panel, juce::Point<int> place, juce::Point<int> pressedAt)
{
    return {juce::Desktop::getInstance().getMainMouseSource(), place.toFloat(), juce::ModifierKeys(), 0, 0, 0, 0, 0,
            &panel, &panel, {}, pressedAt.toFloat(), {}, 1, false};
}

/// Items of a menu and of its submenus that can be chosen (RQ-GUI-014).
std::vector<juce::PopupMenu::Item> itemsOf(const juce::PopupMenu& menu)
{
    std::vector<juce::PopupMenu::Item> items;
    juce::PopupMenu::MenuItemIterator iterator(menu, true);
    while (iterator.next())
        if (iterator.getItem().action)
            items.push_back(iterator.getItem());
    return items;
}

/// Chooses the last item with a text (RQ-GUI-014).
void choose(SessionRelay& relay, const juce::String& text)
{
    const auto items = itemsOf(connectionMenu(relay));
    for (auto item = items.rbegin(); item != items.rend(); ++item)
        if (item->text == text)
        {
            item->action();
            return;
        }
    FAIL("no item " << text);
}

/// Texts of the ticked items (RQ-GUI-014).
std::vector<juce::String> tickedItems(SessionRelay& relay)
{
    std::vector<juce::String> ticked;
    for (const auto& item : itemsOf(connectionMenu(relay)))
        if (item.isTicked)
            ticked.push_back(item.text);
    return ticked;
}

} // namespace

SCENARIO("A port name is cut to the room it has", "[RQ-GUI-012][RQ-DSN-009]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    GIVEN("names of any length, printed in the typeface of the window")
    {
        const Fonts fonts;
        const auto widthOf = [&fonts](const juce::String& text) { return juce::GlyphArrangement::getStringWidth(fonts.label(), text); };
        THEN("a name that fits is whole")
        {
            CHECK(cutToWidth("JX-10 IN", fonts.label(), widthOf("JX-10 IN")) == "JX-10 IN");
        }
        THEN("another one keeps the longest beginning that fits, with its ending")
        {
            const juce::String ending = juce::String::fromUTF8("\xE2\x80\xA6");
            for (float room = widthOf(ending); room < widthOf(longName); room += 1)
            {
                const auto cut = cutToWidth(longName, fonts.label(), room);
                INFO("room " << room << ": " << cut);
                CHECK(cut.endsWith(ending));
                CHECK(widthOf(cut) <= room);
                const int kept = cut.length() - 1;
                CHECK(longName.startsWith(cut.dropLastCharacters(1)));
                CHECK(widthOf(longName.substring(0, kept + 1) + ending) > room);
            }
        }
        THEN("no space is left before the ending, and a room too small gives nothing")
        {
            CHECK_FALSE(cutToWidth("ABC DEF", fonts.label(), widthOf("ABC ") + widthOf(juce::String::fromUTF8("\xE2\x80\xA6"))).contains(" "));
            CHECK(cutToWidth(longName, fonts.label(), 1).isEmpty());
        }
    }
}

SCENARIO("A long port name covers nothing", "[RQ-GUI-012]")
{
    GIVEN("ports with long names, open and failed, in the application")
    {
        Bench bench;
        const auto name = longName.toStdString();
        bench.ports.addInput({"long-in", name});
        bench.ports.addInput({"long-controller", name});
        bench.ports.addOutput({"long-out", name});
        bench.relay->offerController();
        REQUIRE(bench.relay->accept({midi::PortInfo{"long-in", name}, midi::PortInfo{"long-out", name}, 16, Transport::sysEx, midi::defaultDelay},
                                    {midi::PortInfo{"long-controller", name}, {}, false, {}}));
        bench.ports.removeInput("long-controller");
        bench.open();
        THEN("each one ends before the channel, the word FAILED or the keys")
        {
            const Fonts fonts;
            for (const auto direction : {PortDirection::input, PortDirection::output, PortDirection::controller})
            {
                const auto room = bench.panel().nameRoom(direction);
                CHECK(room.getX() >= design::layoutPortNameInset);
                CHECK(room.getRight() <= static_cast<float>(bench.panel().transportKey(Transport::sysEx).getX()));
                const auto shown = bench.panel().shownName(direction);
                CHECK(juce::GlyphArrangement::getStringWidth(fonts.label(), shown) <= room.getWidth());
                CHECK(shown.length() >= 9);
            }
            CHECK(bench.line(PortDirection::input).endsWith("CH 16"));
            CHECK(bench.line(PortDirection::controller).endsWith("FAILED"));
        }
    }
}

SCENARIO("The window shows the state of the connection", "[RQ-GUI-012][RQ-MID-010][RQ-DSN-005]")
{
    GIVEN("a window without a chosen port")
    {
        Bench bench;
        THEN("both lines say so, no light is on, and there is no line for a controller")
        {
            CHECK(bench.line(PortDirection::input) == "IN No input CH 1");
            CHECK(bench.line(PortDirection::output) == "OUT No output");
            CHECK(bench.line(PortDirection::controller).isEmpty());
            CHECK(bench.lightPixels(design::lightOff) > 0);
            CHECK(bench.lightPixels(design::lightOpen) == 0);
            CHECK(bench.lightPixels(design::lightFailure) == 0);
        }
        WHEN("an output is chosen in the menu")
        {
            choose(*bench.relay, output.name);
            THEN("the line shows it, its light is on, and the menu ticks it")
            {
                CHECK(bench.line(PortDirection::output) == "OUT JX-10 OUT");
                CHECK(bench.lightPixels(design::lightOpen) > 0);
                CHECK(tickedItems(*bench.relay) == std::vector<juce::String>{"None", output.name, "1", "20 ms", "Confirm the loss of edits"});
            }
            AND_WHEN("the window is closed, then opened")
            {
                bench.open();
                THEN("it shows the same state")
                {
                    CHECK(bench.line(PortDirection::output) == "OUT JX-10 OUT");
                }
            }
            AND_WHEN("another output is chosen")
            {
                choose(*bench.relay, otherOutput.name);
                THEN("the session uses it")
                {
                    CHECK(bench.relay->session().output() == otherOutput);
                    CHECK(bench.line(PortDirection::output) == "OUT Second");
                }
            }
            AND_WHEN("no output is chosen")
            {
                choose(*bench.relay, "None");
                THEN("the port is closed")
                {
                    CHECK_FALSE(bench.relay->session().output().has_value());
                    CHECK(bench.line(PortDirection::output) == "OUT No output");
                }
            }
        }
        WHEN("the chosen output has gone")
        {
            bench.relay->choosePort(PortDirection::output, output.identifier);
            bench.ports.removeOutput(output.identifier);
            THEN("the line gives its name and the failure, with the light of a failure")
            {
                CHECK(bench.line(PortDirection::output) == "OUT JX-10 OUT FAILED");
                CHECK(bench.lightPixels(design::lightFailure) > 0);
            }
        }
        WHEN("another channel is chosen in the menu")
        {
            choose(*bench.relay, "12");
            THEN("the session uses it, and the line shows it")
            {
                CHECK(bench.relay->session().channel() == 12);
                CHECK(bench.line(PortDirection::input) == "IN No input CH 12");
            }
        }
    }
}

SCENARIO("The menu of the connection state offers the delay between messages", "[RQ-GUI-014][RQ-STA-016][RQ-MID-005]")
{
    /// Delays of the menu of the connection state, or the ticked one alone (RQ-GUI-014).
    const auto delays = [](SessionRelay& relay, bool onlyTicked)
    {
        std::vector<juce::String> texts;
        for (const auto& item : itemsOf(connectionMenu(relay)))
            if (item.text.endsWith(" ms") && (item.isTicked || !onlyTicked))
                texts.push_back(item.text);
        return texts;
    };
    GIVEN("the window of the plugin")
    {
        Bench bench;
        THEN("its menu offers the delays of the menu bar, with the initial one ticked")
        {
            CHECK(delays(*bench.relay, false) == std::vector<juce::String>{"10 ms", "20 ms", "30 ms", "50 ms", "100 ms"});
            CHECK(delays(*bench.relay, true) == std::vector<juce::String>{"20 ms"});
        }
        WHEN("10 ms is chosen")
        {
            choose(*bench.relay, "10 ms");
            THEN("the session uses it, and the menu ticks it alone")
            {
                CHECK(bench.relay->session().delay() == midi::Duration{std::chrono::milliseconds{10}});
                CHECK(delays(*bench.relay, true) == std::vector<juce::String>{"10 ms"});
            }
        }
    }
}

SCENARIO("The menu of the connection state has the labels of the menu bar", "[RQ-GUI-014][RQ-STA-016]")
{
    GIVEN("the window of the application")
    {
        Bench bench;
        bench.relay->offerController();
        THEN("its settings are named as in the menu bar and in the window of the settings")
        {
            std::vector<juce::String> labels;
            const auto menu = connectionMenu(*bench.relay); // the iterator keeps a reference to it
            juce::PopupMenu::MenuItemIterator iterator(menu);
            while (iterator.next())
                if (iterator.getItem().isSectionHeader || iterator.getItem().subMenu != nullptr)
                    labels.push_back(iterator.getItem().text);
            CHECK(labels == std::vector<juce::String>{"Input", "Output", "Controller input", "Control channel", "Delay between messages"});
        }
    }
}

SCENARIO("Two keys choose the transport", "[RQ-GUI-018][RQ-MID-002]")
{
    GIVEN("a window with SysEx chosen")
    {
        Bench bench;
        auto& sysEx = bench.panel().transportKey(Transport::sysEx);
        auto& nrpn = bench.panel().transportKey(Transport::nrpn);
        CHECK(sysEx.isLit());
        CHECK_FALSE(nrpn.isLit());
        WHEN("the key NRPN is pressed")
        {
            nrpn.onClick();
            THEN("its light alone is on, and the session uses NRPN")
            {
                CHECK(nrpn.isLit());
                CHECK_FALSE(sysEx.isLit());
                CHECK(bench.relay->session().transport() == Transport::nrpn);
            }
        }
    }
}

SCENARIO("A closed window is told nothing", "[RQ-GUI-012][DEC-GUI-002]")
{
    GIVEN("a relay whose window is closed")
    {
        Bench bench;
        bench.window.reset();
        WHEN("the connection changes")
        {
            bench.relay->choosePort(PortDirection::output, output.identifier);
            THEN("the next window shows it")
            {
                bench.open();
                CHECK(bench.line(PortDirection::output) == "OUT JX-10 OUT");
            }
        }
    }
}

SCENARIO("The menu of the connection state sends the sound", "[RQ-DAW-011][RQ-DAW-012][RQ-DAW-017][RQ-GUI-015][RQ-MID-004]")
{
    /// All the texts of a menu that are not the name of a section (RQ-DAW-017).
    const auto textsOf = [](SessionRelay& relay)
    {
        std::vector<juce::String> texts;
        const auto menu = connectionMenu(relay);
        juce::PopupMenu::MenuItemIterator iterator(menu);
        while (iterator.next())
            if (!iterator.getItem().isSectionHeader && !iterator.getItem().isSeparator)
                texts.push_back(iterator.getItem().text);
        return texts;
    };
    const auto isSendingEnabled = [](SessionRelay& relay)
    {
        const auto items = itemsOf(connectionMenu(relay));
        const auto found = std::ranges::find_if(items, [](const juce::PopupMenu::Item& item) { return item.text == "Send sound"; });
        REQUIRE(found != items.end());
        return found->isEnabled;
    };
    GIVEN("a window without an open output")
    {
        Bench bench;
        bench.relay->closePort(PortDirection::output);
        THEN("the command is unavailable, and no line explains anything")
        {
            CHECK_FALSE(isSendingEnabled(*bench.relay));
            CHECK(textsOf(*bench.relay).back() == "Send sound");
            CHECK(textsOf(*bench.relay)[textsOf(*bench.relay).size() - 2] == "Confirm the loss of edits");
        }
        WHEN("a project whose output is refused is loaded, then the output is opened and the command chosen")
        {
            bench.relay->choosePort(PortDirection::output, output.identifier);
            const auto text = bench.relay->projectText();
            bench.relay->closePort(PortDirection::output);
            bench.ports.refuseOutput(output.identifier, midi::FailureReason::alreadyUsed);
            REQUIRE(bench.relay->loadProject(text));
            const auto unsent = textsOf(*bench.relay);
            const bool wasEnabled = isSendingEnabled(*bench.relay);
            bench.ports.addOutput({"out-3", "Third"});
            bench.relay->choosePort(PortDirection::output, "out-3");
            const auto stillUnsent = textsOf(*bench.relay);
            choose(*bench.relay, "Send sound");
            THEN("a line gives the port and the reason until the three messages leave")
            {
                const juce::String line = "Project sound not sent: " + juce::String(output.name) + " is in use";
                CHECK(std::ranges::count(unsent, line) == 1);
                CHECK_FALSE(wasEnabled);
                CHECK(std::ranges::count(stillUnsent, line) == 1);
                CHECK(std::ranges::count(textsOf(*bench.relay), line) == 0);
                CHECK(bench.ports.waitUntilSent("out-3", 3, std::chrono::seconds(5)));
            }
        }
        WHEN("a project with NRPN is loaded")
        {
            bench.relay->choosePort(PortDirection::output, output.identifier);
            bench.relay->chooseTransport(Transport::nrpn);
            const auto withNrpn = textsOf(*bench.relay);
            REQUIRE(bench.relay->loadProject(bench.relay->projectText()));
            THEN("the command is unavailable, and lines say that it needs SysEx")
            {
                CHECK(std::ranges::count(withNrpn, juce::String("Sending the sound needs SysEx")) == 1);
                CHECK(std::ranges::count(textsOf(*bench.relay), juce::String("Project sound not sent: it needs SysEx")) == 1);
                CHECK_FALSE(isSendingEnabled(*bench.relay));
            }
        }
        WHEN("a project that cannot be read is loaded")
        {
            REQUIRE_FALSE(bench.relay->loadProject("{"));
            THEN("a line gives the reason")
            {
                CHECK(std::ranges::count(textsOf(*bench.relay), juce::String("Project not loaded: the text is not valid JSON")) == 1);
            }
        }
    }
}

SCENARIO("The application has a line for its controller input", "[RQ-GUI-012][RQ-GUI-014][RQ-STA-014]")
{
    GIVEN("the window of the application")
    {
        Bench bench;
        bench.ports.addInput(keyboard);
        bench.relay->offerController();
        bench.open();
        CHECK(bench.line(PortDirection::controller) == "CTRL No controller");
        WHEN("a controller input is chosen in the menu")
        {
            choose(*bench.relay, keyboard.name);
            THEN("its line shows it")
            {
                CHECK(bench.line(PortDirection::controller) == "CTRL Keyboard");
                CHECK(bench.panel().lightOf(PortDirection::controller) == LightState::open);
                CHECK(bench.relay->portState(PortDirection::controller) == PortState{PortStatus::open, keyboard});
            }
            AND_WHEN("it disappears")
            {
                bench.ports.removeInput(keyboard.identifier);
                THEN("the line keeps its name, with the failure")
                {
                    CHECK(bench.line(PortDirection::controller) == "CTRL Keyboard FAILED");
                    CHECK(bench.panel().lightOf(PortDirection::controller) == LightState::failure);
                }
            }
        }
    }
    GIVEN("the window of the plugin")
    {
        Bench bench;
        bench.ports.addInput(keyboard);
        THEN("its menu offers no controller input")
        {
            const auto items = itemsOf(connectionMenu(*bench.relay));
            CHECK(std::ranges::count(items, juce::String(keyboard.name), &juce::PopupMenu::Item::text) == 1);
        }
    }
}

SCENARIO("A light brightens when a message passes", "[RQ-STA-014][DEC-STA-016]")
{
    GIVEN("the three ports open")
    {
        Bench bench;
        bench.ports.addInput(keyboard);
        bench.relay->offerController();
        bench.relay->applySettings({input, output, 1, Transport::sysEx, midi::defaultDelay}); // no Patch is then loaded (RQ-SYC-009)
        REQUIRE(bench.relay->accept({input, output, 1, Transport::sysEx, midi::defaultDelay}, {keyboard, {}, false, {}}));
        bench.open();
        midi::TimePoint now{std::chrono::hours(1)};
        bench.panel().updateActivity(now);
        const auto lights = [&bench]
        {
            std::vector<LightState> states;
            for (const auto direction : {PortDirection::input, PortDirection::output, PortDirection::controller})
                states.push_back(bench.panel().lightOf(direction));
            return states;
        };
        using States = std::vector<LightState>;
        CHECK(lights() == States{LightState::open, LightState::open, LightState::open});

        WHEN("a note arrives on the controller input and is sent")
        {
            REQUIRE(bench.ports.receive(keyboard.identifier, midi::Bytes{0x90, 60, 100}));
            const auto limit = midi::Clock::now() + std::chrono::seconds(5);
            while (bench.relay->session().messageCount(PortDirection::output) == 0 && midi::Clock::now() < limit)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            bench.panel().updateActivity(now);
            const auto during = lights();
            const int bright = bench.lightPixels(design::lightActive);
            bench.panel().updateActivity(now + activityTime - std::chrono::milliseconds(1));
            const auto before = lights();
            bench.panel().updateActivity(now + activityTime);
            THEN("both lights brighten for 120 ms, and that of the other input does not")
            {
                CHECK(during == States{LightState::open, LightState::active, LightState::active});
                CHECK(bright > 0);
                CHECK(before == during);
                CHECK(lights() == States{LightState::open, LightState::open, LightState::open});
            }
        }
        WHEN("a message arrives from the synthesizer")
        {
            REQUIRE(bench.ports.receive(input.identifier, midi::Bytes{0x90, 60, 100}));
            bench.panel().updateActivity(now);
            THEN("the light of its input alone brightens")
            {
                CHECK(lights() == States{LightState::active, LightState::open, LightState::open});
            }
        }
        WHEN("an active sensing message arrives on each input")
        {
            REQUIRE(bench.ports.receive(input.identifier, midi::Bytes{0xFE}));
            REQUIRE(bench.ports.receive(keyboard.identifier, midi::Bytes{0xFE}));
            REQUIRE(bench.ports.waitUntilSent(output.identifier, 1, std::chrono::seconds(5)));
            std::this_thread::sleep_for(std::chrono::milliseconds(50)); // its sending would be counted by then
            bench.panel().updateActivity(now);
            THEN("no light brightens")
            {
                CHECK(lights() == States{LightState::open, LightState::open, LightState::open});
            }
        }
        WHEN("a message passes before the window opens")
        {
            REQUIRE(bench.ports.receive(input.identifier, midi::Bytes{0x90, 60, 100}));
            bench.open();
            bench.panel().updateActivity(now);
            THEN("the new window does not show it")
            {
                CHECK(lights().front() == LightState::open);
            }
        }
    }
}

SCENARIO("The lights follow the messages by themselves", "[RQ-STA-014][DEC-STA-016]")
{
    GIVEN("a window with an open input")
    {
        Bench bench;
        bench.relay->choosePort(PortDirection::input, input.identifier);
        /// Lets the timers run until the light has a state; false after the time limit (RQ-STA-014).
        const auto waitFor = [&bench](LightState wanted)
        {
            const auto limit = midi::Clock::now() + std::chrono::seconds(5);
            while (bench.panel().lightOf(PortDirection::input) != wanted && midi::Clock::now() < limit)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                juce::Timer::callPendingTimersSynchronously();
            }
            return bench.panel().lightOf(PortDirection::input) == wanted;
        };
        WHEN("a message arrives")
        {
            REQUIRE(bench.ports.receive(input.identifier, midi::Bytes{0x90, 60, 100}));
            THEN("the light brightens, then is as before")
            {
                CHECK(waitFor(LightState::active));
                CHECK(waitFor(LightState::open));
            }
        }
    }
}

SCENARIO("The lines of the ports answer to the pointer", "[RQ-GUI-014][RQ-DSN-005][RQ-DSN-012]")
{
    GIVEN("a window")
    {
        Bench bench;
        auto& panel = bench.panel();
        const auto inside = panel.menuArea().getCentre();
        const auto outside = juce::Point<int>{inside.x, 1};
        THEN("the area of the menu is large enough, and apart from the keys")
        {
            const auto area = panel.menuArea();
            CHECK(static_cast<float>(area.getHeight()) >= design::sizeTargetMinimum);
            CHECK_FALSE(area.intersects(panel.transportKey(Transport::sysEx).getBounds()));
            CHECK(panel.getLocalBounds().contains(area));
        }
        THEN("the edge of this area is lit while the pointer is on it")
        {
            const auto edge = [&panel]
            {
                const auto image = panel.createComponentSnapshot(panel.getLocalBounds());
                return image.getPixelAt(panel.menuArea().getCentreX(), panel.menuArea().getY()) == toJuce(design::textPrimary);
            };
            CHECK_FALSE(edge());
            panel.mouseMove(mouseAt(panel, inside, inside));
            CHECK(edge());
            panel.mouseMove(mouseAt(panel, outside, outside));
            CHECK_FALSE(edge());
            panel.mouseMove(mouseAt(panel, inside, inside));
            panel.mouseExit(mouseAt(panel, outside, outside));
            CHECK_FALSE(edge());
        }
        THEN("a click on it opens the menu in the window, and any other one does not")
        {
            auto& canvas = bench.window->content();
            const int children = canvas.getNumChildComponents();
            panel.mouseUp(mouseAt(panel, outside, outside));
            panel.mouseUp(mouseAt(panel, inside, outside));
            CHECK(canvas.getNumChildComponents() == children);
            panel.mouseUp(mouseAt(panel, inside, inside));
            CHECK(canvas.getNumChildComponents() == children + 1);
        }
        THEN("the menu belongs to the panel, so that a second click closes it and an isolated plugin keeps it open")
        {
            const auto options = panel.menuOptions();
            CHECK(options.getTargetComponent() == &panel);
            CHECK(options.getTargetScreenArea() == panel.localAreaToGlobal(panel.menuArea()));
        }
    }
}
