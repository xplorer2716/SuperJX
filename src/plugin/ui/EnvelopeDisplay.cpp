// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/EnvelopeDisplay.hpp"

namespace superjx::plugin::ui
{

// RQ-GUI-004, RQ-GUI-016
void EnvelopeDisplay::show(const EnvelopeValues& values)
{
    if (values == shownValues)
        return;
    shownValues = values;
    repaint();
}

// RQ-GUI-004
const EnvelopeValues& EnvelopeDisplay::shown() const noexcept
{
    return shownValues;
}

// RQ-GUI-004
std::vector<PlotPoint> EnvelopeDisplay::points() const
{
    const auto line = envelopeLine(shownValues);
    return {line.begin(), line.end()};
}

} // namespace superjx::plugin::ui
