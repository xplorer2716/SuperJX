// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/CommandStrip.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/CopyMenu.hpp"

namespace superjx::plugin::ui
{

namespace
{

using editor::Target;

constexpr auto copyTitle = "COPY";
constexpr auto linkTitle = "LINK";
constexpr auto linkLabel = "A + B";
// The strip is too narrow for the reason on one line
constexpr auto reasonFirstLine = "NOT AVAILABLE";
constexpr auto reasonSecondLine = "WITH NRPN";

/// Whole units of a token (RQ-DSN-008).
constexpr int units(float length)
{
    return static_cast<int>(length);
}

/// Key of a copy, with an arrow between both letters (RQ-GUI-006).
KeyFigure copyFigure(const char* source, const char* destination)
{
    return {source, destination, design::accentTransfer, LightPlace::none, false, true};
}

/// Title in the middle of a line at a height of the strip (RQ-GUI-005, RQ-GUI-006).
juce::Rectangle<float> titleArea(float y)
{
    return juce::Rectangle<float>{0, y - design::typeLabel / 2, design::layoutCommandWidth, design::typeLabel}.reduced(
        design::spaceDefault, 0);
}

} // namespace

// RQ-GUI-005, RQ-GUI-006, section 2.3 of FTR-DSN-001
CommandStrip::CommandStrip(SessionRelay& sessionRelay)
    : relay(sessionRelay), copyFromA(copyFigure("A", "B")), copyFromB(copyFigure("B", "A")),
      link({linkLabel, {}, design::accentFunction, LightPlace::above, sessionRelay.session().isLinked(), true})
{
    setBounds(units(design::spaceLoose + design::layoutColumnWidth + design::spaceDefault), units(design::layoutHeaderHeight),
              units(design::layoutCommandWidth),
              units(design::canvasHeight - design::layoutPatchHeight - design::layoutHeaderHeight));
    placeCopyKey(copyFromA, Target::toneA, 0);
    placeCopyKey(copyFromB, Target::toneB, 1);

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

// RQ-GUI-013, RQ-MID-004
void CommandStrip::refreshAvailability()
{
    const bool isAvailable = !relay.session().wholeUnavailability().has_value();
    copyFromA.setEnabled(isAvailable);
    copyFromB.setEnabled(isAvailable);
    repaint();
}

// RQ-GUI-005, RQ-GUI-006, RQ-GUI-013
void CommandStrip::paint(juce::Graphics& g)
{
    const bool isCopyAvailable = copyFromA.isEnabled();
    look->drawSectionTitle(g, copyTitle, titleArea(design::layoutCopyOffset), isCopyAvailable);
    look->drawSectionTitle(g, linkTitle, titleArea(design::layoutLinkOffset), true);
    if (isCopyAvailable)
        return;
    auto reason = getLocalBounds().toFloat().withTop(static_cast<float>(copyFromB.getBottom()));
    for (const auto* line : {reasonFirstLine, reasonSecondLine})
        look->drawCaption(g, line, reason.removeFromTop(design::typeCaption + design::spaceTight), false);
}

// RQ-GUI-006, section 2.3 of FTR-DSN-001
void CommandStrip::placeCopyKey(KeyButton& key, Target source, int position)
{
    const int width = units(design::sizeCommandKeyWidth);
    const int height = units(design::sizeCopyKeyHeight);
    key.setBounds((getWidth() - width) / 2,
                  units(design::layoutCopyOffset + design::layoutCopyKeyOffset) + position * (height + units(design::spaceDefault)),
                  width, height);
    key.onClick = [this, &key, source] { askForCopy(key, source); };
    addAndMakeVisible(key);
}

// RQ-GUI-006, DEC-GUI-005: nothing is copied if the window goes while the question is shown.
void CommandStrip::askForCopy(KeyButton& key, Target source)
{
    copyMenu(relay, source)
        .showMenuAsync(juce::PopupMenu::Options{}
                           .withTargetComponent(key)
                           .withParentComponent(getParentComponent())
                           .withDeletionCheck(*this)
                           .withStandardItemHeight(units(design::sizeTargetMinimum)));
}

// RQ-GUI-005, RQ-TON-003
void CommandStrip::toggleLink()
{
    auto& session = relay.session();
    session.setLink(!session.isLinked());
    link.setLit(session.isLinked());
}

} // namespace superjx::plugin::ui
