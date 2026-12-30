// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Writes the pictures of the user manual that show the MIDI ports: the lines of the ports, their menu in both modes and the window of
// the settings, drawn by the components of the program with ports that do not exist (RQ-DOC-009, TASK-DOC-011).
// Usage: superjx_manual_pictures [folder], the current one at first. Exit code: 0 if every picture is written.
//
// No pointer, no MIDI device and no screen is needed.
#include "design/Tokens.hpp"
#include "midi/SimulatedPorts.hpp"
#include "plugin/SessionRelay.hpp"
#include "plugin/ui/Canvas.hpp"
#include "plugin/ui/ConnectionPanel.hpp"
#include "plugin/ui/SettingsView.hpp"

#include <iostream>
#include <vector>

namespace
{

using namespace superjx;
using namespace superjx::plugin::ui;
using editor::Transport;

// Names that Windows gives to the ports of an RME Babyface and of a Novation ReMOTE SL
const midi::PortInfo interfaceInput{"in-1", "Babyface Midi Port 1"};
const midi::PortInfo interfaceOutput{"out-2", "Babyface Midi Port 1"};
const midi::PortInfo keyboardInput{"in-2", "ReMOTE SL"};
const std::vector<midi::PortInfo> inputs{interfaceInput, keyboardInput, {"in-3", "MIDIIN2 (ReMOTE SL)"}, {"in-4", "MIDIIN3 (ReMOTE SL)"}};
const std::vector<midi::PortInfo> outputs{{"out-1", "Microsoft GS Wavetable Synth"}, interfaceOutput, {"out-3", "ReMOTE SL"},
                                          {"out-4", "MIDIOUT2 (ReMOTE SL)"}, {"out-5", "MIDIOUT3 (ReMOTE SL)"}};
constexpr float pictureScale = 2;

/// Which program is shown, and whether its ports are open (RQ-DOC-009).
struct Mode
{
    bool isStandalone = false;
    bool isFailing = false;
};

/// Program on the ports of an interface and of a keyboard (RQ-DOC-009).
struct Program
{
    midi::SimulatedPorts ports;
    plugin::SessionRelay relay{jx10::ParameterSet::vecoven3(), ports};

    explicit Program(Mode mode)
    {
        for (const auto& port : inputs)
            ports.addInput(port);
        for (const auto& port : outputs)
            ports.addOutput(port);
        if (mode.isStandalone)
            relay.offerController();
        if (mode.isFailing)
        {
            ports.refuseInput(interfaceInput.identifier, midi::FailureReason::refused);
            ports.refuseOutput(interfaceOutput.identifier, midi::FailureReason::refused);
        }
        plugin::ControllerSettings controller;
        if (mode.isStandalone)
        {
            controller.port = keyboardInput;
            controller.assignments = {{"a.tone.vcf.cutoff", 74}, {"a.tone.vcf.resonance", 71}};
        }
        juce::ignoreUnused(relay.accept({interfaceInput, interfaceOutput, 1, Transport::sysEx, midi::defaultDelay}, controller));
    }
};

/// Writes an image as PNG in place of the earlier file; tells it if it cannot (RQ-DOC-009).
bool write(const juce::Image& image, const juce::File& file)
{
    juce::ignoreUnused(file.deleteFile());
    juce::FileOutputStream stream(file);
    if (stream.openedOk() && juce::PNGImageFormat().writeImageToStream(image, stream))
        return true;
    std::cerr << "cannot write " << file.getFullPathName() << '\n';
    return false;
}

/// Lines of the ports, alone or with their menu open below them (RQ-DOC-009).
juce::Image portsOf(Mode mode, bool hasMenu)
{
    Program program(mode);
    Canvas canvas(program.relay);
    auto& connection = canvas.connection();
    auto area = connection.getBounds().expanded(static_cast<int>(design::spaceDefault), 0);
    if (hasMenu)
    {
        connection.menu().showMenuAsync(connection.menuOptions());
        area = area.getUnion(canvas.getChildComponent(canvas.getNumChildComponents() - 1)->getBounds());
        area = area.expanded(static_cast<int>(design::spaceDefault)).getIntersection(canvas.getLocalBounds());
    }
    auto picture = canvas.createComponentSnapshot(area, true, pictureScale);
    juce::PopupMenu::dismissAllActiveMenus();
    return picture;
}

/// Window of the settings of the standalone program (RQ-DOC-009).
juce::Image settings()
{
    Program program({true, false});
    SettingsView view(program.relay, [] {});
    return view.createComponentSnapshot(view.getLocalBounds(), true, pictureScale);
}

} // namespace

int main(int argumentCount, char** arguments)
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const auto current = juce::File::getCurrentWorkingDirectory();
    const auto folder = argumentCount > 1 ? current.getChildFile(juce::String::fromUTF8(arguments[1])) : current;
    bool isWritten = write(portsOf({true, false}, false), folder.getChildFile("midi-lines.png"));
    isWritten = write(portsOf({true, false}, true), folder.getChildFile("menu-standalone.png")) && isWritten;
    isWritten = write(portsOf({false, false}, true), folder.getChildFile("menu-plugin.png")) && isWritten;
    isWritten = write(portsOf({false, true}, false), folder.getChildFile("ports-failed.png")) && isWritten;
    isWritten = write(settings(), folder.getChildFile("settings.png")) && isWritten;
    return isWritten ? 0 : 1;
}
