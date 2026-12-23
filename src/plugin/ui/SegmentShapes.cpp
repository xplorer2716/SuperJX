// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The table segmentMasks below is that of the project LED-Segment-ASCII, file 16-Segment-ASCII_HEX-NDP.txt, revision
// 497bffc (https://github.com/dmadison/LED-Segment-ASCII), under the MIT licence (RQ-BLD-006, DEC-DSN-008):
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

/// Segments of each character from the space on, bit 0 for the first one of the array axes (RQ-GUI-010, FACT-XPA-003).
/// The copy of this table in Xplorer (FACT-XPC-216) was changed for another synthesizer: with it 0 and O, 1 and !, < and (,
/// > and ) have the same shape, so the original values are used.
constexpr std::array<std::uint16_t, lastCharacter - firstCharacter + 1> segmentMasks{
    0x0000, 0x000C, 0x0204, 0xAA3C, 0xAABB, 0xEE99, 0x9371, 0x0200,
    0x1400, 0x4100, 0xFF00, 0xAA00, 0x4000, 0x8800, 0x1000, 0x4400,
    0x44FF, 0x040C, 0x8877, 0x083F, 0x888C, 0x90B3, 0x88FB, 0x000F,
    0x88FF, 0x88BF, 0x2200, 0x4200, 0x9400, 0x8830, 0x4900, 0x2807,
    0x0AF7, 0x88CF, 0x2A3F, 0x00F3, 0x223F, 0x80F3, 0x80C3, 0x08FB,
    0x88CC, 0x2233, 0x007C, 0x94C0, 0x00F0, 0x05CC, 0x11CC, 0x00FF,
    0x88C7, 0x10FF, 0x98C7, 0x88BB, 0x2203, 0x00FC, 0x44C0, 0x50CC,
    0x5500, 0x88BC, 0x4433, 0x2212, 0x1100, 0x2221, 0x5000, 0x0030,
    0x0100, 0xA070, 0xA0E0, 0x8060, 0x281C, 0xC060, 0xAA02, 0xA2A1,
    0xA0C0, 0x2000, 0x2260, 0x3600, 0x00C0, 0xA848, 0xA040, 0xA060,
    0x82C1, 0xA281, 0x8040, 0xA0A1, 0x80E0, 0x2060, 0x4040, 0x5048,
    0x5500, 0x0A1C, 0xC020, 0xA212, 0x2200, 0x2A21, 0xCC00
};

// Lines that hold the segments (RQ-DSN-007)
constexpr float left = design::displaySegmentLeft;
constexpr float right = design::displaySegmentRight;
constexpr float top = design::displaySegmentTop;
constexpr float bottom = design::displaySegmentBottom;
constexpr float centre = (left + right) / 2;
constexpr float middle = (top + bottom) / 2;

/// The segments in the order of the bits, before they are shortened and slanted (RQ-DSN-007, FACT-XPC-1161): the outer
/// ring clockwise from the upper left, then the inner ones.
constexpr std::array<Stroke, 16> axes{{
    {left, top, centre, top},
    {centre, top, right, top},
    {right, top, right, middle},
    {right, middle, right, bottom},
    {centre, bottom, right, bottom},
    {left, bottom, centre, bottom},
    {left, middle, left, bottom},
    {left, top, left, middle},
    {left, top, centre, middle},
    {centre, top, centre, middle},
    {right, top, centre, middle},
    {centre, middle, right, middle},
    {right, bottom, centre, middle},
    {centre, middle, centre, bottom},
    {left, bottom, centre, middle},
    {left, middle, centre, middle},
}};

/// Same stroke, leaning to the right around the middle of the cell (RQ-DSN-007, FACT-PHO-010).
Stroke slanted(const Stroke& axis)
{
    const auto shift = [](float y) { return design::displaySlant * (middle - y); };
    return {axis.startX + shift(axis.startY), axis.startY, axis.endX + shift(axis.endY), axis.endY};
}

/// Segment of an axis: shortened at each end, then slanted (RQ-DSN-007, FACT-XPC-1176).
Stroke segmentOn(const Stroke& axis)
{
    const float width = axis.endX - axis.startX;
    const float height = axis.endY - axis.startY;
    const float share = design::displaySegmentGap / std::hypot(width, height);
    return slanted({axis.startX + width * share, axis.startY + height * share, axis.endX - width * share,
                    axis.endY - height * share});
}

/// Adds a dot twice as wide as a segment: two short strokes side by side (RQ-GUI-010, DEC-DSN-008).
void addDot(std::vector<Stroke>& strokes, float x, float y)
{
    constexpr float reach = design::displaySegmentStroke;
    for (const float side : {x - reach / 2, x + reach / 2})
        strokes.push_back(slanted({side, y - reach, side, y + reach}));
}

} // namespace

// RQ-DSN-007
std::vector<Stroke> allSegments()
{
    std::vector<Stroke> segments;
    for (const auto& axis : axes)
        segments.push_back(segmentOn(axis));
    return segments;
}

// RQ-GUI-010, DEC-DSN-008: the segments cannot draw the two dots of a colon, nor a line below the letters, and give the
// same shape to both cases of X (FACT-XPR-776).
std::vector<Stroke> strokesOf(char character)
{
    std::vector<Stroke> strokes;
    if (character < firstCharacter || character > lastCharacter)
        return strokes;
    switch (character)
    {
    case ':':
        addDot(strokes, centre, (top + middle) / 2);
        addDot(strokes, centre, (middle + bottom) / 2);
        break;
    case '_':
    {
        constexpr float below = bottom + design::displaySegmentStroke + design::displaySegmentGap;
        strokes.push_back(slanted({left, below, right, below}));
        break;
    }
    case 'x':
        strokes.push_back(segmentOn({left, middle, right, bottom}));
        strokes.push_back(segmentOn({right, middle, left, bottom}));
        break;
    default:
        for (std::size_t bit = 0; bit < axes.size(); ++bit)
            if ((segmentMasks[static_cast<std::size_t>(character - firstCharacter)] >> bit & 1) != 0)
                strokes.push_back(segmentOn(axes[bit]));
    }
    return strokes;
}

} // namespace superjx::plugin::ui
