// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_graphics/juce_graphics.h>

#include <optional>

namespace superjx::plugin::ui
{

/// Fonts of the text styles of the design system, all made from the typeface included in the program.
///
/// Sizes are em sizes in units of the logical canvas, as the font-size of CSS: they are given to JUCE as point heights,
/// not as JUCE heights, which count from ascent to descent. The typeface is given to each font and never registered as
/// default, and fallback to a system typeface is disabled.
/// Owners share one instance with juce::SharedResourcePointer, so that JUCE can release the typeface with them.
class Fonts final
{
public:
    Fonts();

    /// Caption of a control or of a key, at its normal size.
    [[nodiscard]] juce::Font caption() const;

    /// Caption at a reduced size, such as one given by captionSizeFitting().
    [[nodiscard]] juce::Font caption(float size) const;

    /// Section title and name of the dial.
    [[nodiscard]] juce::Font label() const;

    /// Caption of a command key and line below the wordmark.
    [[nodiscard]] juce::Font labelStrong() const;

    /// Line about the firmware in the About window, with the space between its letters.
    [[nodiscard]] juce::Font wordmarkNote() const;

    /// Menu bar and menus.
    [[nodiscard]] juce::Font menu() const;

    /// Letter and title of a column.
    [[nodiscard]] juce::Font title() const;

    /// Largest caption size, from the normal one down to the smallest one, at which a text is not wider than a width;
    /// nothing if it is too wide even at the smallest one.
    [[nodiscard]] std::optional<float> captionSizeFitting(const juce::String& text, float width) const;

private:
    juce::Typeface::Ptr regular;
    juce::Typeface::Ptr strong;
};

} // namespace superjx::plugin::ui
