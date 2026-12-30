// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/ControlLayout.hpp"
#include "plugin/ui/ControlLookAndFeel.hpp"

#include <functional>
#include <memory>
#include <vector>

namespace superjx::plugin::ui
{

/// Slider of a parameter, with its caption. A press on its cap does not move it; a press elsewhere brings the cap there.
class ValueSlider final : public juce::Slider
{
public:
    /// Placed as the layout says, with whole values between two limits.
    ValueSlider(const ControlPlace& place, int minimum, int maximum);
    ~ValueSlider() override;

    /// Area of the caption, above the slider.
    [[nodiscard]] juce::Rectangle<int> captionArea() const;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void focusGained(FocusChangeType cause) override;
    void focusLost(FocusChangeType cause) override;

private:
    [[nodiscard]] float proportion();

    juce::SharedResourcePointer<ControlLookAndFeel> look;
    const SliderFigure figure;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ValueSlider)
};

/// One key, with its light if it has one.
class KeyButton final : public juce::Button
{
public:
    explicit KeyButton(KeyFigure keyFigure);

    /// Turns its light on or off.
    void setLit(bool isLit);
    [[nodiscard]] bool isLit() const noexcept;

    void paintButton(juce::Graphics& g, bool isOver, bool isDown) override;

private:
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    KeyFigure figure;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KeyButton)
};

/// Keys of a parameter with steps: one for each step, or a single one for Off and On.
class StepSelector final : public juce::Component
{
public:
    /// Placed as the layout says; the accent is the colour of the captions of the keys.
    StepSelector(const ControlPlace& place, design::Colour accent);

    /// Lights the key of a step, from 0, or none with a negative number. Nothing is told.
    void show(int step);
    [[nodiscard]] int shownStep() const noexcept;

    [[nodiscard]] const std::vector<std::unique_ptr<KeyButton>>& keys() const noexcept;

    /// Area of the caption: above the keys, or the whole key that holds its own.
    [[nodiscard]] juce::Rectangle<int> captionArea() const;

    /// Told of the step that the user chooses. The light changes with show() only.
    std::function<void(int step)> onChoice;

    void paint(juce::Graphics& g) override;
    void enablementChanged() override;

private:
    void keyPressedAt(int index);

    juce::SharedResourcePointer<ControlLookAndFeel> look;
    const juce::String caption;
    const bool isSingleKey;
    std::vector<std::unique_ptr<KeyButton>> buttons;
    std::vector<juce::Rectangle<int>> columns;
    int step = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StepSelector)
};

} // namespace superjx::plugin::ui
