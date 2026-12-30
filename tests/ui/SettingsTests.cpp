// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi/SimulatedPorts.hpp"
#include "plugin/MidiSettings.hpp"
#include "plugin/Processor.hpp"
#include "plugin/SessionRelay.hpp"
#include "plugin/SettingsFile.hpp"
#include "plugin/ui/ApplicationContent.hpp"
#include "plugin/ui/Canvas.hpp"
#include "plugin/ui/ConnectionMenu.hpp"
#include "plugin/ui/EditorWindow.hpp"
#include "plugin/ui/MainMenu.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <chrono>
#include <memory>
#include <string>
#include <thread>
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
const midi::PortInfo output{"out-1", "Entr\xC3\xA9"
                                     "e \xC3\xA0 l'\xC3\xA9tage"};
/// Settings that differ from the initial ones in every value (RQ-STA-003).
const MidiSettings chosen{input, output, 12, Transport::nrpn, 50ms};

/// Folder of one test, deleted with it: the file of the user is never used (RQ-STA-003). Its name is its own, since tests run
/// side by side.
struct Folder
{
    const juce::File folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                  .getChildFile("superjx-settings-test-" + juce::Uuid().toString());
    const juce::File file = folder.getChildFile("SuperJX").getChildFile("settings.json");

    Folder() { REQUIRE(folder.createDirectory().wasOk()); }
    Folder(const Folder&) = delete;
    Folder& operator=(const Folder&) = delete;
    ~Folder() { folder.deleteRecursively(); }

    /// Writes the file as a user or a fault would (RQ-STA-004).
    void write(const std::string& text) const
    {
        REQUIRE(file.getParentDirectory().createDirectory().wasOk());
        REQUIRE(file.replaceWithData(text.data(), text.size()));
    }

    [[nodiscard]] std::string text() const { return file.loadFileAsString().toStdString(); }
};

/// One run of the application, without its window: ports of the system, relay and keeper of the file (RQ-STA-003).
struct Run
{
    midi::SimulatedPorts ports;
    std::unique_ptr<SessionRelay> relay;
    std::vector<juce::String> reports;
    std::unique_ptr<SettingsKeeper> keeper;

    explicit Run(const std::vector<midi::PortInfo>& inputs = {input},
                 const std::vector<midi::PortInfo>& outputs = {output})
    {
        for (const auto& port : inputs)
            ports.addInput(port);
        for (const auto& port : outputs)
            ports.addOutput(port);
        relay = std::make_unique<SessionRelay>(jx10::ParameterSet::vecoven3(), ports);
    }

    /// Starts as the application does (RQ-STA-003).
    void start(const juce::File& file)
    {
        keeper = std::make_unique<SettingsKeeper>(*relay, file,
                                                  [this](const juce::String& fault) { reports.push_back(fault); });
    }
};

/// Settings saved in the file, as the next start reads them (RQ-STA-003).
MidiSettings savedIn(const juce::File& file)
{
    const auto loaded = SettingsFile(file).load();
    REQUIRE(loaded.refusal.empty());
    return loaded.settings;
}

/// Choice of an item of a menu or of its submenus, the last one of this text (RQ-STA-003).
void choose(const juce::PopupMenu& menu, const juce::String& text)
{
    std::function<void()> action;
    juce::PopupMenu::MenuItemIterator iterator(menu, true);
    while (iterator.next())
        if (iterator.getItem().text == text && iterator.getItem().action)
            action = iterator.getItem().action;
    REQUIRE(action);
    action();
}

/// Window size that does nothing (RQ-STA-016).
struct NoSize final : WindowSize
{
    bool hasSize(int) const override { return false; }
    bool fits(int) const override { return true; }
    void chooseSize(int) override {}
};

/// Submenu MIDI of the menu bar (RQ-STA-016).
juce::PopupMenu midiMenu(SessionRelay& relay)
{
    NoSize size;
    MainMenu menu(relay, size);
    return menu.getMenuForIndex(0, {});
}

juce::String name(const midi::PortInfo& port)
{
    return juce::String::fromUTF8(port.name.c_str());
}

} // namespace

SCENARIO("The choice of the confirmation is kept between two runs", "[RQ-SYC-006][DEC-SYC-005]")
{
    GIVEN("the confirmation turned off during a first run")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const Folder folder;
        {
            Run first;
            first.start(folder.file);
            first.relay->chooseLossConfirmation(false);
        }
        WHEN("a second run starts")
        {
            Run second;
            second.start(folder.file);
            THEN("it is still off")
            {
                CHECK_FALSE(second.relay->confirmsLoss());
            }
        }
    }
}

