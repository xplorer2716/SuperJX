// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi/SimulatedPorts.hpp"
#include "plugin/SessionRelay.hpp"
#include "plugin/ui/MainMenu.hpp"
#include "plugin/ui/SettingsView.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <chrono>
#include <memory>
#include <string>
#include <vector>

using namespace superjx;
using namespace superjx::plugin;
using namespace superjx::plugin::ui;
using editor::PortDirection;
using editor::Transport;
using namespace std::chrono_literals;

namespace
{

const midi::PortInfo input{"in-1", "JX-10 IN"};
const midi::PortInfo keyboard{"in-2", "Keyboard"};
const midi::PortInfo output{"out-1", "JX-10 OUT"};
const MidiSettings used{input, output, 5, Transport::nrpn, 40ms};
const ControllerSettings usedController{keyboard, 3, true, {{"a.tone.vcf.cutoff", 20}, {"b.tone.vcf.cutoff", 20}}};

/// Settings window on a relay, without its frame (RQ-STA-013).
struct Bench
{
    const juce::ScopedJuceInitialiser_GUI gui;
    midi::SimulatedPorts ports;
    std::unique_ptr<SessionRelay> relay;
    std::unique_ptr<SettingsView> view;
    int choices = 0;
    int closings = 0;

    Bench()
    {
        ports.addInput(input);
        ports.addInput(keyboard);
        ports.addOutput(output);
        relay = std::make_unique<SessionRelay>(jx10::ParameterSet::vecoven3(), ports);
        REQUIRE(relay->accept(used, usedController));
        relay->onChoice([this] { ++choices; });
    }

    /// Opens the window (RQ-STA-013).
    void open()
    {
        view = std::make_unique<SettingsView>(*relay, [this] { ++closings; });
    }

    /// List of a setting (RQ-STA-013).
    [[nodiscard]] juce::ComboBox& list(const juce::String& identifier) const
    {
        auto* const found = dynamic_cast<juce::ComboBox*>(view->findChildWithID(identifier));
        INFO("list " << identifier);
        REQUIRE(found != nullptr);
        return *found;
    }

    /// Chooses a text in a list as the user does (RQ-STA-013).
    void choose(const juce::String& identifier, const juce::String& text) const
    {
        auto& chosen = list(identifier);
        for (int index = 0; index < chosen.getNumItems(); ++index)
            if (chosen.getItemText(index) == text)
            {
                chosen.setSelectedItemIndex(index, juce::sendNotificationSync);
                return;
            }
        FAIL("no choice " << text << " in " << identifier);
    }

    /// Presses a button (RQ-STA-013).
    void press(const juce::String& identifier) const
    {
        auto* const button = dynamic_cast<juce::Button*>(view->findChildWithID(identifier));
        REQUIRE(button != nullptr);
        button->onClick();
    }
};

} // namespace

SCENARIO("The settings window shows the choices in use", "[RQ-STA-013][RQ-STA-009][DEC-STA-014]")
{
    GIVEN("a relay with settings, whose window opens")
    {
        Bench bench;
        bench.open();
        THEN("each list has the present choice, and the ports are those of the system")
        {
            CHECK(bench.list("input").getText() == "JX-10 IN");
            CHECK(bench.list("output").getText() == "JX-10 OUT");
            CHECK(bench.list("controller").getText() == "Keyboard");
            CHECK(bench.list("controller").getNumItems() == 3);
            CHECK(bench.list("channel").getText() == "5");
            CHECK(bench.list("playingChannel").getText() == "3");
            CHECK(bench.list("transport").getText() == "NRPN");
            CHECK(bench.list("delay").getText() == "40 ms");
            CHECK(bench.list("releasesNotes").getText() == "Yes");
            CHECK(bench.view->message().isEmpty());
        }
        THEN("the table has one row for each of the 117 parameters")
        {
            CHECK(bench.view->rowCount() == 117);
            CHECK(bench.view->controllerOf("a.tone.vcf.cutoff") == 20);
            CHECK(bench.view->controllerOf("a.tone.vcf.resonance") == std::nullopt);
        }
        THEN("every control is inside the window, and none covers another one")
        {
            const auto children = bench.view->getChildren();
            for (auto* const child : children)
            {
                INFO("component " << child->getComponentID() << " " << child->getBounds().toString());
                CHECK(bench.view->getLocalBounds().contains(child->getBounds()));
                CHECK(child->getHeight() >= 24);
                for (auto* const other : children)
                    CHECK((child == other || !child->getBounds().intersects(other->getBounds())));
            }
        }
    }
    GIVEN("a controller that is missing")
    {
        Bench bench;
        bench.ports.removeInput(keyboard.identifier);
        bench.open();
        THEN("it is still the choice, and its failure is written")
        {
            CHECK(bench.list("controller").getText() == "Keyboard (missing)");
            CHECK(bench.view->message() == "Controller input: Keyboard was disconnected");
        }
    }
}

