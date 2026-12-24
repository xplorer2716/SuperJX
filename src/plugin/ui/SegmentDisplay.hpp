// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/CharacterPainter.hpp"
#include "plugin/ui/DisplayLayout.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

namespace superjx::plugin::ui
{

/// Fluorescent display: lines of characters on their glass, in a raised frame for the main display only.
///
/// Its size is set once, from the design tokens. What a display adds to the panel outside its bounds, such as the cast
/// shadow of the main one, never changes: the panel draws it in its own image with paintSurroundings().
class SegmentDisplay final : public juce::Component
{
public:
    explicit SegmentDisplay(DisplayKind kind);

    /// Changes one line, from 0. What goes beyond the last column is not shown.
    void setLine(int line, const juce::String& text);
    [[nodiscard]] juce::String line(int line) const;

    /// Draws on the parent, around the bounds of this component: shadow of the main display, lit line below a flat one.
    void paintSurroundings(juce::Graphics& g) const;

    void paint(juce::Graphics& g) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void enablementChanged() override;

private:
    [[nodiscard]] bool isRaised() const;
    void paintRaisedFrame(juce::Graphics& g, float scale);
    void paintFlatFrame(juce::Graphics& g) const;
    void paintStrip(juce::Graphics& g, juce::Rectangle<float> area, float scale);
    void paintCharacters(juce::Graphics& g, float scale);
    void setPointerOver(bool isOver);

    const DisplayMeasures measures;
    juce::StringArray lines;
    bool isPointerOver = false;

    CharacterPainter painter;
    juce::Image characters;
    float charactersScale = 0;
    juce::Image grain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SegmentDisplay)
};

} // namespace superjx::plugin::ui
