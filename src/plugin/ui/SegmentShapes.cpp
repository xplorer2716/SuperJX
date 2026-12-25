// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The table segmentMasks below is that of the project LED-Segment-ASCII, file 14-Segment-ASCII_HEX.txt, revision
// 497bffc (https://github.com/dmadison/LED-Segment-ASCII), under the MIT licence (RQ-BLD-006, DEC-DSN-008). Its lower case
// letters are left empty, since the JX-10 writes capitals only (RQ-GUI-010, FACT-VEC-119):
//
//   Copyright (c) 2017 David Madison
//
//   Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
//   documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
//   rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
//   persons to whom the Software is furnished to do so, subject to the following conditions:
//
//   The above copyright notice and this permission notice shall be included in all copies or substantial portions of the
//   Software.
//
//   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
//   WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
//   COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
//   OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
#include "plugin/ui/SegmentShapes.hpp"

#include "design/Tokens.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace superjx::plugin::ui
{

namespace
{

// docs/mockup/build_window_mockup.py reads both tables below, written as they are here: one line of eight masks after the
// other, then one line for each character that differs.

/// Segments of each character from the space on, bit 0 for the first one of the array axes; bit 14 is the point, which the
/// characters of the array differences do without (RQ-GUI-010, DEC-DSN-008).
constexpr std::array<std::uint16_t, lastCharacter - firstCharacter + 1> segmentMasks{
    0x0000, 0x4006, 0x0202, 0x12CE, 0x12ED, 0x3FE4, 0x2359, 0x0200,
    0x2400, 0x0900, 0x3FC0, 0x12C0, 0x0800, 0x00C0, 0x4000, 0x0C00,
    0x0C3F, 0x0406, 0x00DB, 0x008F, 0x00E6, 0x2069, 0x00FD, 0x0007,
    0x00FF, 0x00EF, 0x1200, 0x0A00, 0x2440, 0x00C8, 0x0980, 0x5083,
    0x02BB, 0x00F7, 0x128F, 0x0039, 0x120F, 0x0079, 0x0071, 0x00BD,
    0x00F6, 0x1209, 0x001E, 0x2470, 0x0038, 0x0536, 0x2136, 0x003F,
    0x00F3, 0x203F, 0x20F3, 0x00ED, 0x1201, 0x003E, 0x0C30, 0x2836,
    0x2D00, 0x00EE, 0x0C09, 0x0039, 0x2100, 0x000F, 0x2800, 0x0008,
    0x0100, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0949, 0x1200, 0x2489, 0x0CC0};

/// Character whose segments are not those of the table.
struct Difference
{
    char character;
    std::uint16_t mask;
};

/// Characters drawn as the JX-10 does, then those that must differ from another one (RQ-GUI-010, DEC-DSN-008). The digit 0
/// has no slash on the JX-10 (FACT-PHO-009): that of the table is kept, to tell it from the letter O.
constexpr std::array differences{
    Difference{'!', 0x0006}, // without the point, kept for the edit mark (FACT-PHO-064)
    Difference{'.', 0x0800}, // lower left diagonal, as the comma (FACT-PHO-065)
    Difference{'?', 0x1083}, // without the point
    Difference{'3', 0x00CF}, // both halves of the middle bar (FACT-PHO-009)
    Difference{'5', 0x00ED}, // squared like the other digits, without the diagonal of the table (FACT-PHO-065)
    Difference{'7', 0x0027}, // upper left vertical added (FACT-PHO-065)
    Difference{'E', 0x00F9}, // both halves of the middle bar (FACT-PHO-065)
    Difference{'F', 0x00F1}, // both halves of the middle bar (FACT-PHO-065)
    Difference{'S', 0x018D}, // upper left diagonal, right half of the middle bar (FACT-PHO-057)
    Difference{'Y', 0x1500}, // both upper diagonals, lower central vertical (FACT-PHO-057)
    Difference{'[', 0x1239}, // central verticals added, since the table draws it like C
};

// Lines that hold the segments (RQ-DSN-007)
constexpr float left = design::displaySegmentLeft;
constexpr float right = design::displaySegmentRight;
constexpr float top = design::displaySegmentTop;
constexpr float bottom = design::displaySegmentBottom;
constexpr float centre = (left + right) / 2;
constexpr float middle = (top + bottom) / 2;

/// The segments in the order of the bits, before they are shortened and slanted (RQ-DSN-007, FACT-PHO-057, FACT-XPC-1161):
/// the outer ring clockwise from the top, the halves of the middle bar, then the inner ones clockwise from the upper left,
/// the lower ones from left to right.
constexpr std::array<Stroke, 14> axes{{
    {left, top, right, top},
    {right, top, right, middle},
    {right, middle, right, bottom},
    {left, bottom, right, bottom},
    {left, middle, left, bottom},
    {left, top, left, middle},
    {left, middle, centre, middle},
    {centre, middle, right, middle},
    {left, top, centre, middle},
    {centre, top, centre, middle},
    {right, top, centre, middle},
    {left, bottom, centre, middle},
    {centre, middle, centre, bottom},
    {right, bottom, centre, middle},
}};

/// Dot at a place of the cell before it is slanted (RQ-DSN-007, FACT-PHO-010).
Dot slantedDot(float x, float y)
{
    return {x + design::displaySlant * (middle - y), y};
}

/// The point of a cell, one thickness to the right of the lower right corner and below it, close to its place measured on
/// the JX-10 (RQ-DSN-007, FACT-PHO-059).
Dot point()
{
    return slantedDot(right + design::displaySegmentStroke, bottom + design::displaySegmentStroke);
}

/// Segments of a character in the tables (RQ-GUI-010, DEC-DSN-008).
std::uint16_t maskOf(char character)
{
    for (const auto& difference : differences)
        if (difference.character == character)
            return difference.mask;
    return segmentMasks[static_cast<std::size_t>(character - firstCharacter)];
}

/// Same stroke, leaning to the right around the middle of the cell (RQ-DSN-007, FACT-PHO-010).
Stroke slanted(const Stroke& axis)
{
    const auto start = slantedDot(axis.startX, axis.startY);
    const auto end = slantedDot(axis.endX, axis.endY);
    return {start.x, start.y, end.x, end.y};
}

/// Diagonal from a corner of the cell to its centre, steeper and shorter than its axis: it leaves the vertical and the bar of
/// the corner, and stops before the centre (RQ-DSN-007, FACT-PHO-066).
Stroke diagonalOn(const Stroke& axis)
{
    const float startX = axis.startX + std::copysign(design::displayDiagonalSide, axis.endX - axis.startX);
    const float startY = axis.startY + std::copysign(design::displayDiagonalBar, axis.endY - axis.startY);
    const float width = axis.endX - startX;
    const float height = axis.endY - startY;
    const float share = design::displayDiagonalCentre / std::hypot(width, height);
    return slanted({startX, startY, axis.endX - width * share, axis.endY - height * share});
}

/// Segment of an axis: shortened at each end, then slanted (RQ-DSN-007, FACT-XPC-1176).
Stroke segmentOn(const Stroke& axis)
{
    if (axis.startX != axis.endX && axis.startY != axis.endY)
        return diagonalOn(axis);
    const float width = axis.endX - axis.startX;
    const float height = axis.endY - axis.startY;
    const float share = design::displaySegmentGap / std::hypot(width, height);
    return slanted({axis.startX + width * share, axis.startY + height * share, axis.endX - width * share,
                    axis.endY - height * share});
}

} // namespace

// RQ-DSN-007, FACT-PHO-059, FACT-PHO-064
Shape editMark()
{
    return {{}, {point()}};
}

// RQ-DSN-007, FACT-PHO-058
Shape wholeCell()
{
    Shape shape;
    for (const auto& axis : axes)
        shape.strokes.push_back(segmentOn(axis));
    shape.dots.push_back(point());
    return shape;
}

// RQ-GUI-010, RQ-GUI-011, FACT-VEC-119
char capitalOf(char character) noexcept
{
    constexpr char toCapital = 'A' - 'a';
    return character >= 'a' && character <= 'z' ? static_cast<char>(character + toCapital) : character;
}

// RQ-GUI-010, DEC-DSN-008: the segments cannot draw the two dots of a colon.
Shape shapeOf(char character)
{
    Shape shape;
    if (character < firstCharacter || character > lastCharacter)
        return shape;
    if (character == ':')
    {
        shape.dots = {slantedDot(centre, (top + middle) / 2), slantedDot(centre, (middle + bottom) / 2)};
        return shape;
    }
    const auto mask = maskOf(capitalOf(character));
    for (std::size_t bit = 0; bit < axes.size(); ++bit)
        if ((mask >> bit & 1) != 0)
            shape.strokes.push_back(segmentOn(axes[bit]));
    return shape;
}

} // namespace superjx::plugin::ui