SCENARIO("The choices of the settings window are applied when they are accepted", "[RQ-STA-001][RQ-STA-013][RQ-STA-009][DEC-STA-014]")
{
    GIVEN("a window where everything is changed")
    {
        Bench bench;
        bench.open();
        bench.choose("input", "None");
        bench.choose("controller", "JX-10 IN");
        bench.choose("channel", "7");
        bench.choose("playingChannel", "Same as control channel");
        bench.choose("transport", "SysEx");
        bench.choose("delay", "50 ms");
        bench.choose("releasesNotes", "No");
        bench.view->assign("a.tone.vcf.cutoff", std::nullopt);
        bench.view->assign("patch.common.keyMode", 119);
        THEN("nothing is applied yet")
        {
            CHECK(bench.relay->settings() == used);
            CHECK(bench.relay->controllerSettings() == usedController);
            CHECK(bench.ports.isInputOpen(keyboard.identifier));
            CHECK(bench.choices == 0);
        }
        WHEN("it is accepted")
        {
            bench.press("accept");
            THEN("all is applied, as one choice, and the window closes")
            {
                CHECK(bench.relay->settings() == MidiSettings{std::nullopt, output, 7, Transport::sysEx, 50ms});
                CHECK(bench.relay->controllerSettings()
                      == ControllerSettings{input, std::nullopt, false, {{"b.tone.vcf.cutoff", 20}, {"patch.common.keyMode", 119}}});
                CHECK(bench.choices == 1);
                CHECK(bench.closings == 1);
            }
        }
        WHEN("it is cancelled")
        {
            bench.press("cancel");
            THEN("nothing changes")
            {
                CHECK(bench.relay->settings() == used);
                CHECK(bench.relay->controllerSettings() == usedController);
                CHECK(bench.closings == 1);
            }
        }
        WHEN("all the assignments are removed, then accepted")
        {
            bench.press("clear");
            CHECK(bench.relay->controllerSettings() == usedController);
            bench.press("accept");
            THEN("there is none")
            {
                CHECK(bench.relay->controllerSettings().assignments.empty());
            }
        }
    }
}

SCENARIO("The settings window stays open after a refusal or a failure", "[RQ-STA-002][RQ-STA-001][RQ-MID-010]")
{
    GIVEN("the same port chosen for both inputs")
    {
        Bench bench;
        bench.open();
        bench.choose("controller", "JX-10 IN");
        bench.press("accept");
        THEN("the port is named, and nothing changes")
        {
            CHECK(bench.view->message() == "JX-10 IN is chosen for both inputs: choose another port for one of them");
            CHECK(bench.closings == 0);
            CHECK(bench.relay->controllerSettings() == usedController);
        }
        AND_WHEN("another one is chosen and accepted")
        {
            bench.choose("controller", "Keyboard");
            bench.press("accept");
            THEN("the window closes")
            {
                CHECK(bench.closings == 1);
            }
        }
    }
    GIVEN("a controller input that refuses to open")
    {
        Bench bench;
        REQUIRE(bench.relay->accept(used, {}));
        bench.ports.refuseInput(keyboard.identifier, midi::FailureReason::refused);
        bench.open();
        bench.choose("controller", "Keyboard");
        bench.press("accept");
        THEN("the failure is written")
        {
            CHECK(bench.view->message() == "Controller input: Keyboard cannot be opened");
            CHECK(bench.closings == 0);
        }
    }
}

SCENARIO("A row of the table chooses a controller", "[RQ-STA-009][RQ-STA-013]")
{
    GIVEN("a window that is drawn")
    {
        Bench bench;
        bench.open();
        juce::Image image(juce::Image::RGB, bench.view->getWidth(), bench.view->getHeight(), true);
        juce::Graphics g(image);
        bench.view->paintEntireComponent(g, false);
        auto* const row = bench.view->controllerList(0);
        REQUIRE(row != nullptr);
        THEN("a list gives none and the controllers from 0 to 119, and its choice is kept")
        {
            CHECK(row->getNumItems() == 121);
            row->setSelectedItemIndex(1 + 74, juce::sendNotificationSync);
            CHECK(bench.view->controllerOf("a.tone.dco1.range") == 74);
            row->setSelectedItemIndex(0, juce::sendNotificationSync);
            CHECK(bench.view->controllerOf("a.tone.dco1.range") == std::nullopt);
        }
    }
}
