// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/EnvelopeShape.hpp"
#include "plugin/ui/PlotDisplay.hpp"

namespace superjx::plugin::ui
{

/// Drawing of an envelope.
class EnvelopeDisplay final : public PlotDisplay
{
public:
    EnvelopeDisplay() = default;

    /// Changes the values; the same ones again ask for no drawing.
    void show(const EnvelopeValues& values);
    [[nodiscard]] const EnvelopeValues& shown() const noexcept;

private:
    [[nodiscard]] std::vector<PlotPoint> points() const override;

    EnvelopeValues shownValues;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnvelopeDisplay)
};

} // namespace superjx::plugin::ui
