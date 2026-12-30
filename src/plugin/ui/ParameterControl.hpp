// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/EditorSession.hpp"
#include "plugin/ui/Controls.hpp"

#include <functional>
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
    ~ParameterControl();

    /// What the window shows, placed on the canvas at first.
    [[nodiscard]] juce::Component& component() const noexcept;

    /// Area of its caption, in the coordinates of its component.
    [[nodiscard]] juce::Rectangle<int> captionArea() const;

    /// Its parameter; the first one, if it has two.
    [[nodiscard]] const jx10::Parameter& parameter() const noexcept;

    /// Value as the JX-10 shows it, or nothing if it is unknown.
    [[nodiscard]] std::string valueText() const;

    /// Tells whether one of these SysEx numbers is that of a parameter of this control.
    [[nodiscard]] bool isConcernedBy(const std::vector<int>& numbers) const;

    /// Goes to the next value that the JX-10 shows, up with 1 or down with -1, as a move of the user. Nothing happens at a limit,
    /// or if the control is unavailable or its value unknown.
    void step(int direction);

    /// Told of each value that the user gives with this control, step() included.
    std::function<void()> onEdit;

    /// Shows the value of the session, without any notification.
    void refresh();

    /// Greys the control if the chosen transport cannot send its value.
    void refreshAvailability();
    [[nodiscard]] bool isAvailable() const;

private:
    [[nodiscard]] int shownStep() const;
    [[nodiscard]] int positionOf(int value) const;
    [[nodiscard]] int valueAt(int position) const;
    void hold(bool isHeldNow);
    void move(int position);
    void choose(int step);

    editor::EditorSession& session;
    const ControlPlace place;
    const editor::ParameterId identifier;
    bool isHeld = false; ///< The pointer moves the slider.
    // One of them only
    std::unique_ptr<ValueSlider> slider;
    std::unique_ptr<StepSelector> selector;
};

} // namespace superjx::plugin::ui
