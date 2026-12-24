// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/EditorSession.hpp"
#include "plugin/ui/Controls.hpp"

#include <memory>

namespace superjx::plugin::ui
{

/// Control of one parameter of the sound: it shows the value of the session and gives it the choices of the user. It holds
/// no value of its own.
class ParameterControl final
{
public:
    /// The session and the descriptions must live longer.
    ParameterControl(editor::EditorSession& editingSession, const ControlPlace& place, editor::Target target,
                     design::Colour accent);
    ParameterControl(const ParameterControl&) = delete;
    ParameterControl& operator=(const ParameterControl&) = delete;
    ~ParameterControl() = default;

    /// What the window shows, placed on the canvas at first.
    [[nodiscard]] juce::Component& component() const noexcept;

    [[nodiscard]] const jx10::Parameter& parameter() const noexcept;

    /// Shows the value of the session, without any notification.
    void refresh();

private:
    void change(int value);

    editor::EditorSession& session;
    const jx10::Parameter& description;
    const editor::ParameterId identifier;
    // One of them only
    std::unique_ptr<ValueSlider> slider;
    std::unique_ptr<StepSelector> selector;
};

} // namespace superjx::plugin::ui
