// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "design/Colour.hpp"
#include "plugin/ui/Fonts.hpp"
#include "plugin/ui/PlotPoint.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <span>

namespace superjx::plugin::ui
{

/// What the user does with a control, and whether it can be used.
struct ControlState
{
    bool isEnabled = true;
    bool isOver = false;
    bool isPressed = false;
    bool isFocused = false;

    /// State of a component now.
    [[nodiscard]] static ControlState of(const juce::Component& component);
};

/// What distinguishes a slider from the others.
struct SliderFigure
{
    juce::String caption;
    bool isSigned = false;    ///< Its middle line is thicker.
    bool startsScale = false; ///< No slider on its left.
    bool endsScale = false;   ///< No slider on its right.
};

/// Place of the light of a key. A light on the left also means that the frame is common to several keys.
enum class LightPlace
{
    none,
    left,
    above
};

/// What distinguishes a key from the others.
struct KeyFigure
{
    juce::String text;
    juce::String afterArrow; ///< Printed after an arrow; empty for a key without arrow.
    design::Colour accent{}; ///< Colour of the caption.
    LightPlace light = LightPlace::none;
    bool isLit = false;
    bool isCommand = false;   ///< Larger caption.
    bool isArrowLeft = false; ///< The arrow points to the text before it.
    std::span<const PlotPoint> wave{}; ///< Corners of the wave above the text; empty for a key without wave.
};

/// Draws every control in every state, from the design tokens. Areas are in units of the logical canvas.
/// Owners share one instance with juce::SharedResourcePointer.
class ControlLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    ControlLookAndFeel();

    /// Slider with its caption above; the proportion goes from 0, at the bottom, to 1.
    void drawSlider(juce::Graphics& g, juce::Rectangle<float> area, const SliderFigure& figure, float proportion,
                    ControlState state) const;

    /// Key with its light. The frame of a key whose light is on the left is drawn apart, by drawKeyFrame().
    void drawKey(juce::Graphics& g, juce::Rectangle<float> area, const KeyFigure& figure, ControlState state) const;

    /// Black frame of a column of keys, whose lights are on the left in the same area.
    void drawKeyFrame(juce::Graphics& g, juce::Rectangle<float> column) const;

    /// Caption above a control, in the middle of an area that ends where the control starts.
    void drawCaption(juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, bool isEnabled) const;

    /// Title in the middle of a thin line, which fills the width of an area; a title without room for its line has none.
    void drawSectionTitle(juce::Graphics& g, const juce::String& title, juce::Rectangle<float> area, bool isEnabled) const;

    /// Title of a part of the Patch: a word, then the letter of its Tone on a small flat plate, in the middle of a line that
    /// has the accent of this Tone.
    void drawPartTitle(juce::Graphics& g, const juce::String& word, const juce::String& letter, juce::Rectangle<float> area,
                       design::Colour accent) const;

    /// Letter of a Tone on its flat plate, which is the area.
    void drawLetter(juce::Graphics& g, const juce::String& letter, juce::Rectangle<float> plate, design::Colour accent) const;

    /// Alpha dial, turned by an angle in radians.
    void drawDial(juce::Graphics& g, juce::Rectangle<float> area, float angle, ControlState state) const;

    /// Cap of a slider in its area, which the pointer takes.
    [[nodiscard]] static juce::Rectangle<float> sliderCap(juce::Rectangle<float> area, float proportion);

    /// Path of the middle of the cap of a slider.
    juce::Slider::SliderLayout getSliderLayout(juce::Slider& slider) override;

    juce::Font getPopupMenuFont() override;

    /// Rows of the menus are at least as high as the smallest target.
    void getIdealPopupMenuItemSize(const juce::String& text, bool isSeparator, int standardMenuItemHeight, int& idealWidth,
                                   int& idealHeight) override;

    // Window of the settings of the standalone program
    juce::Font getComboBoxFont(juce::ComboBox& list) override;
    juce::Font getTextButtonFont(juce::TextButton& button, int height) override;

    // Menu bar of the standalone program
    int getDefaultMenuBarHeight() override;
    juce::Font getMenuBarFont(juce::MenuBarComponent& menuBar, int itemIndex, const juce::String& itemText) override;
    int getMenuBarItemWidth(juce::MenuBarComponent& menuBar, int itemIndex, const juce::String& itemText) override;
    void drawMenuBarBackground(juce::Graphics& g, int width, int height, bool isMouseOverBar,
                               juce::MenuBarComponent& menuBar) override;
    void drawMenuBarItem(juce::Graphics& g, int width, int height, int itemIndex, const juce::String& itemText,
                         bool isMouseOverItem, bool isMenuOpen, bool isMouseOverBar,
                         juce::MenuBarComponent& menuBar) override;

private:
    juce::SharedResourcePointer<Fonts> fonts;
};

} // namespace superjx::plugin::ui
