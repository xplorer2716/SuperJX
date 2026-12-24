// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"
#include "plugin/ui/ParameterControl.hpp"

#include <memory>
#include <vector>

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
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    juce::SharedResourcePointer<Fonts> fonts;
    std::vector<SectionPlace> sections;
    std::vector<std::unique_ptr<ParameterControl>> parameterControls;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ToneColumn)
};

} // namespace superjx::plugin::ui
