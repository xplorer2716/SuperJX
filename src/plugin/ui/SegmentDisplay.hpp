// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/CharacterPainter.hpp"
#include "plugin/ui/DisplayLayout.hpp"
#include "plugin/ui/NameEntry.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <optional>
#include <vector>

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

    /// Changes one line, from 0. What goes beyond the last column is not shown. The first line of a name being typed changes
    /// at the end of the entry.
    void setLine(int line, const juce::String& text);
    [[nodiscard]] juce::String line(int line) const;

    /// Lights or not the point of a cell, whatever its character: the mark of an edited value on the JX-10.
    void setEditMark(int line, int column, bool isMarked);

    /// Lets the user type another name on the first line after a double click on it. The Enter key gives the name to the
    /// function, without completing it; the Escape key and the loss of the keyboard give it up. A length of 0 allows none.
    void allowEntry(std::size_t greatestLength, std::function<void(const std::string& name)> whenEntered);

    /// Ends the entry of a name, if there is one, and shows the current name again.
    void giveUpEntry();

    /// Name being typed, or nothing.
    [[nodiscard]] const std::optional<NameEntry>& entry() const noexcept;

    /// Draws on the parent, around the bounds of this component: shadow of the main display, lit line below a flat one.
    void paintSurroundings(juce::Graphics& g) const;

    void paint(juce::Graphics& g) override;
    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void focusLost(FocusChangeType cause) override;
    void enablementChanged() override;

private:
    [[nodiscard]] bool isRaised() const;
    [[nodiscard]] juce::Rectangle<float> glassArea() const;
    void paintRaisedFrame(juce::Graphics& g, float scale);
    void paintFlatFrame(juce::Graphics& g) const;
    void paintStrip(juce::Graphics& g, juce::Rectangle<float> area, float scale);
    void paintCharacters(juce::Graphics& g, float scale);
    void paintCursor(juce::Graphics& g, float scale) const;
    void setPointerOver(bool isOver);
    void startEntry();
    void endEntry(bool isAccepted);
    void showEntry();
    [[nodiscard]] juce::StringArray shownLines() const;

    const DisplayMeasures measures;
    juce::StringArray lines;
    std::vector<juce::Point<int>> editMarks;
    bool isPointerOver = false;

    std::optional<NameEntry> nameEntry;
    std::size_t greatestNameLength = 0;
    std::function<void(const std::string&)> onNameEntered;

    CharacterPainter painter;
    juce::Image characters;
    float charactersScale = 0;
    juce::Image grain;
    juce::Image texture;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SegmentDisplay)
};

} // namespace superjx::plugin::ui
