// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"
#include "plugin/ui/Controls.hpp"

namespace superjx::plugin::ui
{

/// Commands that concern both Tones, between their columns: copy of one to the other, and link.
class CommandStrip final : public juce::Component
{
public:
    /// Takes its place on the canvas. The relay must live longer.
    explicit CommandStrip(SessionRelay& sessionRelay);

    /// Key that copies this Tone to the other one; only for a Tone.
    [[nodiscard]] KeyButton& copyKey(editor::Target source) noexcept;
    [[nodiscard]] KeyButton& linkKey() noexcept;

    /// Greys the copies if the chosen transport cannot send a whole Tone.
    void refreshAvailability();

    void paint(juce::Graphics& g) override;

private:
    void placeCopyKey(KeyButton& key, editor::Target source, int position);
    void askForCopy(KeyButton& key, editor::Target source);
    void toggleLink();

    SessionRelay& relay;
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    KeyButton copyFromA;
    KeyButton copyFromB;
    KeyButton link;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CommandStrip)
};

} // namespace superjx::plugin::ui
