// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/ControlSections.hpp"

namespace superjx::plugin::ui
{

/// Controls of the Patch, below both columns. They are greyed while the chosen transport cannot send them.
class PatchArea final : public juce::Component
{
public:
    /// Takes its place on the canvas. The relay must live longer.
    explicit PatchArea(SessionRelay& sessionRelay);

    [[nodiscard]] const std::vector<std::unique_ptr<ParameterControl>>& controls() const noexcept;

    /// Reason written in the titles, or nothing if the controls are available.
    [[nodiscard]] const juce::String& reason() const noexcept;

    /// Shows the new values of a change of the Patch.
    void refresh(const editor::SoundChange& change);

    /// Shows whether the chosen transport can send the controls.
    void refreshAvailability();

    void paint(juce::Graphics& g) override;

private:
    juce::String shownReason;
    ControlSections sections;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatchArea)
};

} // namespace superjx::plugin::ui
