// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/ConnectionPanel.hpp"
#include "plugin/ui/Panel.hpp"
#include "plugin/ui/ToneColumn.hpp"

namespace superjx::plugin::ui
{

/// Whole content of the window, at a fixed logical size: nothing on it knows the scale.
class Canvas final : public juce::Component
{
public:
    /// The relay must live longer.
    explicit Canvas(SessionRelay& relay);
    ~Canvas() override;

    [[nodiscard]] ConnectionPanel& connection() noexcept;

    /// Column of a Tone; only for a Tone.
    [[nodiscard]] ToneColumn& column(editor::Target tone) noexcept;

private:
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    Panel panel;
    ConnectionPanel connectionPanel;
    ToneColumn columnA;
    ToneColumn columnB;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Canvas)
};

} // namespace superjx::plugin::ui