SCENARIO("The settings are kept between two runs", "[RQ-STA-003][DEC-STA-004]")
{
    GIVEN("settings chosen during a first run, which ends without any other step")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const Folder folder;
        {
            Run first;
            first.start(folder.file);
            first.relay->choosePort(PortDirection::input, input.identifier);
            first.relay->choosePort(PortDirection::output, output.identifier);
            REQUIRE(first.relay->chooseChannel(chosen.channel));
            first.relay->chooseTransport(chosen.transport);
            first.relay->chooseDelay(chosen.delay);
            CHECK(first.reports.empty());
        }
        WHEN("a second run starts")
        {
            Run second;
            second.start(folder.file);
            THEN("the same ports are open, the other settings are the same, and nothing is sent")
            {
                CHECK(second.relay->settings() == chosen);
                CHECK(second.relay->session().input() == input);
                CHECK(second.relay->session().output() == output);
                CHECK(second.relay->session().channel() == chosen.channel);
                CHECK(second.relay->session().transport() == chosen.transport);
                CHECK(second.relay->session().delay() == chosen.delay);
                CHECK(second.reports.empty());
                std::this_thread::sleep_for(100ms); // lets the sending thread do what it should not
                CHECK(second.ports.sent(output.identifier).empty());
            }
        }
        WHEN("the window is opened after the restoration")
        {
            Run second;
            second.start(folder.file);
            Processor processor;
            EditorWindow window(processor, *second.relay);
            THEN("it shows the restored settings, and what NRPN cannot send")
            {
                CHECK(window.content().connection().transportKey(Transport::nrpn).isLit());
                for (const auto& control : window.content().controls(editor::Target::patch))
                    CHECK_FALSE(control->isAvailable());
            }
        }
    }
}

SCENARIO("Each way to choose a setting saves it at once", "[RQ-STA-003][RQ-STA-016][RQ-GUI-014][RQ-GUI-018]")
{
    GIVEN("a run without any file")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const Folder folder;
        Run run;
        run.start(folder.file);
        CHECK_FALSE(folder.file.exists());
        auto& relay = *run.relay;

        WHEN("the menu bar is used")
        {
            THEN("each choice is in the file")
            {
                choose(midiMenu(relay), input.name);
                CHECK(savedIn(folder.file).input == input);
                choose(midiMenu(relay), name(output));
                CHECK(savedIn(folder.file).output == output);
                choose(midiMenu(relay), "12");
                CHECK(savedIn(folder.file).channel == 12);
                choose(midiMenu(relay), "NRPN");
                CHECK(savedIn(folder.file).transport == Transport::nrpn);
                choose(midiMenu(relay), "100 ms");
                CHECK(savedIn(folder.file).delay == midi::Duration{100ms});
            }
        }
        WHEN("the menu of the connection state is used")
        {
            THEN("each choice is in the file, None included")
            {
                choose(connectionMenu(relay), name(output));
                CHECK(savedIn(folder.file).output == output);
                choose(connectionMenu(relay), "3");
                CHECK(savedIn(folder.file).channel == 3);
                choose(connectionMenu(relay), "None"); // the last one is that of the output
                CHECK_FALSE(savedIn(folder.file).output.has_value());
            }
        }
        WHEN("the keys of the transport are used")
        {
            Processor processor;
            EditorWindow window(processor, relay);
            window.content().connection().transportKey(Transport::nrpn).onClick();
            THEN("the choice is in the file")
            {
                CHECK(savedIn(folder.file).transport == Transport::nrpn);
            }
        }
        WHEN("None is chosen for a saved port, then the application starts again")
        {
            relay.choosePort(PortDirection::output, output.identifier);
            relay.closePort(PortDirection::output);
            Run second;
            second.start(folder.file);
            THEN("no port is open on this side")
            {
                CHECK_FALSE(second.relay->session().output().has_value());
                CHECK(second.relay->portState(PortDirection::output).status == PortStatus::notChosen);
            }
        }
    }
}

