// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"
#include "plugin/ui/Controls.hpp"
#include "plugin/ui/SegmentDisplay.hpp"

namespace superjx::plugin::ui
{

/// State of the MIDI connection: a display with a light for each port, which opens the menu of the settings, and the two
/// keys of the transport.
class ConnectionPanel final : public juce::Component
{
public:
    /// Takes its place on the canvas. The relay must live longer.
    explicit ConnectionPanel(SessionRelay& sessionRelay);

    /// Shows the ports, the channel and the transport of the relay.
    void refresh();

    [[nodiscard]] const SegmentDisplay& stateDisplay() const noexcept;
    [[nodiscard]] KeyButton& transportKey(editor::Transport transport) noexcept;

    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    void openMenu();
    void addKey(KeyButton& key, editor::Transport transport, juce::Rectangle<int> area);
    [[nodiscard]] juce::Rectangle<int> keyColumn() const;

    SessionRelay& relay;
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    SegmentDisplay display{DisplayKind::connectionState};
    KeyButton sysExKey;
    KeyButton nrpnKey;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConnectionPanel)
};

} // namespace superjx::plugin::ui
