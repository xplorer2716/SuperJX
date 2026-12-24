// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

namespace superjx::plugin::ui
{

/// Axis of one straight stroke of a character, slant included. Both coordinates are fractions of the width of the cell, so
/// that the vertical one goes from 0 to 4/3.
struct Stroke
{
    float startX;
    float startY;
    float endX;
    float endY;
};

/// Centre of a round dot, in the same units.
struct Dot
{
    float x;
    float y;
};

/// What is drawn in one cell.
struct Shape
{
    std::vector<Stroke> strokes;
    std::vector<Dot> dots;
};

/// First and last characters that a display can draw.
inline constexpr char firstCharacter = ' ';
inline constexpr char lastCharacter = '~';

/// Everything that a cell can light: its fourteen segments and its point.
[[nodiscard]] Shape wholeCell();

/// Lit parts of a character from firstCharacter to lastCharacter; none for the space and for any other character.
[[nodiscard]] Shape shapeOf(char character);

} // namespace superjx::plugin::ui