SCENARIO("A failure or an unplugged port does not change the saved choice", "[RQ-STA-003][RQ-MID-010][RQ-GUI-012]")
{
    GIVEN("a run with an open output")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const Folder folder;
        Run run;
        run.start(folder.file);
        run.relay->choosePort(PortDirection::output, output.identifier);
        const auto before = folder.text();

        WHEN("the output is unplugged")
        {
            run.ports.removeOutput(output.identifier);
            THEN("it has failed, the file is as it was and the next choice keeps the port")
            {
                CHECK(run.relay->portState(PortDirection::output).status == PortStatus::failed);
                CHECK(folder.text() == before);
                REQUIRE(run.relay->chooseChannel(2));
                CHECK(savedIn(folder.file).output == output);
            }
        }
    }
    GIVEN("a saved input that is missing")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const Folder folder;
        REQUIRE(SettingsFile(folder.file).save(chosen));
        const auto before = folder.text();
        Run run({}, {output});

        WHEN("the application starts")
        {
            run.start(folder.file);
            THEN("its name is shown as failed, the output is open and the choice is kept")
            {
                CHECK(run.relay->portState(PortDirection::input) == PortState{PortStatus::failed, input});
                CHECK(run.relay->session().output() == output);
                CHECK(folder.text() == before);
                REQUIRE(run.relay->chooseChannel(2));
                CHECK(savedIn(folder.file).input == input);
            }
        }
    }
    GIVEN("a saved output that the system refuses")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const Folder folder;
        REQUIRE(SettingsFile(folder.file).save(chosen));
        Run run;
        run.ports.refuseOutput(output.identifier, midi::FailureReason::refused);
        run.start(folder.file);
        THEN("it has failed and stays chosen")
        {
            CHECK(run.relay->portState(PortDirection::output) == PortState{PortStatus::failed, output});
            CHECK(run.relay->settings().output == output);
        }
    }
}

SCENARIO("A port whose identifier has gone is found by its name", "[RQ-STA-003]")
{
    GIVEN("a saved output whose identifier no longer exists")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const Folder folder;
        REQUIRE(SettingsFile(folder.file).save(chosen));
        const midi::PortInfo moved{"out-9", output.name};
        const midi::PortInfo twin{"out-10", output.name};

        WHEN("one port has its name")
        {
            Run run({input}, {moved});
            run.start(folder.file);
            THEN("this port is opened")
            {
                CHECK(run.relay->session().output() == moved);
                CHECK(run.relay->settings().output == moved);
            }
        }
        WHEN("several ports have its name")
        {
            Run run({input}, {moved, twin});
            run.start(folder.file);
            THEN("none is opened, and the saved port has failed")
            {
                CHECK_FALSE(run.relay->session().output().has_value());
                CHECK(run.relay->portState(PortDirection::output) == PortState{PortStatus::failed, output});
                CHECK(run.relay->settings().output == output);
            }
        }
        WHEN("no port has its name")
        {
            Run run({input}, {{"out-9", "Other"}});
            run.start(folder.file);
            THEN("none is opened, and the saved port has failed")
            {
                CHECK_FALSE(run.relay->session().output().has_value());
                CHECK(run.relay->portState(PortDirection::output) == PortState{PortStatus::failed, output});
            }
        }
    }
}

