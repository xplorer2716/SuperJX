// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ToneColumn.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/NumberMenu.hpp"
#include "plugin/ui/SoundText.hpp"

namespace superjx::plugin::ui
{

namespace
{

using editor::Target;

/// The controls of the Tone stay available: only its name is not (RQ-GUI-013).
constexpr auto unavailableName = "NAME: ";

constexpr auto titleA = "UPPER [A]";
constexpr auto titleB = "LOWER [B]";

/// Area of the left column on the canvas (RQ-GUI-001, section 2.3 of FTR-DSN-001).
juce::Rectangle<int> firstColumn()
{
    return juce::Rectangle<float>{design::spaceLoose, design::layoutHeaderHeight, design::layoutColumnWidth,
                                  design::canvasHeight - design::layoutPatchHeight - design::layoutHeaderHeight}
        .toNearestInt();
}

} // namespace

// RQ-GUI-001, RQ-GUI-002, DEC-GUI-003: both columns come from the same table, at the same places in the column.
ToneColumn::ToneColumn(SessionRelay& sessionRelay, Target tone)
    : relay(sessionRelay), shownTone(tone),
      sections(*this, sessionRelay, tone, toneSections(sessionRelay.descriptions()), firstColumn().getPosition())
{
    setBounds(firstColumn().translated(tone == Target::toneB ? 0 : columnDistance(), 0));
    name.setTopRightPosition(getWidth() - static_cast<int>(design::layoutNameInset),
                             static_cast<int>(design::layoutToneTitleOffset));
    addAndMakeVisible(name);
    showName();
    name.allowEntry(static_cast<std::size_t>(relay.descriptions().nameField(jx10::Level::tone).length),
                    [this](const std::string& text) { static_cast<void>(relay.session().setName(shownTone, text)); });
    name.allowNumberChoice([this] { showNumberMenu(relay, shownTone, name, getParentComponent()); });
    refreshAvailability();
}

// RQ-GUI-001
Target ToneColumn::target() const noexcept
{
    return shownTone;
}

// RQ-GUI-002
const std::vector<std::unique_ptr<ParameterControl>>& ToneColumn::controls() const noexcept
{
    return sections.controls();
}

// RQ-GUI-004
const std::vector<std::unique_ptr<EnvelopeDisplay>>& ToneColumn::envelopes() const noexcept
{
    return sections.envelopes();
}

// RQ-GUI-008
SegmentDisplay& ToneColumn::nameDisplay() noexcept
{
    return name;
}

// RQ-GUI-024
const SegmentDisplay& ToneColumn::nameDisplay() const noexcept
{
    return name;
}

// DEC-GUI-004, RQ-GUI-008, RQ-GUI-011: a name typed for the earlier Tone would hide that of the new one.
void ToneColumn::refresh(const editor::SoundChange& change)
{
    if (change.target != shownTone)
        return;
    sections.refresh(change);
    if (isWholeSound(change, relay.descriptions()))
        name.giveUpEntry();
    showName();
}

// RQ-GUI-013, RQ-MID-004
void ToneColumn::refreshAvailability()
{
    name.setEnabled(isNameAvailable(relay.session(), relay.descriptions(), shownTone));
    repaint();
}

// RQ-GUI-001, RQ-GUI-002, RQ-GUI-013, RQ-DSN-006, RQ-DSN-014: the title is a mark, so it is flat.
void ToneColumn::paint(juce::Graphics& g)
{
    const juce::String text{shownTone == Target::toneA ? titleA : titleB};
    const auto font = fonts->title();
    const float width = juce::GlyphArrangement::getStringWidth(font, text);
    const juce::Rectangle<float> title{design::layoutToneTitleInset, design::layoutToneTitleOffset, width + design::strokeBorder,
                                       design::sizeToneTitleHeight};
    g.setFont(font);
    g.setColour(toJuce(accentOf(shownTone)));
    g.drawText(text, title, juce::Justification::centredLeft, false);

    // The line goes from the title to the name of the Tone, and holds the reason why this name cannot be changed
    const float lineStart = title.getRight() + design::layoutTitleGap;
    const float lineEnd = static_cast<float>(name.getX()) - design::spaceLoose;
    const auto line = title.withLeft(lineStart).withRight(lineEnd);
    if (name.isEnabled())
        g.fillRect(line.withSizeKeepingCentre(line.getWidth(), design::strokeBorder));
    else
        look->drawSectionTitle(g, juce::String{unavailableName} + unavailableWithNrpn, line, false);

    name.paintSurroundings(g);
    sections.paintSurroundings(g, {});
}

// RQ-GUI-008, RQ-SYC-001: the same name and number again ask for no drawing.
void ToneColumn::showName()
{
    name.setLine(0, nameOf(relay.session(), relay.descriptions(), shownTone));
    name.setNumber(juce::String{numberText(shownTone, relay.session().program(shownTone))});
}

} // namespace superjx::plugin::ui
