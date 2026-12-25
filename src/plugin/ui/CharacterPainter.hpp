// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/DisplayLayout.hpp"
#include "plugin/ui/SegmentShapes.hpp"

#include <juce_graphics/juce_graphics.h>

#include <map>
#include <vector>

namespace superjx::plugin::ui
{

/// Lights of a fluorescent display; a transparent glow or haze draws none.
struct SegmentColours
{
    juce::Colour unlit;
    juce::Colour haze; ///< wide and weak, below the glow
    juce::Colour glow; ///< narrow, beside the segments
    juce::Colour lit;

    bool operator==(const SegmentColours&) const = default;
};

/// Draws the characters of a display, without the glass, in whole pixels. Each character is drawn once for a size and then
/// copied, so that all its copies are the same to the pixel.
class CharacterPainter
{
public:
    /// Pixels to leave around the cells for the glow that goes beyond them.
    [[nodiscard]] static int marginFor(int cellWidth);

    /// Transparent image of the cells of the grid, with the margin on each side. A character that a display cannot draw, or
    /// that is missing at the end of a line, leaves its cell unlit. Each mark lights the point of a cell: x is its column, y its
    /// line.
    [[nodiscard]] juce::Image paint(const juce::StringArray& lines, const std::vector<juce::Point<int>>& marks,
                                    const DisplayMeasures& measures, const CellGrid& grid, const SegmentColours& colours);

private:
    struct Glyph
    {
        juce::Image haze;
        juce::Image glow;
        juce::Image lit;
    };

    [[nodiscard]] Glyph glyphFrom(const Shape& shape) const;
    const Glyph& glyphOf(char character);

    int cellWidth = 0;
    SegmentColours colours;
    juce::Image unlitCell;
    Glyph mark;
    std::map<char, Glyph> glyphs;
};

} // namespace superjx::plugin::ui
