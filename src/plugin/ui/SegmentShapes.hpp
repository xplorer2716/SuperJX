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

/// First and last characters that a display can draw.
inline constexpr char firstCharacter = ' ';
inline constexpr char lastCharacter = '~';

/// The sixteen segments of a cell, lit or not.
[[nodiscard]] std::vector<Stroke> allSegments();

/// Lit strokes of a character from firstCharacter to lastCharacter; none for the space and for any other character.
[[nodiscard]] std::vector<Stroke> strokesOf(char character);

} // namespace superjx::plugin::ui
