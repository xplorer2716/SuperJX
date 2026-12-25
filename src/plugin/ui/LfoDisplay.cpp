// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/LfoDisplay.hpp"

namespace superjx::plugin::ui
{

// RQ-GUI-019, RQ-GUI-016
void LfoDisplay::show(const LfoValues& values)
{
    if (values == shownValues)
        return;
    shownValues = values;
    repaint();
}

// RQ-GUI-019
const LfoValues& LfoDisplay::shown() const noexcept
{
    return shownValues;
}

// RQ-GUI-019
std::vector<PlotPoint> LfoDisplay::points() const
{
    return lfoLine(shownValues);
}

} // namespace superjx::plugin::ui
