// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ControlSections.hpp"

#include "design/Tokens.hpp"

#include <utility>

namespace superjx::plugin::ui
{

namespace
{

using editor::Target;

constexpr auto reasonSeparator = ": ";

/// Colour of the captions of the keys of a control (RQ-DSN-006, RQ-GUI-007).
design::Colour colourOf(Accent accent, Target target)
{
    switch (accent)
    {
        case Accent::patch:
            return design::accentPatch;
        case Accent::function:
            return design::accentFunction;
        case Accent::tone:
            break;
    }
    return accentOf(target);
}

} // namespace

// RQ-DSN-006
design::Colour accentOf(Target tone) noexcept
{
    return tone == Target::toneA ? design::accentToneA : design::accentToneB;
}

// RQ-GUI-002, RQ-GUI-007, DEC-GUI-003
ControlSections::ControlSections(juce::Component& owner, SessionRelay& relay, Target target,
                                 std::vector<SectionPlace> places, juce::Point<int> origin)
    : shownTarget(target), sections(std::move(places))
{
    for (auto& section : sections)
    {
        section.titleLine.x -= origin.x;
        section.titleLine.y -= origin.y;
        for (const auto& place : section.controls)
        {
            auto& control = *parameterControls.emplace_back(
                std::make_unique<ParameterControl>(relay.session(), place, target, colourOf(place.accent, target)));
            auto& component = control.component();
            component.setTopLeftPosition(component.getPosition() - origin);
            owner.addAndMakeVisible(component);
        }
    }
}

// RQ-GUI-002, RQ-GUI-007
const std::vector<std::unique_ptr<ParameterControl>>& ControlSections::controls() const noexcept
{
    return parameterControls;
}

// DEC-GUI-004, RQ-GUI-016: a control whose value did not change is not drawn again.
void ControlSections::refresh(const editor::SoundChange& change)
{
    if (change.target != shownTarget)
        return;
    for (const auto& control : parameterControls)
        if (control->isConcernedBy(change.numbers))
            control->refresh();
}

// RQ-GUI-013, RQ-MID-004
void ControlSections::refreshAvailability()
{
    for (const auto& control : parameterControls)
        control->refreshAvailability();
}

// RQ-GUI-002, RQ-GUI-013, RQ-DSN-005
void ControlSections::paintTitles(juce::Graphics& g, const juce::String& reason) const
{
    for (const auto& section : sections)
    {
        const auto& line = section.titleLine;
        look->drawSectionTitle(g, reason.isEmpty() ? juce::String{section.title} : titleWith(reason, section),
                               juce::Rectangle<int>{line.x, line.y, line.width, line.height}.toFloat(), reason.isEmpty());
    }
}

// RQ-GUI-013: a section too narrow for its name and the reason shows the reason alone.
juce::String ControlSections::titleWith(const juce::String& reason, const SectionPlace& section) const
{
    const juce::String whole = juce::String{section.title} + reasonSeparator + reason;
    const float room = static_cast<float>(section.titleLine.width) - 2 * design::spaceDefault;
    return juce::GlyphArrangement::getStringWidth(fonts->label(), whole) <= room ? whole : reason;
}

} // namespace superjx::plugin::ui