SCENARIO("The settings have a JSON text with the number of its format", "[RQ-STA-003][RQ-STA-004][DEC-STA-004]")
{
    GIVEN("settings with a port name with accents, and initial settings")
    {
        THEN("their text gives them back")
        {
            for (const auto& settings : {chosen, MidiSettings{}, MidiSettings{std::nullopt, std::nullopt, 1, Transport::sysEx, 10ms}})
            {
                const auto result = midiSettingsFromJson(toJson(settings));
                REQUIRE(std::holds_alternative<MidiSettings>(result));
                CHECK(std::get<MidiSettings>(result) == settings);
            }
        }
    }
    GIVEN("a text with one fault")
    {
        const std::string valid = R"({"format":1,"input":null,"output":{"identifier":"a","name":"b"},)"
                                  R"("channel":2,"transport":"nrpn","delayMs":30})";
        REQUIRE(std::holds_alternative<MidiSettings>(midiSettingsFromJson(valid)));
        const auto replaced = [&valid](const std::string& from, const std::string& to)
        { return std::string{valid}.replace(valid.find(from), from.size(), to); };
        const auto text = GENERATE_COPY(
            std::string{}, std::string{"[1]"}, valid.substr(0, valid.size() / 2), valid + "x", valid + valid,
            replaced("\"format\":1", "\"format\":2"), replaced("\"format\":1", "\"format\":0"),
            replaced("\"format\":1,", ""), replaced("\"channel\":2", "\"channel\":17"),
            replaced("\"channel\":2", "\"channel\":0"), replaced("\"channel\":2", "\"channel\":\"2\""),
            replaced("\"channel\":2", "\"channel\":2.5"), replaced("nrpn", "midi"), replaced("\"nrpn\"", "1"),
            replaced("\"delayMs\":30", "\"delayMs\":-1"), replaced("\"delayMs\":30", "\"delayMs\":9"),
            replaced("\"delayMs\":30", "\"delayMs\":1001"), replaced("\"delayMs\":30", "\"delayMs\":99999999999"),
            replaced("\"input\":null,", ""), replaced("\"input\":null", "\"input\":3"),
            replaced("\"identifier\":\"a\"", "\"identifier\":\"\""), replaced("\"name\":\"b\"", "\"name\":4"),
            replaced("\"b\"", "\"\xFF\""));
        CAPTURE(text);
        THEN("it is refused as a whole, with a reason")
        {
            const auto result = midiSettingsFromJson(text);
            REQUIRE(std::holds_alternative<SettingsRefusal>(result));
            CHECK_FALSE(std::get<SettingsRefusal>(result).reason.empty());
        }
    }
}

SCENARIO("Without readable settings the application starts with the initial ones", "[RQ-STA-004]")
{
    GIVEN("no settings file")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const Folder folder;
        Run run;
        run.start(folder.file);
        THEN("the values are the initial ones, without any message nor file")
        {
            CHECK(run.relay->settings() == MidiSettings{});
            CHECK(run.reports.empty());
            CHECK_FALSE(folder.file.exists());
        }
    }
    GIVEN("a file cut, with a bad channel, with an unknown transport or of a later format")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const Folder folder;
        const auto valid = toJson(chosen);
        const auto replaced = [&valid](const std::string& from, const std::string& to)
        { return std::string{valid}.replace(valid.find(from), from.size(), to); };
        const auto text = GENERATE_COPY(valid.substr(0, valid.size() / 2), replaced("12", "17"),
                                        replaced("\"nrpn\"", "\"other\""), replaced("\"format\": 1", "\"format\": 2"));
        folder.write(text);
        Run run;
        run.start(folder.file);
        THEN("the values are the initial ones, no port is open, the reason is told and the file is not changed")
        {
            CHECK(run.relay->settings() == MidiSettings{});
            CHECK_FALSE(run.relay->session().input().has_value());
            CHECK_FALSE(run.relay->session().output().has_value());
            REQUIRE(run.reports.size() == 1);
            CHECK(run.reports.front().startsWith("The saved settings were not restored: "));
            CHECK(folder.text() == text);
            REQUIRE(run.relay->chooseChannel(4));
            CHECK(savedIn(folder.file).channel == 4);
        }
    }
    GIVEN("a folder that cannot be written")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const Folder folder;
        const auto blocked = folder.folder.getChildFile("blocked");
        REQUIRE(blocked.replaceWithText("a file where the folder should be"));
        Run run;
        run.start(blocked.getChildFile("settings.json"));
        WHEN("two settings are chosen")
        {
            REQUIRE(run.relay->chooseChannel(4));
            run.relay->chooseTransport(Transport::nrpn);
            THEN("they are applied, and the failure is told once")
            {
                CHECK(run.relay->session().channel() == 4);
                CHECK(run.relay->session().transport() == Transport::nrpn);
                REQUIRE(run.reports.size() == 1);
                CHECK(run.reports.front().startsWith("The settings cannot be saved in "));
            }
        }
    }
}

