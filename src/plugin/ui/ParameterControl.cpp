// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ParameterControl.hpp"

#include <algorithm>
#include <string>
#include <string_view>

namespace superjx::plugin::ui
{

namespace
{

constexpr int noStep = -1;
/// The other control with two parameters is that of the bend range (RQ-GUI-007).
constexpr std::string_view keyModeId = "patch.common.keyMode";

/// Last position of a slider, from its description or from its steps (RQ-GUI-003).
int highestOf(const ControlPlace& place)
{
    return place.values.empty() ? place.parameter->maximum : static_cast<int>(place.values.size()) - 1;
}

/// First position of a slider (RQ-GUI-003).
int lowestOf(const ControlPlace& place)
{
    return place.values.empty() ? place.parameter->minimum : 0;
}

} // namespace

// RQ-GUI-003, DEC-GUI-003, DEC-GUI-004
ParameterControl::ParameterControl(editor::EditorSession& editingSession, const ControlPlace& controlPlace,
                                   editor::Target target, design::Colour accent)
    : session(editingSession), place(controlPlace), identifier{target, controlPlace.parameter->sysexNumber}
{
    if (place.kind == ControlKind::slider)
    {
        slider = std::make_unique<ValueSlider>(place, lowestOf(place), highestOf(place));
        slider->onValueChange = [this] { move(juce::roundToInt(slider->getValue())); };
        slider->onDragStart = [this] { hold(true); };
        slider->onDragEnd = [this] { hold(false); };
    }
    else
    {
        selector = std::make_unique<StepSelector>(place, accent);
        selector->onChoice = [this](int step) { choose(step); };
    }
    refresh();
}

// RQ-STA-010: the window can go while a slider is held.
ParameterControl::~ParameterControl()
{
    hold(false);
}

// DEC-GUI-003
juce::Component& ParameterControl::component() const noexcept
{
    if (slider != nullptr)
        return *slider;
    return *selector;
}

// RQ-GUI-024
juce::Rectangle<int> ParameterControl::captionArea() const
{
    return slider ? slider->captionArea() : selector->captionArea();
}

// RQ-GUI-003
const jx10::Parameter& ParameterControl::parameter() const noexcept
{
    return *place.parameter;
}

// RQ-GUI-009, RQ-PRM-006, RQ-PAT-002, RQ-PAT-003
std::string ParameterControl::valueText() const
{
    if (selector != nullptr)
    {
        const int step = shownStep();
        return step == noStep ? std::string{} : place.steps[static_cast<std::size_t>(step)];
    }
    const auto value = session.value(identifier);
    return value ? place.parameter->displayText(*value) : std::string{};
}

// RQ-GUI-007, DEC-GUI-004
bool ParameterControl::isConcernedBy(const std::vector<int>& numbers) const
{
    const auto holds = [&numbers](const jx10::Parameter* parameter)
    { return parameter != nullptr && std::ranges::find(numbers, parameter->sysexNumber) != numbers.end(); };
    return holds(place.parameter) || holds(place.extension);
}

// RQ-GUI-017, RQ-GUI-013: several values of the MIDI range can have the same text, and a step must be seen on the display.
void ParameterControl::step(int direction)
{
    if (!isAvailable())
        return;
    if (selector != nullptr)
    {
        const int shown = shownStep();
        if (shown != noStep && juce::isPositiveAndBelow(shown + direction, static_cast<int>(place.steps.size())))
            choose(shown + direction);
        return;
    }
    const auto value = session.value(identifier);
    if (!value)
        return;
    const auto shown = valueText();
    for (int next = positionOf(*value) + direction; next >= lowestOf(place) && next <= highestOf(place); next += direction)
        if (place.parameter->displayText(valueAt(next)) != shown)
        {
            move(next);
            return;
        }
}

// RQ-PRM-004, RQ-MID-008, DEC-GUI-004: an unknown value lights no key, and leaves a slider at its lowest position.
void ParameterControl::refresh()
{
    if (selector != nullptr)
    {
        selector->show(shownStep());
        return;
    }
    const auto value = session.value(identifier);
    slider->setValue(value ? positionOf(*value) : lowestOf(place), juce::dontSendNotification);
}

// RQ-GUI-013, RQ-MID-004, RQ-STA-010
void ParameterControl::refreshAvailability()
{
    component().setEnabled(isAvailable());
    if (!isAvailable())
        hold(false); // a slider that is greyed does not tell its release
}

// RQ-GUI-013, RQ-MID-004
bool ParameterControl::isAvailable() const
{
    return !session.unavailability(identifier).has_value();
}

// RQ-PRM-004, RQ-PAT-002, RQ-PAT-003: the first step of an extension, or an unknown one, lets the first parameter decide.
int ParameterControl::shownStep() const
{
    if (place.extension != nullptr)
    {
        const auto value = session.value({identifier.target, place.extension->sysexNumber});
        const auto step = value ? place.extension->stepAt(*value) : 0;
        if (step > 0)
            return static_cast<int>(place.parameter->steps.size() + step) - 1;
    }
    const auto value = session.value(identifier);
    return value ? static_cast<int>(place.parameter->stepAt(*value)) : noStep;
}

// RQ-GUI-003, RQ-PRM-004: a value between two steps has the position of the step that the JX-10 uses.
int ParameterControl::positionOf(int value) const
{
    if (place.values.empty())
        return value;
    const int stepValue = place.parameter->steps[place.parameter->stepAt(value)].value;
    return static_cast<int>(std::ranges::find(place.values, stepValue) - place.values.begin());
}

// RQ-GUI-003
int ParameterControl::valueAt(int position) const
{
    return place.values.empty() ? position : place.values[static_cast<std::size_t>(position)];
}

// RQ-STA-010
void ParameterControl::hold(bool isHeldNow)
{
    if (isHeld == isHeldNow)
        return;
    isHeld = isHeldNow;
    session.holdParameter(isHeldNow ? std::optional(identifier) : std::nullopt);
}

// RQ-TON-001, RQ-PAT-001, DEC-GUI-004: the session tells the change, which refreshes this control; a refused one gives the
// value back.
void ParameterControl::move(int position)
{
    if (!session.change(identifier, valueAt(position), editor::Origin::user))
        refresh();
    if (onEdit)
        onEdit();
}

// RQ-TON-001, RQ-PAT-001, RQ-PAT-002, RQ-PAT-003: the session knows which values two parameters take together.
void ParameterControl::choose(int step)
{
    const auto index = static_cast<std::size_t>(step);
    if (place.extension == nullptr)
    {
        if (!session.change(identifier, place.parameter->steps[index].value, editor::Origin::user))
            refresh();
    }
    else if (place.parameter->id == keyModeId)
        session.chooseKeyMode(static_cast<editor::KeyMode>(step));
    else if (!session.chooseBendRange(std::stoi(place.steps[index])))
        refresh();
    if (onEdit)
        onEdit();
}

} // namespace superjx::plugin::ui
