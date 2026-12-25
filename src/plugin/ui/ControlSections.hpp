// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"
#include "plugin/ui/EnvelopeDisplay.hpp"
#include "plugin/ui/LfoDisplay.hpp"
#include "plugin/ui/ParameterControl.hpp"

#include <memory>
#include <vector>

namespace superjx::plugin::ui
{

/// Colour that identifies a Tone; only for a Tone.
[[nodiscard]] design::Colour accentOf(editor::Target tone) noexcept;

/// Titled sections of a part of the window, with the controls of one target.
class ControlSections final
{
public:
    /// Adds the controls to a component, which must live longer, as the relay. The origin is the point of the places that is
    /// the upper left corner of this component.
    ControlSections(juce::Component& owner, SessionRelay& relay, editor::Target target, std::vector<SectionPlace> places,
                    juce::Point<int> origin);

    [[nodiscard]] const std::vector<std::unique_ptr<ParameterControl>>& controls() const noexcept;

    /// Drawings of the envelopes, in the order of their sections.
    [[nodiscard]] const std::vector<std::unique_ptr<EnvelopeDisplay>>& envelopes() const noexcept;

    /// Drawings of the LFOs, in the order of their sections.
    [[nodiscard]] const std::vector<std::unique_ptr<LfoDisplay>>& lfos() const noexcept;

    /// Shows the new values of a change, if it is one of this target.
    void refresh(const editor::SoundChange& change);

    /// Greys the controls that the chosen transport cannot send.
    void refreshAvailability();

    /// What the sections add to the panel: titles on their lines, and the lit line below each drawing. A reason, if there is
    /// one, is written in each title, which is then greyed.
    void paintSurroundings(juce::Graphics& g, const juce::String& reason) const;

private:
    [[nodiscard]] EnvelopeValues valuesOf(const EnvelopePlace& envelope) const;
    [[nodiscard]] LfoValues valuesOf(const LfoPlace& lfo) const;
    [[nodiscard]] float proportionOf(const jx10::Parameter& parameter) const;
    [[nodiscard]] int rawValueOf(const jx10::Parameter& parameter) const;
    void showDrawings();
    [[nodiscard]] juce::String titleWith(const juce::String& reason, const SectionPlace& section) const;

    const editor::EditorSession& session;
    const editor::Target shownTarget;
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    juce::SharedResourcePointer<Fonts> fonts;
    std::vector<SectionPlace> sections;
    std::vector<std::unique_ptr<ParameterControl>> parameterControls;
    std::vector<EnvelopePlace> envelopePlaces;
    std::vector<std::unique_ptr<EnvelopeDisplay>> envelopeDisplays;
    std::vector<LfoPlace> lfoPlaces;
    std::vector<std::unique_ptr<LfoDisplay>> lfoDisplays;
};

} // namespace superjx::plugin::ui
