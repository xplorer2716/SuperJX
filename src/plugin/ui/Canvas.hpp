// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/AlphaDial.hpp"
#include "plugin/ui/CommandStrip.hpp"
#include "plugin/ui/ConnectionPanel.hpp"
#include "plugin/ui/HelpTip.hpp"
#include "plugin/ui/Panel.hpp"
#include "plugin/ui/PatchArea.hpp"
#include "plugin/ui/ToneColumn.hpp"

#include <string>

namespace superjx::plugin::ui
{

/// Whole content of the window, at a fixed logical size: nothing on it knows the scale.
class Canvas final : public juce::Component
{
public:
    /// The relay must live longer.
    explicit Canvas(SessionRelay& sessionRelay);
    ~Canvas() override;

    /// Shows the new values of a change.
    void soundChanged(const editor::SoundChange& change);

    /// Shows the ports, the channel, the transport, and what this transport can send.
    void connectionChanged();

    [[nodiscard]] ConnectionPanel& connection() noexcept;

    [[nodiscard]] SegmentDisplay& mainDisplay() noexcept;

    [[nodiscard]] AlphaDial& alphaDial() noexcept;

    /// Controls of a target.
    [[nodiscard]] const std::vector<std::unique_ptr<ParameterControl>>& controls(editor::Target target) const noexcept;

    /// Column of a Tone; only for a Tone.
    [[nodiscard]] ToneColumn& column(editor::Target tone) noexcept;
    [[nodiscard]] CommandStrip& commands() noexcept;
    [[nodiscard]] PatchArea& patch() noexcept;

    /// Help text of a place of the canvas; empty if there is none.
    [[nodiscard]] juce::String helpAt(juce::Point<int> place) const;
    [[nodiscard]] HelpTip& help() noexcept;

private:
    void drawMarks(juce::Graphics& g) const;
    void showPatchName();
    void refreshPatchNameEntry();
    void keepEditedValue(const editor::SoundChange& change);
    void showEditedLine();
    void connectDial();
    void refreshDial();

    SessionRelay& relay;
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    Panel panel;
    SegmentDisplay display{DisplayKind::main};
    ConnectionPanel connectionPanel;
    ToneColumn columnA;
    ToneColumn columnB;
    CommandStrip commandStrip;
    PatchArea patchArea;
    AlphaDial dial;
    HelpTip helpTip;
    std::string lastEditedLine; ///< Shown again after the warning of a blocked sending.
    ParameterControl* lastEdited = nullptr; ///< One of the controls, which live as long as the canvas.

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Canvas)
};

} // namespace superjx::plugin::ui
