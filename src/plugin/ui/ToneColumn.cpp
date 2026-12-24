// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ToneColumn.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/SoundText.hpp"

namespace superjx::plugin::ui
{

namespace
{

using editor::Target;

/// What tells a Tone from the other one, besides its colour (RQ-GUI-001, RQ-DSN-006).
struct Identity
{
    const char* letter;
    const char* title;
};

constexpr Identity identityA{"A", "UPPER"};
constexpr Identity identityB{"B", "LOWER"};

/// Identity of a Tone (RQ-GUI-001, RQ-DSN-006).
const Identity& identityOf(Target tone)
{
    return tone == Target::toneA ? identityA : identityB;
}

/// Area of the column of Tone A on the canvas (RQ-GUI-001, section 2.3 of FTR-DSN-001).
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
    setBounds(firstColumn().translated(tone == Target::toneA ? 0 : columnDistance(), 0));
    name.setTopRightPosition(getWidth() - static_cast<int>(design::layoutNameInset),
                             static_cast<int>(design::layoutLetterOffset));
    addAndMakeVisible(name);
    showName();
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

// RQ-GUI-008
const SegmentDisplay& ToneColumn::nameDisplay() const noexcept
{
    return name;
}

// DEC-GUI-004, RQ-GUI-008
void ToneColumn::refresh(const editor::SoundChange& change)
{
    if (change.target != shownTone)
        return;
    sections.refresh(change);
    showName();
}

// RQ-GUI-001, RQ-GUI-002, RQ-DSN-006, RQ-DSN-014: the letter is a mark, so it is flat.
void ToneColumn::paint(juce::Graphics& g)
{
    const auto& identity = identityOf(shownTone);
    const juce::Rectangle<float> plate{design::layoutLetterInset, design::layoutLetterOffset, design::sizeLetterPlate,
                                       design::sizeLetterPlate};
    g.setColour(toJuce(design::surfacePlate));
    g.fillRoundedRectangle(plate, design::radiusControl);
    const auto font = fonts->title();
    g.setFont(font);
    g.setColour(toJuce(accentOf(shownTone)));
    g.drawText(identity.letter, plate, juce::Justification::centred, false);

    const float titleWidth = juce::GlyphArrangement::getStringWidth(font, identity.title);
    const auto title = plate.withX(plate.getRight() + design::layoutTitleGap).withWidth(titleWidth + design::strokeBorder);
    g.setColour(toJuce(design::textPrimary));
    g.drawText(identity.title, title, juce::Justification::centredLeft, false);

    // The line goes from the title to the name of the Tone
    const float lineStart = title.getRight() + design::layoutTitleGap;
    const float lineEnd = static_cast<float>(name.getX()) - design::spaceLoose;
    g.fillRect(juce::Rectangle<float>{lineStart, plate.getCentreY(), lineEnd - lineStart, design::strokeBorder});

    name.paintSurroundings(g);
    sections.paintTitles(g, {});
}

// RQ-GUI-008: the same name again asks for no drawing.
void ToneColumn::showName()
{
    name.setLine(0, nameOf(relay.session(), relay.descriptions(), shownTone));
}

} // namespace superjx::plugin::ui
