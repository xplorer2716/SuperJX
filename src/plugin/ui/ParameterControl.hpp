// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/EditorSession.hpp"
#include "plugin/ui/Controls.hpp"

#include <memory>
#include <string>
#include <vector>

namespace superjx::plugin::ui
{

/// Control of one parameter of the sound, or of two that belong together: it shows the value of the session and gives it the
/// choices of the user. It holds no value of its own.
class ParameterControl final
{
public:
    /// The session and the descriptions must live longer.
    ParameterControl(editor::EditorSession& editingSession, const ControlPlace& controlPlace, editor::Target target,
                     design::Colour accent);
    ParameterControl(const ParameterControl&) = delete;
    ParameterControl& operator=(const ParameterControl&) = delete;
    ~ParameterControl() = default;

    /// What the window shows, placed on the canvas at first.
    [[nodiscard]] juce::Component& component() const noexcept;

    /// Its parameter; the first one, if it has two.
    [[nodiscard]] const jx10::Parameter& parameter() const noexcept;

    /// Value as the JX-10 shows it, or nothing if it is unknown.
    [[nodiscard]] std::string valueText() const;

    /// Tells whether one of these SysEx numbers is that of a parameter of this control.
    [[nodiscard]] bool isConcernedBy(const std::vector<int>& numbers) const;

    /// Shows the value of the session, without any notification.
    void refresh();

    /// Greys the control if the chosen transport cannot send its value.
    void refreshAvailability();
    [[nodiscard]] bool isAvailable() const;

private:
    [[nodiscard]] int shownStep() const;
    [[nodiscard]] int positionOf(int value) const;
    void move(int position);
    void choose(int step);

    editor::EditorSession& session;
    const ControlPlace place;
    const editor::ParameterId identifier;
    // One of them only
    std::unique_ptr<ValueSlider> slider;
    std::unique_ptr<StepSelector> selector;
};

} // namespace superjx::plugin::ui
