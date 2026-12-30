// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Controls.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/WaveShapes.hpp"

#include <utility>

namespace superjx::plugin::ui
{

namespace
{

/// JUCE rectangle of a place of the layout (DEC-GUI-003).
juce::Rectangle<int> toRectangle(const Area& area)
{
    return {area.x, area.y, area.width, area.height};
}

/// Text of a description, which is in UTF-8 (RQ-GUI-003).
juce::String toText(const std::string& text)
{
    return juce::String::fromUTF8(text.c_str());
}

/// The keyboard reaches a control with the Tab key; a press of the mouse shows no ring (RQ-DSN-005).
void makeFocusable(juce::Component& component)
{
    component.setWantsKeyboardFocus(true);
    component.setMouseClickGrabsKeyboardFocus(false);
}

} // namespace

// RQ-GUI-003, DEC-DSN-005, DEC-GUI-003
ValueSlider::ValueSlider(const ControlPlace& place, int minimum, int maximum)
    : juce::Slider(LinearVertical, NoTextBox),
      figure{toText(place.parameter->caption), place.isSigned, place.startsScale, place.endsScale}
{
    setLookAndFeel(&look.get());
    setTitle(toText(place.parameter->name));
    setRange(minimum, maximum, 1);
    makeFocusable(*this);
    setBounds(toRectangle(place.area));
    // The cap follows the pointer unit for unit
    setMouseDragSensitivity(juce::roundToInt(design::sizeControlHeight - 2 * design::sizeSliderEnd));
}

// DEC-DSN-005: JUCE wants no component to refer to a LookAndFeel that goes.
ValueSlider::~ValueSlider()
{
    setLookAndFeel(nullptr);
}

// RQ-GUI-024
juce::Rectangle<int> ValueSlider::captionArea() const
{
    return getLocalBounds().withHeight(juce::roundToInt(design::spaceLoose));
}

// RQ-GUI-003, RQ-DSN-005
void ValueSlider::paint(juce::Graphics& g)
{
    look->drawSlider(g, getLocalBounds().toFloat(), figure, proportion(), ControlState::of(*this));
}

// RQ-GUI-003: a press that is not in the middle of the cap must not change the value.
void ValueSlider::mouseDown(const juce::MouseEvent& event)
{
    const auto cap = ControlLookAndFeel::sliderCap(getLocalBounds().toFloat(), proportion());
    setSliderSnapsToMousePosition(!cap.contains(event.position));
    juce::Slider::mouseDown(event);
}

// RQ-DSN-005
void ValueSlider::focusGained(FocusChangeType)
{
    repaint();
}

// RQ-DSN-005
void ValueSlider::focusLost(FocusChangeType)
{
    repaint();
}

// RQ-GUI-003
float ValueSlider::proportion()
{
    return static_cast<float>(valueToProportionOfLength(getValue()));
}

// RQ-GUI-003, DEC-DSN-005
KeyButton::KeyButton(KeyFigure keyFigure) : juce::Button(keyFigure.text), figure(std::move(keyFigure))
{
    makeFocusable(*this);
}

// RQ-DSN-005: the same state again asks for no drawing.
void KeyButton::setLit(bool isLit)
{
    if (std::exchange(figure.isLit, isLit) != isLit)
        repaint();
}

// RQ-DSN-005
bool KeyButton::isLit() const noexcept
{
    return figure.isLit;
}

// RQ-DSN-005, DEC-DSN-005
void KeyButton::paintButton(juce::Graphics& g, bool isOver, bool isDown)
{
    look->drawKey(g, getLocalBounds().toFloat(), figure, {isEnabled(), isOver, isDown, hasKeyboardFocus(true)});
}

// RQ-GUI-003, RQ-GUI-020, RQ-DSN-006, DEC-GUI-003
StepSelector::StepSelector(const ControlPlace& place, design::Colour accent)
    : caption(toText(place.parameter->caption)), isSingleKey(place.kind == ControlKind::key)
{
    const auto whole = toRectangle(place.area);
    setBounds(whole);
    setTitle(toText(place.parameter->name));
    for (std::size_t index = 0; index < place.targets.size(); ++index)
    {
        auto target = toRectangle(place.targets[index]) - whole.getPosition();
        const auto text = isSingleKey ? caption : toText(place.steps[index]).toUpperCase();
        KeyFigure figure{text, {}, accent, isSingleKey ? LightPlace::above : LightPlace::left};
        if (!isSingleKey)
            figure.wave = waveShapeOf(*place.parameter, place.steps[index]);
        auto& key = *buttons.emplace_back(std::make_unique<KeyButton>(std::move(figure)));
        if (isSingleKey)
            target.setTop(0); // room for its light
        else if (columns.empty() || columns.back().getX() != target.getX())
            columns.push_back(target);
        else
            columns.back() = columns.back().getUnion(target);
        key.setBounds(target);
        key.onClick = [this, index] { keyPressedAt(static_cast<int>(index)); };
        addAndMakeVisible(key);
    }
}

// RQ-GUI-003, RQ-DSN-005
void StepSelector::show(int newStep)
{
    step = newStep;
    for (std::size_t index = 0; index < buttons.size(); ++index)
        buttons[index]->setLit(isSingleKey ? step > 0 : std::cmp_equal(index, step));
}

// RQ-GUI-003
int StepSelector::shownStep() const noexcept
{
    return step;
}

// RQ-DSN-012
const std::vector<std::unique_ptr<KeyButton>>& StepSelector::keys() const noexcept
{
    return buttons;
}

// RQ-GUI-003, RQ-GUI-024: above the keys, not above the lights
juce::Rectangle<int> StepSelector::captionArea() const
{
    if (isSingleKey)
        return getLocalBounds();
    return getLocalBounds().withTrimmedLeft(juce::roundToInt(design::sizeLightSpace)).withHeight(juce::roundToInt(design::spaceLoose));
}

// RQ-GUI-003, RQ-DSN-005: the keys draw themselves over their frames.
void StepSelector::paint(juce::Graphics& g)
{
    if (isSingleKey)
        return;
    look->drawCaption(g, caption, captionArea().toFloat(), isEnabled());
    for (const auto& column : columns)
        look->drawKeyFrame(g, column.toFloat());
}

// RQ-DSN-005
void StepSelector::enablementChanged()
{
    repaint();
}

// RQ-GUI-003
void StepSelector::keyPressedAt(int index)
{
    if (onChoice)
        onChoice(isSingleKey ? (step > 0 ? 0 : 1) : index);
}

} // namespace superjx::plugin::ui
