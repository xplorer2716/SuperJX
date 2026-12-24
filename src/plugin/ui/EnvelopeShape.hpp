// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>

namespace superjx::plugin::ui
{

/// Values of an envelope, each from 0 to 1 within its limits.
struct EnvelopeValues
{
    float attack = 0;
    float decay = 0;
    float sustain = 0;
    float release = 0;

    bool operator==(const EnvelopeValues&) const = default;
};

/// Point of a drawing: from 0 on the left to 1 on the right, and from 0 at the bottom to 1 at the top.
struct EnvelopePoint
{
    float x = 0;
    float y = 0;
};

/// Equal parts of the width of the drawing: the longest attack, decay and release take one each, and the last quarter is
/// that of the release.
inline constexpr int envelopeParts = 4;

/// Points of the line, from left to right: start, end of the attack, of the decay, of the sustain, and of the release.
[[nodiscard]] std::array<EnvelopePoint, 5> envelopeLine(const EnvelopeValues& values);

} // namespace superjx::plugin::ui
