// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"
#include "plugin/ui/Controls.hpp"

#include <optional>

namespace superjx::plugin::ui
{

/// Way of a step through the numbers of the Patches.
enum class StepWay
{
    up,
    down
};

/// Commands between the columns of the Tones: step to another Patch, copy of a Tone to the other one, and link.
class CommandStrip final : public juce::Component
{
public:
    /// Takes its place on the canvas. The relay must live longer.
    explicit CommandStrip(SessionRelay& sessionRelay);

    /// Key that copies this Tone to the other one; only for a Tone.
    [[nodiscard]] KeyButton& copyKey(editor::Target source) noexcept;
    [[nodiscard]] KeyButton& linkKey() noexcept;

    /// Key that loads the next Patch, or the previous one.
    [[nodiscard]] KeyButton& stepKey(StepWay way) noexcept;

    /// Greys the copies if the chosen transport cannot send a whole Tone, and the steps as below.
    void refreshAvailability();

    /// Greys the steps that lead nowhere, and both without an open output.
    void refreshSteps();

    /// Help text of a place of the strip; empty if there is none.
    [[nodiscard]] juce::String helpAt(juce::Point<int> place) const;

    void paint(juce::Graphics& g) override;

private:
    void placeStepKey(KeyButton& key, StepWay way);
    void placeCopyKey(KeyButton& key, editor::Target source, int position);
    [[nodiscard]] bool isStepAvailable() const;
    [[nodiscard]] std::optional<int> numberAfter(StepWay way) const;
    void step(StepWay way);
    [[nodiscard]] juce::PopupMenu::Options questionAt(KeyButton& key);
    void askForCopy(KeyButton& key, editor::Target source);
    void toggleLink();

    SessionRelay& relay;
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    KeyButton stepUp;
    KeyButton stepDown;
    KeyButton copyFromA;
    KeyButton copyFromB;
    KeyButton link;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CommandStrip)
};

} // namespace superjx::plugin::ui
