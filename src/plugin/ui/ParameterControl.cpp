// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ParameterControl.hpp"

namespace superjx::plugin::ui
{

namespace
{
constexpr int noStep = -1;
} // namespace

// RQ-GUI-003, DEC-GUI-003, DEC-GUI-004
ParameterControl::ParameterControl(editor::EditorSession& editingSession, const ControlPlace& place, editor::Target target,
                                   design::Colour accent)
    : session(editingSession), description(*place.parameter), identifier{target, place.parameter->sysexNumber}
{
    if (place.kind == ControlKind::slider)
    {
        slider = std::make_unique<ValueSlider>(place, description.minimum, description.maximum);
        slider->onValueChange = [this] { change(juce::roundToInt(slider->getValue())); };
    }
    else
    {
        selector = std::make_unique<StepSelector>(place, accent);
        selector->onChoice = [this](int step) { change(description.steps[static_cast<std::size_t>(step)].value); };
    }
    refresh();
}

// DEC-GUI-003
juce::Component& ParameterControl::component() const noexcept
{
    if (slider != nullptr)
        return *slider;
    return *selector;
}

// RQ-GUI-003
const jx10::Parameter& ParameterControl::parameter() const noexcept
{
    return description;
}

// RQ-PRM-004, RQ-MID-008, DEC-GUI-004: an unknown value lights no key, and leaves a slider at its lowest value.
void ParameterControl::refresh()
{
    const auto value = session.value(identifier);
    if (slider != nullptr)
        slider->setValue(value.value_or(description.minimum), juce::dontSendNotification);
    else
        selector->show(value ? static_cast<int>(description.stepAt(*value)) : noStep);
}

// RQ-TON-001, DEC-GUI-004: the session tells the change, which refreshes this control; a refused one gives the value back.
void ParameterControl::change(int value)
{
    if (!session.change(identifier, value, editor::Origin::user))
        refresh();
}

} // namespace superjx::plugin::ui
