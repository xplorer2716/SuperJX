// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ToneColumn.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/DisplayLayout.hpp"

#include <algorithm>

namespace superjx::plugin::ui
{

namespace
{

using editor::Target;

/// What tells a Tone from the other one (RQ-GUI-001, RQ-DSN-006).
struct Identity
{
    const char* letter;
    const char* title;
    design::Colour accent;
};

constexpr Identity identityA{"A", "UPPER", design::accentToneA};
constexpr Identity identityB{"B", "LOWER", design::accentToneB};

/// Identity of a Tone (RQ-GUI-001, RQ-DSN-006).
const Identity& identityOf(Target tone)
{
    return tone == Target::toneA ? identityA : identityB;
}

/// Whole units of a token (RQ-DSN-008).
constexpr int units(float length)
{
    return static_cast<int>(length);
}

} // namespace

// RQ-GUI-001, RQ-GUI-002, DEC-GUI-003: both columns come from the same table, at the same places in the column.
ToneColumn::ToneColumn(SessionRelay& relay, Target tone) : shownTone(tone), sections(toneSections(relay.descriptions()))
{
    const juce::Point<int> origin{units(design::spaceLoose), units(design::layoutHeaderHeight)};
    for (auto& section : sections)
    {
        section.titleLine.x -= origin.x;
        section.titleLine.y -= origin.y;
        for (const auto& place : section.controls)
        {
            auto& control = *parameterControls.emplace_back(
                std::make_unique<ParameterControl>(relay.session(), place, tone, identityOf(tone).accent));
            auto& component = control.component();
            component.setTopLeftPosition(component.getPosition() - origin);
            addAndMakeVisible(component);
        }
    }
    setBounds(origin.x + (tone == Target::toneA ? 0 : columnDistance()), origin.y, units(design::layoutColumnWidth),
              units(design::canvasHeight - design::layoutPatchHeight - design::layoutHeaderHeight));
}

// RQ-GUI-001
Target ToneColumn::target() const noexcept
{
    return shownTone;
}

// RQ-GUI-002
const std::vector<std::unique_ptr<ParameterControl>>& ToneColumn::controls() const noexcept
{
    return parameterControls;
}

// DEC-GUI-004, RQ-GUI-016: a control whose value did not change is not drawn again.
void ToneColumn::refresh(const editor::SoundChange& change)
{
    if (change.target != shownTone)
        return;
    for (const auto& control : parameterControls)
        if (std::ranges::find(change.numbers, control->parameter().sysexNumber) != change.numbers.end())
            control->refresh();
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
    g.setColour(toJuce(identity.accent));
    g.drawText(identity.letter, plate, juce::Justification::centred, false);

    const float titleWidth = juce::GlyphArrangement::getStringWidth(font, identity.title);
    const auto title = plate.withX(plate.getRight() + design::layoutTitleGap).withWidth(titleWidth + design::strokeBorder);
    g.setColour(toJuce(design::textPrimary));
    g.drawText(identity.title, title, juce::Justification::centredLeft, false);

    // The line goes from the title to the name of the Tone
    const float lineStart = title.getRight() + design::layoutTitleGap;
    const float lineEnd = design::layoutColumnWidth - design::layoutNameInset - measuresOf(DisplayKind::toneName).width() -
                          design::spaceLoose;
    g.fillRect(juce::Rectangle<float>{lineStart, plate.getCentreY(), lineEnd - lineStart, design::strokeBorder});

    for (const auto& section : sections)
        look->drawSectionTitle(g, section.title,
                               juce::Rectangle<int>{section.titleLine.x, section.titleLine.y, section.titleLine.width,
                                                    section.titleLine.height}
                                   .toFloat(),
                               true);
}

} // namespace superjx::plugin::ui