SCENARIO("The size of the window is kept beside the MIDI settings", "[RQ-STA-019][DEC-STA-006]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const Folder folder;

    GIVEN("a first run whose window follows the choices of the user")
    {
        const auto large = [] { return juce::Rectangle<int>{0, 0, 4000, 3000}; };
        const int chosenWidth = 1600;
        {
            Run first;
            first.start(folder.file);
            CHECK_FALSE(first.keeper->windowWidth().has_value());
            Processor processor;
            ApplicationContent content(processor, large);
            content.onWidthChange([&first](int width) { first.keeper->chooseWindowWidth(width); });
            choose(content.menu().getMenuForIndex(1, {}), "125 %");
            CHECK(first.keeper->windowWidth() == 1800);
            content.editor().setBoundsConstrained(content.editor().getBounds().withWidth(chosenWidth));
            CHECK_FALSE(folder.file.exists()); // the size can still change
        }
        WHEN("a second run starts, on the same screen")
        {
            Run second;
            second.start(folder.file);
            Processor processor;
            ApplicationContent content(processor, large);
            REQUIRE(second.keeper->windowWidth() == chosenWidth);
            content.restoreWidth(chosenWidth);
            THEN("the canvas has the width of the corner, in its proportions, and the MIDI settings are the initial ones")
            {
                CHECK(content.editor().getWidth() == chosenWidth);
                CHECK(content.editor().getHeight() == 942);
                CHECK(content.getHeight() == 942 + content.barHeight());
                CHECK(second.relay->settings() == MidiSettings{});
                CHECK(second.reports.empty());
            }
        }
    }
    GIVEN("a size that has just been chosen")
    {
        Run run;
        run.start(folder.file);
        run.keeper->chooseWindowWidth(1800);
        WHEN("one second passes, without any other change nor end of the program")
        {
            // Without the loop of JUCE, which returned at once on macOS
            for (const auto end = std::chrono::steady_clock::now() + 1s; std::chrono::steady_clock::now() < end;)
            {
                std::this_thread::sleep_for(10ms);
                juce::Timer::callPendingTimersSynchronously();
            }
            THEN("it is in the file, and a MIDI choice keeps it")
            {
                CHECK(SettingsFile(folder.file).load().windowWidth == 1800);
                REQUIRE(run.relay->chooseChannel(5));
                CHECK(SettingsFile(folder.file).load().windowWidth == 1800);
                CHECK(savedIn(folder.file).channel == 5);
            }
        }
    }
    GIVEN("a saved size that the screen cannot hold")
    {
        REQUIRE(SettingsFile(folder.file).save(chosen, 2880));
        const auto before = folder.text();
        const auto screen = GENERATE(juce::Rectangle<int>{0, 0, 1920, 1000}, juce::Rectangle<int>{0, 0, 1500, 3000},
                                     juce::Rectangle<int>{0, 0, 800, 600});
        CAPTURE(screen.getWidth());
        {
            Run run;
            run.start(folder.file);
            Processor processor;
            ApplicationContent content(processor, [screen] { return screen; });
            content.onWidthChange([&run](int width) { run.keeper->chooseWindowWidth(width); });
            content.restoreWidth(*run.keeper->windowWidth());
            THEN("the window is reduced to the screen, but not below the smallest size, and the choice is kept")
            {
                const int smallest = 1080;
                CHECK(content.editor().getWidth() >= smallest);
                if (screen.getWidth() > smallest)
                    CHECK(screen.contains(content.getLocalBounds()));
                else
                    CHECK(content.editor().getWidth() == smallest);
                CHECK(run.keeper->windowWidth() == 2880);
            }
        }
        CHECK(folder.text() == before);
    }
    GIVEN("a file whose size is not one of the canvas")
    {
        REQUIRE(SettingsFile(folder.file).save(chosen, 1440));
        const auto valid = folder.text();
        const auto wrong = GENERATE("1079", "2881", "-1", "\"1440\"", "null", "1440.5", "99999999999");
        CAPTURE(wrong);
        folder.write(std::string{valid}.replace(valid.find("1440"), 4, wrong));
        THEN("it is refused as a whole, with a reason")
        {
            Run run;
            run.start(folder.file);
            CHECK(run.relay->settings() == MidiSettings{});
            CHECK_FALSE(run.keeper->windowWidth().has_value());
            CHECK(run.reports.size() == 1);
        }
    }
    GIVEN("a file written before the size was kept")
    {
        folder.write(toJson(chosen));
        THEN("the MIDI settings are read, without any size")
        {
            const auto loaded = SettingsFile(folder.file).load();
            CHECK(loaded.refusal.empty());
            CHECK(loaded.settings == chosen);
            CHECK_FALSE(loaded.windowWidth.has_value());
        }
    }
}

