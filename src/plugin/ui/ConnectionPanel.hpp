// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"
#include "plugin/ui/Controls.hpp"
#include "plugin/ui/Fonts.hpp"
#include "plugin/ui/Light.hpp"

#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace superjx::plugin::ui
{

/// State of the MIDI connection: a line with a light for each port, which open the menu of the settings, and the two keys of the
/// transport. The lights brighten when messages pass.
class ConnectionPanel final : public juce::Component, private juce::Timer
{
public:
    /// Takes its place on the canvas. The relay must live longer. The lines of the ports do not change afterwards.
    explicit ConnectionPanel(SessionRelay& sessionRelay);

    /// Shows the ports, the channel and the transport of the relay.
    void refresh();

    /// Brightens the lights of the ports that have had a message since the last call, for a moment.
    void updateActivity(midi::TimePoint now);

    /// Texts of the line of a port as they are shown; empty if there is no such line.
    [[nodiscard]] juce::String line(editor::PortDirection direction) const;

    /// Name of the port of a line, cut to its room.
    [[nodiscard]] juce::String shownName(editor::PortDirection direction) const;
    [[nodiscard]] juce::Rectangle<float> nameRoom(editor::PortDirection direction) const;
    [[nodiscard]] LightState lightOf(editor::PortDirection direction) const;

    /// Area that opens the menu.
    [[nodiscard]] juce::Rectangle<int> menuArea() const;

    /// Menu of the settings, which ends with the entry of the About window.
    [[nodiscard]] juce::PopupMenu menu();

    /// How the menu is shown: it belongs to this panel, beside this area.
    [[nodiscard]] juce::PopupMenu::Options menuOptions();
    [[nodiscard]] KeyButton& transportKey(editor::Transport transport) noexcept;

    /// Help text of a place of the panel; empty if there is none.
    [[nodiscard]] juce::String helpAt(juce::Point<int> place) const;

    /// Called when the user asks for the About window.
    std::function<void()> onAbout;

    void paint(juce::Graphics& g) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    /// What is shown of a port.
    struct Line
    {
        editor::PortDirection direction = editor::PortDirection::input;
        PortState state{};
        juce::String end{}; ///< Channel or failure, never cut.
        std::uint32_t messages = 0;
        std::optional<midi::TimePoint> brightAt{}; ///< Last message, while the light is bright.
    };

    void timerCallback() override;
    void openMenu();
    void addKey(KeyButton& key, editor::Transport transport, juce::Rectangle<int> area);
    void setPointerOver(bool isOver);
    [[nodiscard]] const Line* find(editor::PortDirection direction) const;
    [[nodiscard]] juce::Rectangle<float> areaOf(const Line& line) const;
    [[nodiscard]] juce::Rectangle<float> roomOf(const Line& line) const;
    [[nodiscard]] juce::Rectangle<int> keyColumn() const;
    [[nodiscard]] juce::Rectangle<float> captionOfKeys() const;

    SessionRelay& relay;
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    juce::SharedResourcePointer<Fonts> fonts;
    std::vector<Line> lines;
    bool isPointerOver = false;
    KeyButton sysExKey;
    KeyButton nrpnKey;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConnectionPanel)
};

} // namespace superjx::plugin::ui
