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

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <memory>
#include <string>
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
constexpr std::size_t displayColumns = 20;
constexpr std::size_t shortestName = 9;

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

    /// Line of the display (RQ-GUI-012).
    [[nodiscard]] std::string line(int row) const { return panel().stateDisplay().line(row).toStdString(); }

    /// Number of pixels of a colour on the lights, left of the display (RQ-DSN-005).
    [[nodiscard]] int lightPixels(design::Colour colour) const
    {
        constexpr float scale = 4;
        auto& component = panel();
        const auto image = component.createComponentSnapshot(
            component.getLocalBounds().withRight(component.stateDisplay().getX()), true, scale);
        int found = 0;
        for (int y = 0; y < image.getHeight(); ++y)
            for (int x = 0; x < image.getWidth(); ++x)
                found += image.getPixelAt(x, y) == toJuce(colour) ? 1 : 0;
        return found;
    }
};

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

SCENARIO("Each state of a port has its own text", "[RQ-GUI-012][RQ-GUI-015]")
{
    GIVEN("a port not chosen, open and failed")
    {
        const PortState none;
        const PortState open{PortStatus::open, input};
        const PortState failed{PortStatus::failed, input};
        THEN("the line of the input tells it, with the channel unless the port failed")
        {
            CHECK(inputLine(none, 1) == "IN  NO INPUT    CH 1");
            CHECK(inputLine(open, 1) == "IN  JX-10 IN    CH 1");
            CHECK(inputLine(open, 16) == "IN  JX-10 IN    CH16");
            CHECK(inputLine(failed, 1) == "IN  JX-10 IN  FAILED");
        }
        THEN("the line of the output tells it")
        {
            CHECK(outputLine(none) == "OUT NO OUTPUT       ");
            CHECK(outputLine({PortStatus::open, output}) == "OUT JX-10 OUT       ");
            CHECK(outputLine({PortStatus::failed, output}) == "OUT JX-10 OUT FAILED");
        }
    }
    GIVEN("a port name of 40 characters")
    {
        const std::string name = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmn";
        THEN("every line keeps at least its first 9 characters, and is as long as the display")
        {
            for (const auto status : {PortStatus::open, PortStatus::failed})
                for (const auto& line : {inputLine({status, {"id", name}}, 1), outputLine({status, {"id", name}})})
                {
                    CHECK(line.size() == displayColumns);
                    CHECK(line.substr(4, shortestName) == name.substr(0, shortestName));
                }
            CHECK(outputLine({PortStatus::failed, {"id", name}}) == "OUT ABCDEFGHI FAILED");
        }
    }
    GIVEN("a port name with letters that the display does not have")
    {
        THEN("each of them takes one place")
        {
            CHECK(outputLine({PortStatus::open, {"id", "Cl\xC3\xA9 USB"}}) == "OUT Cl? USB         ");
        }
    }
}

SCENARIO("The window shows the state of the connection", "[RQ-GUI-012][RQ-MID-010][RQ-DSN-005]")
{
    GIVEN("a window without a chosen port")
    {
        Bench bench;
        THEN("both lines say so, and no light is on")
        {
            CHECK(bench.line(0) == "IN  NO INPUT    CH 1");
            CHECK(bench.line(1) == "OUT NO OUTPUT       ");
            CHECK(bench.lightPixels(design::lightOff) > 0);
            CHECK(bench.lightPixels(design::lightOpen) == 0);
            CHECK(bench.lightPixels(design::lightFailure) == 0);
        }
        WHEN("an output is chosen in the menu")
        {
            choose(*bench.relay, output.name);
            THEN("the display shows it, its light is on, and the menu ticks it")
            {
                CHECK(bench.line(1) == "OUT JX-10 OUT       ");
                CHECK(bench.lightPixels(design::lightOpen) > 0);
                CHECK(tickedItems(*bench.relay) == std::vector<juce::String>{"None", output.name, "1"});
            }
            AND_WHEN("the window is closed, then opened")
            {
                bench.open();
                THEN("it shows the same state")
                {
                    CHECK(bench.line(1) == "OUT JX-10 OUT       ");
                }
            }
            AND_WHEN("another output is chosen")
            {
                choose(*bench.relay, otherOutput.name);
                THEN("the session uses it")
                {
                    CHECK(bench.relay->session().output() == otherOutput);
                    CHECK(bench.line(1) == "OUT Second          ");
                }
            }
            AND_WHEN("no output is chosen")
            {
                choose(*bench.relay, "None");
                THEN("the port is closed")
                {
                    CHECK_FALSE(bench.relay->session().output().has_value());
                    CHECK(bench.line(1) == "OUT NO OUTPUT       ");
                }
            }
        }
        WHEN("the chosen output has gone")
        {
            bench.relay->choosePort(PortDirection::output, output.identifier);
            bench.ports.removeOutput(output.identifier);
            THEN("the display gives its name and the failure, with the light of a failure")
            {
                CHECK(bench.line(1) == "OUT JX-10 OUT FAILED");
                CHECK(bench.lightPixels(design::lightFailure) > 0);
            }
        }
        WHEN("another channel is chosen in the menu")
        {
            choose(*bench.relay, "12");
            THEN("the session uses it, and the display shows it")
            {
                CHECK(bench.relay->session().channel() == 12);
                CHECK(bench.line(0) == "IN  NO INPUT    CH12");
            }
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
                CHECK(bench.line(1) == "OUT JX-10 OUT       ");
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
            CHECK(textsOf(*bench.relay)[textsOf(*bench.relay).size() - 2] == "CONTROL CHANNEL");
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
