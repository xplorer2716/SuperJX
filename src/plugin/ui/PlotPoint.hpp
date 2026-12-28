// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace superjx::plugin::ui
{

/// Point of a drawing: from 0 on the left to 1 on the right, and from 0 at the bottom to 1 at the top.
struct PlotPoint
{
    float x = 0;
    float y = 0;
};

/// Equal parts of the width of a drawing, which its grid shows.
inline constexpr int plotParts = 4;

} // namespace superjx::plugin::ui
