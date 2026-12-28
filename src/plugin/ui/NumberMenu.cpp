// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/NumberMenu.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/SoundText.hpp"

#include <algorithm>
#include <string>
#include <utility>

namespace superjx::plugin::ui
{

namespace
{

using editor::Target;

constexpr auto patchTitle = "PATCH";
constexpr auto toneTitle = "TONE ";
constexpr auto needsOutput = "It needs an open MIDI output";
constexpr auto needsSysEx = "It needs SysEx";
constexpr auto confirmationTitle = "Confirm the loss of edits";
constexpr auto patchQuestion = "LOSE THE EDITS OF THE SOUND?";
constexpr auto toneQuestion = "LOSE THE EDITS OF TONE ";
constexpr auto loadPatch = "Load Patch ";
constexpr auto loadTone = "Load Tone ";
constexpr auto refuseLabel = "Cancel";
constexpr auto rangeSign = " - ";

/// Numbers of one submenu: a bank of Patches, or ten Tones (FACT-VEC-027).
constexpr int patchesInBank = 8;
constexpr int tonesInGroup = 10;

/// Letter of a Tone (RQ-SYC-005).
juce::String letterOf(Target tone)
{
    return juce::String{std::string{labelOf(tone, false)}};
}

/// Makes the synthesizer load a number (RQ-SYC-002, RQ-SYC-003).
void load(SessionRelay& relay, Target target, int number)
{
    if (target == Target::patch)
        juce::ignoreUnused(relay.session().choosePatch(number));
    else
        juce::ignoreUnused(relay.session().chooseTone(target, number));
}

/// Reason why no number can be chosen, or nothing (RQ-SYC-002, RQ-SYC-003, RQ-MID-004).
juce::String reasonOf(SessionRelay& relay, Target target)
{
    if (relay.portState(editor::PortDirection::output).status != PortStatus::open)
        return needsOutput;
    return target != Target::patch && relay.session().wholeUnavailability() ? needsSysEx : "";
}

/// How a menu of a display is shown, below its number (DEC-GUI-005, DEC-SYC-004).
juce::PopupMenu::Options optionsFor(SegmentDisplay& display, juce::Component* parent)
{
    return juce::PopupMenu::Options{}
        .withTargetComponent(display)
        .withTargetScreenArea(display.localAreaToGlobal(display.numberArea()))
        .withParentComponent(parent)
        .withDeletionCheck(display)
        .withStandardItemHeight(static_cast<int>(design::sizeTargetMinimum));
}

} // namespace

// RQ-SYC-001 to RQ-SYC-003, RQ-SYC-005, RQ-GUI-015, DEC-SYC-004
juce::PopupMenu numberMenu(SessionRelay& relay, Target target, std::function<void(int)> ask)
{
    const bool isPatch = target == Target::patch;
    const int count = (isPatch ? editor::highestPatchNumber : editor::highestToneNumber) + 1;
    const int groupSize = isPatch ? patchesInBank : tonesInGroup;
    const auto present = relay.session().program(target);
    const auto reason = reasonOf(relay, target);

    juce::PopupMenu menu;
    menu.addSectionHeader(isPatch ? juce::String{patchTitle} : toneTitle + letterOf(target));
    if (reason.isNotEmpty())
        menu.addItem(reason, false, false, {});
    for (int first = 0; first < count; first += groupSize)
    {
        const int last = std::min(first + groupSize, count) - 1;
        juce::PopupMenu group;
        for (int number = first; number <= last; ++number)
            group.addItem(juce::String{numberText(target, number)}, reason.isEmpty(), present == number,
                          [&relay, target, number, ask]
                          {
                              if (relay.confirmsLoss() && relay.session().wouldLoseEdits(target))
                                  ask(number);
                              else
                                  load(relay, target, number);
                          });
        const bool holdsPresent = present && *present >= first && *present <= last;
        menu.addSubMenu(juce::String{numberText(target, first)} + rangeSign + juce::String{numberText(target, last)}, group, true, nullptr,
                        holdsPresent);
    }
    menu.addSeparator();
    addLossChoice(menu, relay);
    return menu;
}

// RQ-SYC-005, RQ-GUI-015, DEC-SYC-004
juce::PopupMenu lossMenu(SessionRelay& relay, Target target, int number)
{
    const bool isPatch = target == Target::patch;
    juce::PopupMenu menu;
    menu.addSectionHeader(isPatch ? juce::String{patchQuestion} : toneQuestion + letterOf(target) + "?");
    menu.addItem((isPatch ? loadPatch : loadTone) + juce::String{numberText(target, number)},
                 [&relay, target, number] { load(relay, target, number); });
    menu.addItem(refuseLabel, [] {});
    return menu;
}

// RQ-SYC-006
void addLossChoice(juce::PopupMenu& menu, SessionRelay& relay)
{
    menu.addItem(confirmationTitle, true, relay.confirmsLoss(), [&relay] { relay.chooseLossConfirmation(!relay.confirmsLoss()); });
}

// RQ-SYC-002, RQ-SYC-003, RQ-SYC-005, DEC-GUI-005, DEC-SYC-004: the list checks the display when a number is picked, but JUCE applies the
// choice later, when the window may have gone
void showNumberMenu(SessionRelay& relay, Target target, SegmentDisplay& display, juce::Component* parent)
{
    const auto ask = [&relay, target, shown = juce::Component::SafePointer<SegmentDisplay>(&display), parent](int number)
    {
        if (shown != nullptr)
            lossMenu(relay, target, number).showMenuAsync(optionsFor(*shown, parent));
    };
    numberMenu(relay, target, ask).showMenuAsync(optionsFor(display, parent));
}

} // namespace superjx::plugin::ui
