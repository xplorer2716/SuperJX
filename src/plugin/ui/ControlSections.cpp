// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ControlSections.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Glass.hpp"

#include <algorithm>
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
        case Accent::toneA:
            return design::accentToneA;
        case Accent::toneB:
            return design::accentToneB;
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
    : session(relay.session()), shownTarget(target), sections(std::move(places))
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
        if (section.envelope)
        {
            const auto& area = envelopePlaces.emplace_back(*section.envelope).area;
            auto& envelope = *envelopeDisplays.emplace_back(std::make_unique<EnvelopeDisplay>());
            envelope.setBounds(juce::Rectangle<int>{area.x, area.y, area.width, area.height} - origin);
            owner.addAndMakeVisible(envelope);
        }
        if (section.lfo)
        {
            const auto& area = lfoPlaces.emplace_back(*section.lfo).area;
            auto& lfo = *lfoDisplays.emplace_back(std::make_unique<LfoDisplay>());
            lfo.setBounds(juce::Rectangle<int>{area.x, area.y, area.width, area.height} - origin);
            owner.addAndMakeVisible(lfo);
        }
    }
    showDrawings();
}

// RQ-GUI-002, RQ-GUI-007
const std::vector<std::unique_ptr<ParameterControl>>& ControlSections::controls() const noexcept
{
    return parameterControls;
}

// RQ-GUI-004
const std::vector<std::unique_ptr<EnvelopeDisplay>>& ControlSections::envelopes() const noexcept
{
    return envelopeDisplays;
}

// RQ-GUI-019
const std::vector<std::unique_ptr<LfoDisplay>>& ControlSections::lfos() const noexcept
{
    return lfoDisplays;
}

// DEC-GUI-004, RQ-GUI-016: a control whose value did not change is not drawn again.
void ControlSections::refresh(const editor::SoundChange& change)
{
    if (change.target != shownTarget)
        return;
    for (const auto& control : parameterControls)
        if (control->isConcernedBy(change.numbers))
            control->refresh();
    showDrawings();
}

// RQ-GUI-004, RQ-GUI-019: an unknown value is at the bottom, as the cap of its slider.
int ControlSections::rawValueOf(const jx10::Parameter& parameter) const
{
    return session.value({shownTarget, parameter.sysexNumber}).value_or(parameter.minimum);
}

// RQ-GUI-004, RQ-GUI-019
float ControlSections::proportionOf(const jx10::Parameter& parameter) const
{
    const int height = std::clamp(rawValueOf(parameter), parameter.minimum, parameter.maximum) - parameter.minimum;
    return static_cast<float>(height) / static_cast<float>(parameter.maximum - parameter.minimum);
}

// RQ-GUI-004
EnvelopeValues ControlSections::valuesOf(const EnvelopePlace& envelope) const
{
    return {proportionOf(*envelope.attack), proportionOf(*envelope.decay), proportionOf(*envelope.sustain),
            proportionOf(*envelope.release)};
}

// RQ-GUI-019, FACT-VEC-282: any value between two waveforms is one of them.
LfoValues ControlSections::valuesOf(const LfoPlace& lfo) const
{
    return {static_cast<LfoWave>(lfo.waveform->stepAt(rawValueOf(*lfo.waveform))), proportionOf(*lfo.delay),
            proportionOf(*lfo.rate)};
}

// RQ-GUI-004, RQ-GUI-019, RQ-GUI-016: a drawing whose values did not change is not drawn again.
void ControlSections::showDrawings()
{
    for (std::size_t index = 0; index < envelopePlaces.size(); ++index)
        envelopeDisplays[index]->show(valuesOf(envelopePlaces[index]));
    for (std::size_t index = 0; index < lfoPlaces.size(); ++index)
        lfoDisplays[index]->show(valuesOf(lfoPlaces[index]));
}

// RQ-GUI-013, RQ-MID-004
void ControlSections::refreshAvailability()
{
    for (const auto& control : parameterControls)
        control->refreshAvailability();
}

// RQ-GUI-002, RQ-GUI-004, RQ-GUI-007, RQ-GUI-013, RQ-GUI-019, RQ-DSN-005, RQ-DSN-006, RQ-DSN-013
void ControlSections::paintSurroundings(juce::Graphics& g, const juce::String& reason) const
{
    for (const auto& envelope : envelopeDisplays)
        drawLineBelow(g, envelope->getBounds().toFloat());
    for (const auto& lfo : lfoDisplays)
        drawLineBelow(g, lfo->getBounds().toFloat());
    for (const auto& section : sections)
    {
        const auto& line = section.titleLine;
        const auto area = juce::Rectangle<int>{line.x, line.y, line.width, line.height}.toFloat();
        const juce::String title{section.title};
        if (!reason.isEmpty())
            look->drawSectionTitle(g, titleWith(reason, section), area, false);
        else if (section.accent == Accent::toneA || section.accent == Accent::toneB)
            look->drawPartTitle(g, title.upToLastOccurrenceOf(" ", false, false), title.getLastCharacters(1), area,
                                colourOf(section.accent, shownTarget));
        else
            look->drawSectionTitle(g, title, area, true);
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
