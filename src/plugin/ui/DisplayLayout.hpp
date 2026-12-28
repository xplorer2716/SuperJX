// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace superjx::plugin::ui
{

/// The fluorescent displays of the window.
enum class DisplayKind
{
    main,
    toneName
};

/// Measures of a display, in units of the logical canvas.
struct DisplayMeasures
{
    int rows;
    int columns;
    float cellWidth;
    float cellHeight;
    float linePitch;
    float padding;     ///< glass on the left and on the right of the characters
    float glassHeight;
    float bevel;       ///< around the glass and the strips; 0 for a flat display
    float strip;       ///< on the left and on the right of the glass; 0 for a flat display
    int numberColumns; ///< last characters of the first line, for the program number

    [[nodiscard]] float width() const;
    [[nodiscard]] float height() const;
};

[[nodiscard]] DisplayMeasures measuresOf(DisplayKind kind);

/// Place of the character cells in physical pixels, from the upper left corner of the display.
struct CellGrid
{
    int left;
    int top;
    int cellWidth;
    int cellHeight;
    int linePitch;
    int width;
    int height;
};

/// Cells rounded down to whole pixels at a scale, and centred in the glass.
[[nodiscard]] CellGrid gridAt(const DisplayMeasures& measures, float scale);

} // namespace superjx::plugin::ui