SCENARIO("A hosted plugin restores no settings", "[RQ-STA-018][DEC-STA-005]")
{
    GIVEN("a plugin")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        auto processor = std::make_unique<Processor>();
        WHEN("its window is shown, then both are deleted")
        {
            std::unique_ptr<juce::AudioProcessorEditor> editor{processor->createEditorAndMakeActive()};
            editor.reset();
            THEN("it has chosen no port and no setting")
            {
                auto& relay = processor->sessionRelay();
                CHECK(relay.settings() == MidiSettings{});
                CHECK(relay.portState(PortDirection::input).status == PortStatus::notChosen);
                CHECK(relay.portState(PortDirection::output).status == PortStatus::notChosen);
            }
        }
    }
}

SCENARIO("The settings of the controller are kept beside the others", "[RQ-STA-003][RQ-STA-004][RQ-STA-018][DEC-STA-013]")
{
    const midi::PortInfo keyboard{"in-2", "Keyboard"};
    const ControllerSettings controller{keyboard, 3, true, {{"a.tone.vcf.cutoff", 20}, {"patch.common.keyMode", 0}}};
    GIVEN("settings accepted in a first run")
    {
        const Folder folder;
        Run first({input, keyboard});
        first.start(folder.file);
        REQUIRE(first.relay->accept(chosen, controller));
        WHEN("the application starts again")
        {
            Run second({input, keyboard});
            second.start(folder.file);
            THEN("they are the same, the port is open, and nothing was sent")
            {
                CHECK(second.reports.empty());
                CHECK(second.relay->controllerSettings() == controller);
                CHECK(second.relay->settings() == chosen);
                CHECK(second.ports.isInputOpen(keyboard.identifier));
                CHECK(second.ports.sent(output.identifier).empty());
            }
        }
        WHEN("no controller setting is left")
        {
            REQUIRE(first.relay->accept(chosen, {}));
            THEN("the file has no such part")
            {
                CHECK(folder.text().find("controller") == std::string::npos);
            }
        }
    }
    GIVEN("a file whose part of the controller has a fault")
    {
        const Folder folder;
        {
            Run first({input, keyboard});
            first.start(folder.file);
            REQUIRE(first.relay->accept(chosen, controller));
        }
        const auto [from, to] = GENERATE(table<std::string, std::string>({{"a.tone.vcf.cutoff", "a.tone.vcf.unknown"},
                                                                          {"\"a.tone.vcf.cutoff\": 20", "\"a.tone.vcf.cutoff\": 120"},
                                                                          {"\"playingChannel\": 3", "\"playingChannel\": 17"},
                                                                          {"\"releasesNotes\": true", "\"releasesNotes\": 4"},
                                                                          {"\"in-2\"", "7"}}));
        auto text = folder.text();
        const auto place = text.find(from);
        REQUIRE(place != std::string::npos);
        folder.write(text.replace(place, from.size(), to));
        Run second({input, keyboard});
        second.start(folder.file);
        THEN("it is refused as a whole, with the reason")
        {
            CHECK(second.reports.size() == 1);
            CHECK(second.relay->settings() == MidiSettings{});
            CHECK(second.relay->controllerSettings() == ControllerSettings{});
        }
    }
}

SCENARIO("The menus tell what the controller input prevents", "[RQ-STA-001][RQ-STA-002][RQ-MID-010]")
{
    const midi::PortInfo keyboard{"in-2", "Keyboard"};
    GIVEN("a controller input in use")
    {
        Run run({input, keyboard});
        REQUIRE(run.relay->accept({}, {keyboard, {}, false, {}}));
        THEN("its port is listed for the synthesizer input, and cannot be chosen")
        {
            juce::PopupMenu ports;
            addPortChoices(ports, *run.relay, PortDirection::input);
            juce::PopupMenu::MenuItemIterator iterator(ports);
            int found = 0;
            while (iterator.next())
                if (iterator.getItem().text == "Keyboard - used by the controller")
                {
                    ++found;
                    CHECK_FALSE(iterator.getItem().isEnabled);
                }
            CHECK(found == 1);
        }
        WHEN("it disappears")
        {
            run.ports.removeInput(keyboard.identifier);
            THEN("the menu of the connection state tells it")
            {
                const auto menu = connectionMenu(*run.relay);
                juce::PopupMenu::MenuItemIterator iterator(menu);
                int found = 0;
                while (iterator.next())
                    found += iterator.getItem().text == "Controller input: Keyboard was disconnected" ? 1 : 0;
                CHECK(found == 1);
            }
        }
    }
}
