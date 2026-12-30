// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/AlphaDial.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"

#include <cmath>
#include <cstdlib>
#include <utility>

namespace superjx::plugin::ui
{

namespace
{

constexpr int stepsInTurn = 36;
constexpr float stepAngle = juce::MathConstants<float>::twoPi / static_cast<float>(stepsInTurn);
/// What JUCE gives for one notch of a wheel.
constexpr float wheelNotch = 120.0F / 256.0F;

constexpr auto dialName = "\xCE\xB1-DIAL"; // Greek letter alpha, in UTF-8
constexpr auto dialTitle = "Alpha dial";

} // namespace

// RQ-GUI-017, RQ-DSN-005, section 2.3 of FTR-DSN-001: there is room around it for its shadow and for the ring of the focus.
AlphaDial::AlphaDial()
{
    setTitle(dialTitle);
    setWantsKeyboardFocus(true);
    setMouseClickGrabsKeyboardFocus(false);
    setRepaintsOnMouseActivity(true);
    setBounds(juce::Rectangle<float>{design::layoutDialInset, design::layoutDialOffset, design::sizeDialDiameter,
                                     design::sizeDialDiameter}
                  .expanded(design::spaceDefault)
                  .toNearestInt());
}

// RQ-GUI-017, RQ-DSN-014: the name is a mark.
void AlphaDial::paintSurroundings(juce::Graphics& g) const
{
    g.setFont(fonts->label());
    g.setColour(toJuce(design::textPrimary));
    g.drawSingleLineText(juce::String::fromUTF8(dialName), static_cast<int>(design::layoutDialNameInset),
                         static_cast<int>(design::layoutDialNameOffset));
}

// RQ-GUI-024
juce::Rectangle<int> AlphaDial::nameArea() const
{
    const float width = juce::GlyphArrangement::getStringWidth(fonts->label(), juce::String::fromUTF8(dialName));
    return juce::Rectangle<float>{design::layoutDialNameInset, design::layoutDialNameOffset - design::typeLabel, width, design::typeLabel}
        .expanded(design::spaceTight)
        .getSmallestIntegerContainer();
}

// RQ-GUI-017, RQ-DSN-005
void AlphaDial::paint(juce::Graphics& g)
{
    look->drawDial(g, getLocalBounds().toFloat(), static_cast<float>(turnedSteps) * stepAngle, ControlState::of(*this));
}

// RQ-GUI-017: the shadow is not the dial.
bool AlphaDial::hitTest(int x, int y)
{
    constexpr float radius = design::sizeDialDiameter / 2;
    return getLocalBounds().toFloat().getCentre().getDistanceFrom(juce::Point<int>{x, y}.toFloat()) <= radius;
}

// RQ-GUI-017: a press alone does not turn it.
void AlphaDial::mouseDown(const juce::MouseEvent& event)
{
    pointerAngle = angleOf(event.position);
    waitingSteps = 0;
}

// RQ-GUI-017: the hollow follows the finger, by the shortest way.
void AlphaDial::mouseDrag(const juce::MouseEvent& event)
{
    const auto earlier = std::exchange(pointerAngle, angleOf(event.position));
    if (earlier && pointerAngle)
        turn(std::remainder(*pointerAngle - *earlier, juce::MathConstants<float>::twoPi) / stepAngle);
}

// RQ-GUI-017: one step for each notch, whatever its length; a smooth wheel needs the length of a notch.
void AlphaDial::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    const float along = std::abs(wheel.deltaX) > std::abs(wheel.deltaY) ? -wheel.deltaX : wheel.deltaY;
    const float distance = wheel.isReversed ? -along : along;
    if (wheel.isSmooth)
        turn(distance / wheelNotch);
    else if (!juce::exactlyEqual(distance, 0.0F))
        turn(std::copysign(1.0F, distance));
}

// RQ-GUI-017, RQ-DSN-005
bool AlphaDial::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::upKey || key == juce::KeyPress::rightKey)
        turn(1);
    else if (key == juce::KeyPress::downKey || key == juce::KeyPress::leftKey)
        turn(-1);
    else
        return false;
    return true;
}

// RQ-DSN-005, RQ-GUI-013
void AlphaDial::enablementChanged()
{
    repaint();
}

// RQ-DSN-005
void AlphaDial::focusGained(FocusChangeType)
{
    repaint();
}

// RQ-DSN-005
void AlphaDial::focusLost(FocusChangeType)
{
    repaint();
}

// RQ-GUI-017: near the middle, a small move would be a large angle.
std::optional<float> AlphaDial::angleOf(juce::Point<float> pointer) const
{
    const auto centre = getLocalBounds().toFloat().getCentre();
    if (centre.getDistanceFrom(pointer) < design::spaceDefault)
        return std::nullopt;
    return centre.getAngleToPoint(pointer);
}

// RQ-GUI-017, RQ-GUI-013: what is not a whole step waits for the rest.
void AlphaDial::turn(float steps)
{
    if (!isEnabled())
        return;
    waitingSteps += steps;
    const int whole = static_cast<int>(waitingSteps);
    if (whole == 0)
        return;
    waitingSteps -= static_cast<float>(whole);
    turnedSteps = (turnedSteps + whole) % stepsInTurn;
    repaint();
    if (onStep)
        for (int step = 0; step < std::abs(whole); ++step)
            onStep(whole > 0 ? 1 : -1);
}

} // namespace superjx::plugin::ui
