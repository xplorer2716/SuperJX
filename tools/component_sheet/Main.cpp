// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Writes the images component-sheet-75.png, -100.png and -200.png: every component of section 4 of FTR-DSN-001 in every state
// that this section lists, on the panel of the window. Then prints the time taken to draw the panel at each scale
// (TASK-DSN-007, DEC-DSN-007, DEC-DSN-010). Usage: superjx_component_sheet [folder], the current one at first. Exit code: 0 if
// the three images are written.
//
// What the user does is given to the drawing functions, or told to the components as the mouse would: no pointer nor keyboard
// is needed.
#include "design/Tokens.hpp"
#include "midi/SimulatedPorts.hpp"
#include "plugin/SessionRelay.hpp"
#include "plugin/ui/AlphaDial.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/ConnectionPanel.hpp"
#include "plugin/ui/EnvelopeDisplay.hpp"
#include "plugin/ui/Glass.hpp"
#include "plugin/ui/LfoDisplay.hpp"
#include "plugin/ui/Panel.hpp"
#include "plugin/ui/SegmentDisplay.hpp"
#include "plugin/ui/Wordmark.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace
{

using namespace superjx;
using namespace superjx::plugin::ui;
using Rectangle = juce::Rectangle<float>;

/// State of a control with its name on the sheet (RQ-DSN-005).
struct NamedState
{
    const char* name;
    ControlState state;
    bool isSelected = false;
};

constexpr std::array states{NamedState{"IDLE", {}},
                            NamedState{"HOVER", {true, true}},
                            NamedState{"PRESSED", {true, true, true}},
                            NamedState{"FOCUSED", {true, false, false, true}},
                            NamedState{"SELECTED", {}, true},
                            NamedState{"DISABLED", {false}}};

// Places on the sheet, in units of the canvas. The panel keeps its grooves, so the groups follow the areas of the window.
constexpr float leftColumn = 26;
constexpr float rightColumn = 790;
constexpr float statePitch = 105;  ///< from a state to the next one
constexpr float stateNames = 128;  ///< names of the states, above both columns
constexpr float sliderRow = 146;
constexpr float selectorRow = 280;
constexpr float singleKeyRow = 420;
constexpr float commandRow = 476;
constexpr float sectionRow = 562;
constexpr float envelopeRow = 588;
constexpr float dialRow = 146;
constexpr float nameRow = 268;
constexpr float connectionRow = 322;
constexpr float connectionPitch = 120;
constexpr float letterRow = 580;
constexpr float mainRow = 720;
constexpr float lastNameRow = 748;
constexpr float halfColumn = 320;
constexpr float nameAbove = 14; ///< from a component to its name

/// Writes the name of a state, its upper left corner being given (TASK-DSN-007).
void drawName(juce::Graphics& g, const ControlLookAndFeel& look, const juce::String& text, float x, float y, float width)
{
    look.drawCaption(g, text, {x, y, width, nameAbove}, true);
}

/// Two sliders side by side, the second one with a sign, in a state (RQ-GUI-003).
void drawSliders(juce::Graphics& g, const ControlLookAndFeel& look, float x, ControlState state)
{
    const Rectangle area{x, sliderRow, design::sizeSliderWidth, design::spaceLoose + design::sizeControlHeight};
    look.drawSlider(g, area, {"CUT", false, true, false}, 0.7F, state);
    look.drawSlider(g, area.translated(design::sizeSliderWidth, 0), {"TUNE", true, false, true}, 0.5F, state);
}

/// Four keys of a selector, one for each accent, in a state (RQ-GUI-003, RQ-DSN-006).
void drawSelector(juce::Graphics& g, const ControlLookAndFeel& look, float x, const NamedState& named)
{
    const std::array<std::pair<const char*, design::Colour>, 4> keys{{{"TONE A", design::accentToneA},
                                                                      {"TONE B", design::accentToneB},
                                                                      {"PATCH", design::accentPatch},
                                                                      {"KEYS", design::accentFunction}}};
    const Rectangle caption{x, selectorRow, design::sizeStepWidth, design::spaceLoose};
    look.drawCaption(g, "WAVE", caption.withTrimmedLeft(design::sizeLightSpace), named.state.isEnabled);
    const Rectangle first{x, caption.getBottom(), design::sizeStepWidth, design::sizeKeyPitch};
    look.drawKeyFrame(g, first.withHeight(design::sizeKeyPitch * static_cast<float>(keys.size())));
    for (std::size_t index = 0; index < keys.size(); ++index)
        look.drawKey(g, first.translated(0, design::sizeKeyPitch * static_cast<float>(index)),
                     {keys[index].first, {}, keys[index].second, LightPlace::left, named.isSelected && index == 0}, named.state);
}

/// Single key with its light, copy key beside it and link key below, in a state (RQ-GUI-003, RQ-GUI-005, RQ-GUI-006).
void drawKeys(juce::Graphics& g, const ControlLookAndFeel& look, float x, const NamedState& named)
{
    const Rectangle single{x, singleKeyRow, design::sizeToggleWidth, design::spaceLoose + design::sizeToggleHeight};
    look.drawKey(g, single, {"SYNC", {}, design::accentToneA, LightPlace::above, named.isSelected}, named.state);
    if (!named.isSelected) // a copy key has no light
        look.drawKey(g,
                     {single.getRight() + design::spaceDefault, single.getBottom() - design::sizeCopyKeyHeight,
                      design::sizeCommandKeyWidth, design::sizeCopyKeyHeight},
                     {"A", "B", design::accentTransfer, LightPlace::none, false, true}, named.state);
    look.drawKey(g, {x, commandRow, design::sizeCommandKeyWidth, design::spaceLoose + design::sizeLinkKeyHeight},
                 {"A + B", {}, design::accentFunction, LightPlace::above, named.isSelected, true}, named.state);
}

/// Tells a component that the pointer is over its first line, or double-clicks on it (RQ-DSN-005, RQ-GUI-011).
juce::MouseEvent eventOn(juce::Component& component)
{
    constexpr float firstLine = 0.35F; // in the only line of the small displays too
    const auto place = component.getLocalBounds().toFloat().getRelativePoint(firstLine, firstLine);
    return {juce::Desktop::getInstance().getMainMouseSource(), place, juce::ModifierKeys(), 0, 0, 0, 0, 0, &component, &component,
            juce::Time(), place, juce::Time(), 2, false};
}

/// Connection state on ports of its own (RQ-GUI-012).
struct Connection
{
    midi::SimulatedPorts ports;
    plugin::SessionRelay relay{jx10::ParameterSet::vecoven3(), ports};
    std::unique_ptr<ConnectionPanel> panel;

    /// Chooses both ports, or none; the ports with a reason to fail do.
    Connection(bool isChosen, bool isFailing)
    {
        const midi::PortInfo input{"in", "JX-10 IN"};
        const midi::PortInfo output{"out", "JX-10 OUT"};
        ports.addInput(input);
        ports.addOutput(output);
        if (isFailing)
        {
            ports.refuseInput(input.identifier, midi::FailureReason::alreadyUsed);
            ports.refuseOutput(output.identifier, midi::FailureReason::alreadyUsed);
        }
        if (isChosen)
        {
            relay.choosePort(editor::PortDirection::input, input.identifier);
            relay.choosePort(editor::PortDirection::output, output.identifier);
        }
        panel = std::make_unique<ConnectionPanel>(relay);
    }
};

/// The whole sheet, of the size of the window (TASK-DSN-007).
class Sheet final : public juce::Component
{
public:
    Sheet()
    {
        setSize(panel.getWidth(), panel.getHeight());
        addAndMakeVisible(panel);
        addAndMakeVisible(dial);
        addDisplays();
        addConnections();
        addEnvelopes();
        addLfos();
    }

    void paintOverChildren(juce::Graphics& g) override
    {
        for (std::size_t index = 0; index < states.size(); ++index)
        {
            const float x = leftColumn + statePitch * static_cast<float>(index);
            const auto& named = states[index];
            drawName(g, *look, named.name, x, stateNames, design::sizeStepWidth);
            if (!named.isSelected)
                drawSliders(g, *look, x, named.state);
            drawSelector(g, *look, x, named);
            drawKeys(g, *look, x, named);
        }
        drawDials(g);
        drawSections(g);
        drawReversedCopyKey(g);
        const Rectangle plate{rightColumn, letterRow, design::sizeLetterPlate, design::sizeLetterPlate};
        look->drawLetter(g, "A", plate, design::accentToneA);
        look->drawLetter(g, "B", plate.translated(0, design::sizeLetterPlate + design::spaceLoose), design::accentToneB);
        drawFocusedTransport(g);
        for (const auto& [text, area] : names)
            drawName(g, *look, text, area.getX(), area.getY() - nameAbove, area.getWidth());
    }

private:
    /// Dial in each of its states (RQ-GUI-017).
    void drawDials(juce::Graphics& g) const
    {
        float x = rightColumn;
        for (const auto& named : states)
        {
            if (named.isSelected)
                continue;
            drawName(g, *look, named.name, x, stateNames, design::sizeDialDiameter);
            look->drawDial(g, {x, dialRow, design::sizeDialDiameter, design::sizeDialDiameter}, 0, named.state);
            x += design::sizeDialDiameter + 2 * design::spaceLoose;
        }
    }

    /// Copy key whose arrow points left, idle, beside the states (RQ-GUI-006).
    void drawReversedCopyKey(juce::Graphics& g) const
    {
        const float x = leftColumn + statePitch * static_cast<float>(states.size());
        look->drawKey(g, {x, commandRow, design::sizeCommandKeyWidth, design::sizeCopyKeyHeight},
                      {"A", "B", design::accentTransfer, LightPlace::none, false, true, true}, {});
    }

    /// Title of a section in both its states (RQ-GUI-002, RQ-GUI-013).
    void drawSections(juce::Graphics& g) const
    {
        const Rectangle line{leftColumn, sectionRow, halfColumn - 2 * design::spaceLoose, design::typeLabel};
        look->drawSectionTitle(g, "ENV-1", line, true);
        look->drawSectionTitle(g, "ENV-1: NOT AVAILABLE WITH NRPN", line.translated(halfColumn, 0), false);
    }

    /// The keyboard goes to the keys of the transport, not to the display (RQ-GUI-018).
    void drawFocusedTransport(juce::Graphics& g) const
    {
        auto& connection = *connections.back()->panel;
        const auto area = getLocalArea(&connection, connection.transportKey(editor::Transport::sysEx).getBounds());
        look->drawKey(g, area.toFloat(), {"SYSEX", {}, design::accentFunction, LightPlace::left, true}, {true, false, false, true});
    }

    /// Main display and names of the Tones: idle, under the pointer, while a name is typed, and unavailable (RQ-GUI-008,
    /// RQ-GUI-011).
    void addDisplays()
    {
        const auto add = [this](DisplayKind kind, const char* text, const char* name, float x, float y) -> SegmentDisplay&
        {
            auto& display = *displays.emplace_back(std::make_unique<SegmentDisplay>(kind));
            display.setLine(0, text);
            display.setTopLeftPosition(juce::Point<float>{x, y}.toInt());
            addAndMakeVisible(display);
            if (*name != '\0')
                names.emplace_back(name, display.getBounds().toFloat());
            return display;
        };
        const auto type = [](SegmentDisplay& display, const char* text)
        {
            constexpr std::size_t greatestLength = 10;
            display.allowEntry(greatestLength, [](const std::string&) {});
            display.mouseDoubleClick(eventOn(display));
            for (const char* letter = text; *letter != '\0'; ++letter)
                static_cast<void>(display.keyPressed(juce::KeyPress(*letter, {}, static_cast<juce::juce_wchar>(*letter))));
        };
        auto& main = add(DisplayKind::main, "STEREO POLYSYNTH 2", "", design::layoutDisplayInset, design::layoutDisplayOffset);
        main.setLine(1, "B DCO1 LFO MOD DEPTH          80");
        type(add(DisplayKind::main, "", "MAIN DISPLAY, FOCUSED", leftColumn, mainRow), "STEREO PO");
        const float left = static_cast<float>(getWidth() - main.getWidth()) - leftColumn;
        auto& unavailable = add(DisplayKind::main, "STEREO POLYSYNTH 2", "MAIN DISPLAY, DISABLED", left, mainRow);
        unavailable.setEnabled(false);

        const float pitch = static_cast<float>(add(DisplayKind::toneName, "SOFT BRASS", "IDLE", rightColumn, nameRow).getWidth()) +
                            design::spaceDefault;
        auto& hovered = add(DisplayKind::toneName, "SOFT BRASS", "HOVER", rightColumn + pitch, nameRow);
        hovered.mouseEnter(eventOn(hovered));
        type(add(DisplayKind::toneName, "", "FOCUSED", rightColumn + 2 * pitch, nameRow), "WARM");
        add(DisplayKind::toneName, "SOFT BRASS", "DISABLED", static_cast<float>(getWidth()) / 2 - pitch / 2, lastNameRow).setEnabled(false);
    }

    /// Connection state: idle without and with its ports, failed, and under the pointer with a focused key (RQ-GUI-012).
    void addConnections()
    {
        for (const auto& [isChosen, isFailing] : {std::pair{false, false}, {true, false}, {true, true}, {true, false}})
        {
            const auto index = connections.size();
            auto& connection = *connections.emplace_back(std::make_unique<Connection>(isChosen, isFailing))->panel;
            connection.setTopLeftPosition(juce::Point<float>{rightColumn + halfColumn * static_cast<float>(index % 2),
                                                             connectionRow + connectionPitch * static_cast<float>(index / 2)}
                                              .toInt());
            addAndMakeVisible(connection);
        }
        auto& hovered = *connections.back()->panel->getChildComponent(0); // its display
        hovered.mouseEnter(eventOn(hovered));
    }

    /// Envelopes, available and not (RQ-GUI-004).
    void addEnvelopes()
    {
        constexpr float width = 154; // that of ENV-1
        for (const bool isAvailable : {true, false})
        {
            auto& envelope = *envelopes.emplace_back(std::make_unique<EnvelopeDisplay>());
            const Rectangle area{leftColumn + (isAvailable ? 0 : halfColumn), envelopeRow, width, design::sizeEnvelopeHeight};
            envelope.setBounds(area.toNearestInt());
            envelope.show({0.3F, 0.5F, 0.6F, 0.4F});
            envelope.setEnabled(isAvailable);
            addAndMakeVisible(envelope);
        }
    }

    /// LFOs right of the envelopes, one for each wave, then an unavailable one (RQ-GUI-019).
    void addLfos()
    {
        constexpr float width = 120; // about that of the LFO section
        constexpr float pitch = 132;
        constexpr float besideLetters = 40; // the letters of the Tones are at the start of the column
        constexpr std::array<std::pair<LfoValues, bool>, 4> shown{{{{LfoWave::triangle, 0.6F, 0.4F}, true},
                                                                   {{LfoWave::square, 0, 0.3F}, true},
                                                                   {{LfoWave::random, 0.3F, 0.6F}, true},
                                                                   {{LfoWave::triangle, 0.6F, 0.4F}, false}}};
        for (std::size_t index = 0; index < shown.size(); ++index)
        {
            const auto& [values, isAvailable] = shown[index];
            auto& lfo = *lfos.emplace_back(std::make_unique<LfoDisplay>());
            const Rectangle area{rightColumn + besideLetters + pitch * static_cast<float>(index), envelopeRow, width,
                                 design::sizeEnvelopeHeight};
            lfo.setBounds(area.toNearestInt());
            lfo.show(values);
            lfo.setEnabled(isAvailable);
            addAndMakeVisible(lfo);
        }
    }

    /// What never changes, in the image of the panel (DEC-DSN-010).
    void drawMarks(juce::Graphics& g) const
    {
        drawWordmark(g);
        dial.paintSurroundings(g);
        for (const auto& display : displays)
            display->paintSurroundings(g);
        for (const auto& envelope : envelopes)
            drawLineBelow(g, envelope->getBounds().toFloat());
        for (const auto& lfo : lfos)
            drawLineBelow(g, lfo->getBounds().toFloat());
    }

    juce::SharedResourcePointer<ControlLookAndFeel> look;
    AlphaDial dial; // at its place in the window, with its name
    Panel panel{[this](juce::Graphics& g) { drawMarks(g); }};
    std::vector<std::unique_ptr<SegmentDisplay>> displays;
    std::vector<std::unique_ptr<Connection>> connections;
    std::vector<std::unique_ptr<EnvelopeDisplay>> envelopes;
    std::vector<std::unique_ptr<LfoDisplay>> lfos;
    std::vector<std::pair<juce::String, Rectangle>> names;
};

/// Writes an image as PNG in place of the earlier file; false if it cannot (TASK-DSN-007).
bool write(const juce::Image& image, const juce::File& file)
{
    static_cast<void>(file.deleteFile());
    juce::FileOutputStream stream(file);
    return stream.openedOk() && juce::PNGImageFormat().writeImageToStream(image, stream);
}

/// Median time to draw the panel of the window at a scale, in milliseconds (DEC-DSN-010).
double panelTime(float scale)
{
    constexpr std::size_t count = 5;
    std::array<double, count> times{};
    for (auto& time : times)
    {
        Panel panel([](juce::Graphics& g) { drawWordmark(g); });
        const auto start = std::chrono::steady_clock::now();
        static_cast<void>(panel.imageAt(scale));
        time = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    }
    std::ranges::sort(times);
    return times[count / 2];
}

} // namespace

int main(int argumentCount, char** arguments)
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const auto current = juce::File::getCurrentWorkingDirectory();
    const auto folder = argumentCount > 1 ? current.getChildFile(juce::String::fromUTF8(arguments[1])) : current;
    Sheet sheet;
    bool isWritten = true;
    for (const float scale : {design::canvasScaleMinimum, 1.0F, design::canvasScaleMaximum})
    {
        const int percent = juce::roundToInt(100 * scale);
        const auto file = folder.getChildFile("component-sheet-" + juce::String(percent) + ".png");
        if (!write(sheet.createComponentSnapshot(sheet.getLocalBounds(), true, scale), file))
        {
            std::cerr << "cannot write " << file.getFullPathName() << '\n';
            isWritten = false;
        }
        std::cout << percent << " %: panel drawn in " << panelTime(scale) << " ms\n";
    }
    return isWritten ? 0 : 1;
}
