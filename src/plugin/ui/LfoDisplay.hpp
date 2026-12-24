// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/LfoShape.hpp"
#include "plugin/ui/PlotDisplay.hpp"

namespace superjx::plugin::ui
{

/// Drawing of the wave of an LFO.
class LfoDisplay final : public PlotDisplay
{
public:
    LfoDisplay() = default;

    /// Changes the values; the same ones again ask for no drawing.
    void show(const LfoValues& values);
    [[nodiscard]] const LfoValues& shown() const noexcept;

private:
    [[nodiscard]] std::vector<PlotPoint> points() const override;

    LfoValues shownValues;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LfoDisplay)
};

} // namespace superjx::plugin::ui
