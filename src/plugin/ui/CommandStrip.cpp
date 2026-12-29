// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/CommandStrip.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/CopyMenu.hpp"
#include "plugin/ui/NumberMenu.hpp"

#include <utility>

namespace superjx::plugin::ui
{

namespace
{

using editor::Target;

/// Number of the Patch A1, also loaded when the present one is not known (RQ-SYC-008).
constexpr int firstPatch = 0;

constexpr auto stepTitle = "PATCH";
constexpr auto upLabel = "UP";
constexpr auto downLabel = "DOWN";
constexpr auto copyTitle = "COPY";
constexpr auto linkTitle = "LINK";
constexpr auto linkLabel = "A + B";

/// Whole units of a token (RQ-DSN-008).
constexpr int units(float length)
{
    return static_cast<int>(length);
}

/// Key of a copy, with an arrow between both letters. Tone B is on the left as in the window, so the arrow of the copy of A
/// points left (RQ-GUI-006).
KeyFigure copyFigure(Target source)
{
    return {"B", "A", design::accentTransfer, LightPlace::none, false, true, source == Target::toneA};
}

/// Key of a step, which looks like that of a copy (RQ-SYC-008).
KeyFigure stepFigure(const char* label)
{
    return {label, {}, design::accentTransfer, LightPlace::none, false, true};
}

/// Title in the middle of a line at a height of the strip (RQ-GUI-005, RQ-GUI-006).
juce::Rectangle<float> titleArea(float y)
{
    return juce::Rectangle<float>{0, y - design::typeLabel / 2, design::layoutCommandWidth, design::typeLabel}.reduced(
        design::spaceDefault, 0);
}

} // namespace

// RQ-GUI-005, RQ-GUI-006, RQ-SYC-008, section 2.3 of FTR-DSN-001
CommandStrip::CommandStrip(SessionRelay& sessionRelay)
    : relay(sessionRelay), stepUp(stepFigure(upLabel)), stepDown(stepFigure(downLabel)), copyFromA(copyFigure(Target::toneA)), copyFromB(copyFigure(Target::toneB)),
      link({linkLabel, {}, design::accentTransfer, LightPlace::above, sessionRelay.session().isLinked(), true})
{
    setBounds(units(design::spaceLoose + design::layoutColumnWidth + design::spaceDefault), units(design::layoutHeaderHeight),
              units(design::layoutCommandWidth),
              units(design::canvasHeight - design::layoutPatchHeight - design::layoutHeaderHeight));
    placeKey(stepUp, design::layoutStepOffset, 0, [this] { step(StepWay::up); });
    placeKey(stepDown, design::layoutStepOffset, 1, [this] { step(StepWay::down); });
    placeKey(copyFromA, design::layoutCopyOffset, 0, [this] { askForCopy(copyFromA, Target::toneA); });
    placeKey(copyFromB, design::layoutCopyOffset, 1, [this] { askForCopy(copyFromB, Target::toneB); });

    // The light is above the frame, which the area of the key exceeds by an edge on each side
    const int width = units(design::sizeCommandKeyWidth + 2 * design::strokeBorder);
    link.setBounds((getWidth() - width) / 2, units(design::layoutLinkOffset + design::spaceDefault), width,
                   units(design::spaceLoose + design::sizeLinkKeyHeight));
    link.onClick = [this] { toggleLink(); };
    addAndMakeVisible(link);
    refreshAvailability();
}

// RQ-GUI-006
KeyButton& CommandStrip::copyKey(Target source) noexcept
{
    return source == Target::toneA ? copyFromA : copyFromB;
}

// RQ-GUI-005
KeyButton& CommandStrip::linkKey() noexcept
{
    return link;
}

// RQ-SYC-008
KeyButton& CommandStrip::stepKey(StepWay way) noexcept
{
    return way == StepWay::up ? stepUp : stepDown;
}

// RQ-SYC-008, RQ-MID-004: a program change is not a SysEx message, so that the transport does not matter.
void CommandStrip::refreshSteps()
{
    const bool isOutputOpen = relay.portState(editor::PortDirection::output).status == PortStatus::open;
    const bool wasAvailable = isStepAvailable();
    stepUp.setEnabled(isOutputOpen && numberAfter(StepWay::up).has_value());
    stepDown.setEnabled(isOutputOpen && numberAfter(StepWay::down).has_value());
    if (isStepAvailable() != wasAvailable) // the title
        repaint();
}

// RQ-GUI-013, RQ-MID-004
void CommandStrip::refreshAvailability()
{
    const bool isAvailable = !relay.session().wholeUnavailability().has_value();
    copyFromA.setEnabled(isAvailable);
    copyFromB.setEnabled(isAvailable);
    refreshSteps();
    repaint();
}

// RQ-GUI-005, RQ-GUI-006, RQ-GUI-013, RQ-SYC-008: unavailable copies and steps are greyed without a written reason.
void CommandStrip::paint(juce::Graphics& g)
{
    look->drawSectionTitle(g, stepTitle, titleArea(design::layoutStepOffset), isStepAvailable());
    look->drawSectionTitle(g, copyTitle, titleArea(design::layoutCopyOffset), copyFromA.isEnabled());
    look->drawSectionTitle(g, linkTitle, titleArea(design::layoutLinkOffset), true);
}

// RQ-GUI-006, RQ-SYC-008, section 2.3 of FTR-DSN-001
void CommandStrip::placeKey(KeyButton& key, float titleOffset, int position, std::function<void()> action)
{
    const int width = units(design::sizeCommandKeyWidth);
    const int height = units(design::sizeCopyKeyHeight);
    key.setBounds((getWidth() - width) / 2,
                  units(titleOffset + design::layoutCopyKeyOffset) + position * (height + units(design::spaceDefault)),
                  width, height);
    key.onClick = std::move(action);
    addAndMakeVisible(key);
}

// RQ-GUI-006, DEC-GUI-005: nothing is copied if the window goes while the question is shown.
void CommandStrip::askForCopy(KeyButton& key, Target source)
{
    copyMenu(relay, source).showMenuAsync(questionAt(key));
}

// RQ-SYC-008
bool CommandStrip::isStepAvailable() const
{
    return stepUp.isEnabled() || stepDown.isEnabled();
}

// RQ-SYC-008
std::optional<int> CommandStrip::numberAfter(StepWay way) const
{
    const auto present = relay.session().program(Target::patch);
    if (!present)
        return firstPatch;
    const int next = way == StepWay::up ? *present + 1 : *present - 1;
    return next >= firstPatch && next <= editor::highestPatchNumber ? std::optional{next} : std::nullopt;
}

// RQ-SYC-008, RQ-SYC-005, DEC-SYC-004: nothing is loaded if the window goes while the question is shown.
void CommandStrip::step(StepWay way)
{
    const auto number = numberAfter(way);
    if (!number)
        return;
    if (relay.confirmsLoss() && relay.session().wouldLoseEdits(Target::patch))
        lossMenu(relay, Target::patch, *number).showMenuAsync(questionAt(stepKey(way)));
    else
        juce::ignoreUnused(relay.session().choosePatch(*number));
}

// RQ-GUI-006, RQ-SYC-008, DEC-GUI-005
juce::PopupMenu::Options CommandStrip::questionAt(KeyButton& key)
{
    return juce::PopupMenu::Options{}
        .withTargetComponent(key)
        .withParentComponent(getParentComponent())
        .withDeletionCheck(*this)
        .withStandardItemHeight(units(design::sizeTargetMinimum));
}

// RQ-GUI-005, RQ-TON-003
void CommandStrip::toggleLink()
{
    auto& session = relay.session();
    session.setLink(!session.isLinked());
    link.setLit(session.isLinked());
}

} // namespace superjx::plugin::ui
