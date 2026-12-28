// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "jx10/ParameterSet.hpp"
#include "plugin/ui/PlotPoint.hpp"

#include <span>
#include <string_view>

namespace superjx::plugin::ui
{

/// Corners of the wave that a step of a parameter chooses, two periods wide; none if the parameter is not a waveform or the
/// name of the step is not that of a known wave.
[[nodiscard]] std::span<const PlotPoint> waveShapeOf(const jx10::Parameter& parameter, std::string_view step);

} // namespace superjx::plugin::ui
