// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Canvas.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/NumberMenu.hpp"
#include "plugin/ui/SoundText.hpp"
#include "plugin/ui/Wordmark.hpp"

namespace superjx::plugin::ui
{

namespace
{

constexpr int nameLine = 0;
constexpr int editedValueLine = 1;
constexpr auto patchNameHelp = "Double-click to change the name of the Patch. Enter applies it, Escape gives up.";
constexpr auto toneNameHelp = "Double-click to change the name of the Tone. Enter applies it, Escape gives up.";
constexpr auto patchNumberHelp = "Click to load another Patch, from A1 to H8.";
constexpr auto toneNumberHelp = "Click to load another Tone in this Patch, from 1 to 100.";
constexpr auto dialHelp = "Changes step by step the value of the last control that you moved.";
constexpr auto blockedSending = "NOT SENT: NEEDS SYSEX";

} // namespace

// DEC-DSN-007, RQ-DSN-008, RQ-SYC-002, RQ-GUI-001, RQ-GUI-005 to RQ-GUI-008, RQ-GUI-012, RQ-GUI-017, DEC-DSN-010
Canvas::Canvas(SessionRelay& sessionRelay)
    : relay(sessionRelay), panel([this](juce::Graphics& g) { drawMarks(g); }), connectionPanel(sessionRelay),
      columnA(sessionRelay, editor::Target::toneA), columnB(sessionRelay, editor::Target::toneB), commandStrip(sessionRelay),
      patchArea(sessionRelay), helpTip(*this, [this](juce::Point<int> place) { return helpAt(place); })
{
    setLookAndFeel(&look.get()); // for the menus, which are its children (DEC-GUI-005)
    display.setTopLeftPosition(static_cast<int>(design::layoutDisplayInset), static_cast<int>(design::layoutDisplayOffset));
    showPatchName();
    showEditedLine();
    refreshPatchNameEntry();
    display.allowNumberChoice([this] { showNumberMenu(relay, editor::Target::patch, display, this); });
    addAndMakeVisible(panel);
    addAndMakeVisible(display);
    addAndMakeVisible(dial);
    addAndMakeVisible(connectionPanel);
    addAndMakeVisible(columnA);
    addAndMakeVisible(columnB);
    addAndMakeVisible(commandStrip);
    addAndMakeVisible(patchArea);
    addChildComponent(helpTip);
    connectDial();
    setSize(panel.getWidth(), panel.getHeight());
}

// DEC-DSN-005: JUCE wants no component to refer to a LookAndFeel that goes.
Canvas::~Canvas()
{
    setLookAndFeel(nullptr);
}

// DEC-GUI-002, DEC-GUI-004, RQ-GUI-011: each part ignores a change of another target. A name typed for the earlier Patch would hide
// that of the new one.
void Canvas::soundChanged(const editor::SoundChange& change)
{
    columnA.refresh(change);
    columnB.refresh(change);
    patchArea.refresh(change);
    if (change.target == editor::Target::patch)
    {
        if (isWholeSound(change, relay.descriptions()))
            display.giveUpEntry();
        showPatchName();
    }
    keepEditedValue(change);
    showEditedLine();
}

// RQ-GUI-012, RQ-GUI-013, DEC-GUI-002
void Canvas::connectionChanged()
{
    connectionPanel.refresh();
    patchArea.refreshAvailability();
    columnA.refreshAvailability();
    columnB.refreshAvailability();
    commandStrip.refreshAvailability();
    refreshPatchNameEntry();
    refreshDial();
    showEditedLine();
}

// RQ-GUI-012
ConnectionPanel& Canvas::connection() noexcept
{
    return connectionPanel;
}

// RQ-GUI-008
SegmentDisplay& Canvas::mainDisplay() noexcept
{
    return display;
}

// RQ-GUI-017
AlphaDial& Canvas::alphaDial() noexcept
{
    return dial;
}

// RQ-GUI-002, RQ-GUI-007
const std::vector<std::unique_ptr<ParameterControl>>& Canvas::controls(editor::Target target) const noexcept
{
    if (target == editor::Target::patch)
        return patchArea.controls();
    return target == editor::Target::toneA ? columnA.controls() : columnB.controls();
}

// RQ-GUI-001
ToneColumn& Canvas::column(editor::Target tone) noexcept
{
    return tone == editor::Target::toneA ? columnA : columnB;
}

// RQ-GUI-005, RQ-GUI-006
CommandStrip& Canvas::commands() noexcept
{
    return commandStrip;
}

// RQ-GUI-007
PatchArea& Canvas::patch() noexcept
{
    return patchArea;
}

// RQ-GUI-024
HelpTip& Canvas::help() noexcept
{
    return helpTip;
}

// RQ-GUI-024, RQ-GUI-015, DEC-GUI-012
juce::String Canvas::helpAt(juce::Point<int> place) const
{
    const auto isOn = [this, place](const juce::Component& part, juce::Rectangle<int> area)
    { return area.contains(part.getLocalPoint(this, place)); };
    for (const auto target : {editor::Target::toneA, editor::Target::toneB, editor::Target::patch})
        for (const auto& control : controls(target))
            if (isOn(control->component(), control->captionArea()))
                return juce::String::fromUTF8(control->parameter().help.c_str());
    if (isOn(display, display.nameArea()))
        return patchNameHelp;
    if (isOn(display, display.numberArea()))
        return patchNumberHelp;
    for (const auto* const each : {&columnA, &columnB})
    {
        const auto& name = each->nameDisplay();
        if (isOn(name, name.nameArea()))
            return toneNameHelp;
        if (isOn(name, name.numberArea()))
            return toneNumberHelp;
    }
    if (dial.nameArea().contains(place))
        return dialHelp;
    const auto command = commandStrip.helpAt(commandStrip.getLocalPoint(this, place));
    return command.isNotEmpty() ? command : connectionPanel.helpAt(connectionPanel.getLocalPoint(this, place));
}

// RQ-DSN-013, DEC-DSN-010
void Canvas::drawMarks(juce::Graphics& g) const
{
    display.paintSurroundings(g);
    dial.paintSurroundings(g);
    drawWordmark(g, {design::layoutWordmarkInset, design::layoutWordmarkOffset});
}

// RQ-GUI-008, RQ-SYC-001, RQ-SYC-008: the same name and number again ask for no drawing.
void Canvas::showPatchName()
{
    display.setLine(nameLine, nameOf(relay.session(), relay.descriptions(), editor::Target::patch));
    display.setNumber(juce::String{numberText(editor::Target::patch, relay.session().program(editor::Target::patch))});
    commandStrip.refreshSteps();
}

// RQ-GUI-011, RQ-GUI-013: the display goes on showing the edited values with NRPN, so only the entry is refused; the reason is
// in the titles of the Patch area.
void Canvas::refreshPatchNameEntry()
{
    const auto& descriptions = relay.descriptions();
    const bool isAvailable = isNameAvailable(relay.session(), descriptions, editor::Target::patch);
    display.allowEntry(isAvailable ? static_cast<std::size_t>(descriptions.nameField(jx10::Level::patch).length) : 0,
                       [this](const std::string& name)
                       { static_cast<void>(relay.session().setName(editor::Target::patch, name)); });
}

// RQ-GUI-009: a whole Tone or Patch concerns several controls, and a name none: the line then stays as it is.
void Canvas::keepEditedValue(const editor::SoundChange& change)
{
    const ParameterControl* edited = nullptr;
    for (const auto& control : controls(change.target))
        if (control->isConcernedBy(change.numbers))
        {
            if (edited != nullptr)
                return;
            edited = control.get();
        }
    if (edited == nullptr)
        return;
    const bool isForBoth = change.origin == editor::Origin::user && relay.session().isLinked();
    lastEditedLine = editedLine(labelOf(change.target, isForBoth), edited->parameter().name, edited->valueText());
}

// RQ-GUI-009, RQ-GUI-021, DEC-GUI-007: the same line again asks for no drawing.
void Canvas::showEditedLine()
{
    display.setLine(editedValueLine, relay.isSendingBlocked() ? std::string{blockedSending} : lastEditedLine);
}

// RQ-GUI-017: only the controls of the window tell what the user edits; with the link on, it is the one that was moved.
void Canvas::connectDial()
{
    for (const auto target : {editor::Target::toneA, editor::Target::toneB, editor::Target::patch})
        for (const auto& control : controls(target))
            control->onEdit = [this, edited = control.get()]
            {
                lastEdited = edited;
                refreshDial();
            };
    dial.onStep = [this](int direction)
    {
        if (lastEdited != nullptr)
            lastEdited->step(direction);
    };
    refreshDial();
}

// RQ-GUI-017, RQ-GUI-013, RQ-DSN-014: a dial that would change nothing is drawn as unavailable.
void Canvas::refreshDial()
{
    dial.setEnabled(lastEdited != nullptr && lastEdited->isAvailable());
}

} // namespace superjx::plugin::ui
