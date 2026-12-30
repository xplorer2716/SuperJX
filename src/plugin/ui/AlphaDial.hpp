// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/ControlLookAndFeel.hpp"

#include <functional>
#include <optional>

namespace superjx::plugin::ui
{

/// Endless dial, which gives steps and holds no value. The user turns it around its middle, with the wheel, or with the arrows
/// of the keyboard.
class AlphaDial final : public juce::Component
{
public:
    /// Takes its place on the canvas.
    AlphaDial();

    /// Told of each step: 1 to the right, -1 to the left.
    std::function<void(int direction)> onStep;

    /// Draws its name, which never changes, on the canvas.
    void paintSurroundings(juce::Graphics& g) const;

    /// Area of its name on the canvas.
    [[nodiscard]] juce::Rectangle<int> nameArea() const;

    void paint(juce::Graphics& g) override;
    bool hitTest(int x, int y) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void enablementChanged() override;
    void focusGained(FocusChangeType cause) override;
    void focusLost(FocusChangeType cause) override;

private:
    [[nodiscard]] std::optional<float> angleOf(juce::Point<float> pointer) const;
    void turn(float steps);

    juce::SharedResourcePointer<ControlLookAndFeel> look;
    juce::SharedResourcePointer<Fonts> fonts;
    std::optional<float> pointerAngle; ///< Nothing while the pointer is too near the middle to tell a direction.
    float waitingSteps = 0;            ///< Part of a step already turned.
    int turnedSteps = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AlphaDial)
};

} // namespace superjx::plugin::ui
