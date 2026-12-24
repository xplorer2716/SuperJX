// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/ControlSections.hpp"

namespace superjx::plugin::ui
{

/// Column of a Tone: its letter, its title, and its sections with their controls.
class ToneColumn final : public juce::Component
{
public:
    /// Takes its place on the canvas. The target is a Tone; the relay must live longer.
    ToneColumn(SessionRelay& relay, editor::Target tone);

    [[nodiscard]] editor::Target target() const noexcept;
    [[nodiscard]] const std::vector<std::unique_ptr<ParameterControl>>& controls() const noexcept;

    /// Shows the new values of a change of this Tone.
    void refresh(const editor::SoundChange& change);

    void paint(juce::Graphics& g) override;

private:
    const editor::Target shownTone;
    juce::SharedResourcePointer<Fonts> fonts;
    ControlSections sections;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ToneColumn)
};

} // namespace superjx::plugin::ui
