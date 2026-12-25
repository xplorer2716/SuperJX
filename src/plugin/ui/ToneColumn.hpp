// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/ControlSections.hpp"
#include "plugin/ui/SegmentDisplay.hpp"

namespace superjx::plugin::ui
{

/// Column of a Tone: its letter, its title, its name, and its sections with their controls.
class ToneColumn final : public juce::Component
{
public:
    /// Takes its place on the canvas. The target is a Tone; the relay must live longer.
    ToneColumn(SessionRelay& sessionRelay, editor::Target tone);

    [[nodiscard]] editor::Target target() const noexcept;
    [[nodiscard]] const std::vector<std::unique_ptr<ParameterControl>>& controls() const noexcept;

    /// Drawing of the LFO.
    [[nodiscard]] const std::vector<std::unique_ptr<LfoDisplay>>& lfos() const noexcept;

    /// Drawings of the envelopes 1 and 2.
    [[nodiscard]] const std::vector<std::unique_ptr<EnvelopeDisplay>>& envelopes() const noexcept;

    [[nodiscard]] SegmentDisplay& nameDisplay() noexcept;

    /// Shows the new values of a change of this Tone.
    void refresh(const editor::SoundChange& change);

    /// Allows the entry of the name only if the chosen transport can send it.
    void refreshAvailability();

    void paint(juce::Graphics& g) override;

private:
    void showName();

    SessionRelay& relay;
    const editor::Target shownTone;
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    juce::SharedResourcePointer<Fonts> fonts;
    ControlSections sections;
    SegmentDisplay name{DisplayKind::toneName};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ToneColumn)
};

} // namespace superjx::plugin::ui
