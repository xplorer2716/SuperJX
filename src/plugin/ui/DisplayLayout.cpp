// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/DisplayLayout.hpp"

#include "design/Tokens.hpp"

#include <algorithm>
#include <cmath>

namespace superjx::plugin::ui
{

namespace
{

/// Largest whole number of pixels in a length, at least 1 (RQ-DSN-008, DEC-DSN-008, FACT-XPC-1177).
int wholePixels(float length, float scale)
{
    // JUCE computes the scale with a square root: 1.9999999 must give the same cells as 2
    constexpr float roundingError = 0.001F;
    return std::max(1, static_cast<int>(std::floor(length * scale + roundingError)));
}

/// First pixel of a length centred on a position (RQ-DSN-008).
int centredOn(float centre, int length)
{
    return static_cast<int>(std::lround(centre - static_cast<float>(length) / 2));
}

} // namespace

// RQ-DSN-007, section 2.7 of FTR-DSN-001
float DisplayMeasures::width() const
{
    return 2 * (bevel + strip + padding) + static_cast<float>(columns) * cellWidth;
}

// RQ-DSN-007, section 2.7 of FTR-DSN-001
float DisplayMeasures::height() const
{
    return 2 * bevel + glassHeight;
}

// RQ-DSN-007, RQ-GUI-008, RQ-GUI-012: only the main display is raised (RQ-DSN-013).
DisplayMeasures measuresOf(DisplayKind kind)
{
    constexpr DisplayMeasures toneName{1, 10, design::displayCellWidth, design::displayCellHeight, design::displayLinePitch,
                                       design::displayPadding, design::displayNameHeight, 0, 0};
    switch (kind)
    {
    case DisplayKind::main:
        return {2, 32, design::displayCellWidth, design::displayCellHeight, design::displayLinePitch,
                design::displayPadding, design::displayGlassHeight, design::displayBevel, design::displayStrip};
    case DisplayKind::connectionState:
        return {2, 20, design::displayStateCellWidth,
                design::displayStateCellWidth * design::displayCellHeight / design::displayCellWidth,
                design::displayStateLinePitch, design::displayStatePadding, design::displayStateHeight, 0, 0};
    case DisplayKind::toneName:
        break;
    }
    return toneName;
}

// RQ-DSN-007, RQ-DSN-008, DEC-DSN-008
CellGrid gridAt(const DisplayMeasures& measures, float scale)
{
    CellGrid grid{};
    grid.cellWidth = wholePixels(measures.cellWidth, scale);
    grid.cellHeight = wholePixels(measures.cellHeight, scale);
    grid.linePitch = wholePixels(measures.linePitch, scale);
    grid.width = measures.columns * grid.cellWidth;
    grid.height = (measures.rows - 1) * grid.linePitch + grid.cellHeight;
    grid.left = centredOn(measures.width() * scale / 2, grid.width);
    grid.top = centredOn(measures.height() * scale / 2, grid.height);
    return grid;
}

} // namespace superjx::plugin::ui
