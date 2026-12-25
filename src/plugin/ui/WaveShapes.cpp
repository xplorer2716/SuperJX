// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/WaveShapes.hpp"

#include <algorithm>
#include <array>

namespace superjx::plugin::ui
{

namespace
{

/// End of the identifiers of the waveforms: those of both DCOs and of the LFO (FACT-VEC-251, FACT-VEC-256, FACT-VEC-282).
constexpr std::string_view waveformSuffix = ".waveform";

// Usual shapes of these waves, drawn for SuperJX. The mockup reads these arrays: only points of plain numbers (RQ-GUI-020).
constexpr std::array noise{PlotPoint{0.0F, 0.5F},   PlotPoint{0.083F, 0.8F}, PlotPoint{0.167F, 0.25F}, PlotPoint{0.25F, 0.95F},
                           PlotPoint{0.333F, 0.4F}, PlotPoint{0.417F, 0.7F}, PlotPoint{0.5F, 0.0F},    PlotPoint{0.583F, 0.55F},
                           PlotPoint{0.667F, 0.3F}, PlotPoint{0.75F, 1.0F},  PlotPoint{0.833F, 0.15F}, PlotPoint{0.917F, 0.65F},
                           PlotPoint{1.0F, 0.45F}};
constexpr std::array saw{PlotPoint{0.0F, 0.0F}, PlotPoint{0.5F, 1.0F}, PlotPoint{0.5F, 0.0F}, PlotPoint{1.0F, 1.0F},
                         PlotPoint{1.0F, 0.0F}};
constexpr std::array pulse{PlotPoint{0.0F, 0.0F},  PlotPoint{0.0F, 1.0F}, PlotPoint{0.14F, 1.0F},
                           PlotPoint{0.14F, 0.0F}, PlotPoint{0.5F, 0.0F}, PlotPoint{0.5F, 1.0F},
                           PlotPoint{0.64F, 1.0F}, PlotPoint{0.64F, 0.0F}, PlotPoint{1.0F, 0.0F}};
constexpr std::array square{PlotPoint{0.0F, 0.0F},  PlotPoint{0.0F, 1.0F}, PlotPoint{0.25F, 1.0F},
                            PlotPoint{0.25F, 0.0F}, PlotPoint{0.5F, 0.0F}, PlotPoint{0.5F, 1.0F},
                            PlotPoint{0.75F, 1.0F}, PlotPoint{0.75F, 0.0F}, PlotPoint{1.0F, 0.0F}};
constexpr std::array triangle{PlotPoint{0.0F, 0.0F}, PlotPoint{0.25F, 1.0F}, PlotPoint{0.5F, 0.0F}, PlotPoint{0.75F, 1.0F},
                              PlotPoint{1.0F, 0.0F}};
constexpr std::array random{PlotPoint{0.0F, 0.8F},    PlotPoint{0.167F, 0.8F}, PlotPoint{0.167F, 0.25F},
                            PlotPoint{0.333F, 0.25F}, PlotPoint{0.333F, 0.6F}, PlotPoint{0.5F, 0.6F},
                            PlotPoint{0.5F, 0.05F},   PlotPoint{0.667F, 0.05F}, PlotPoint{0.667F, 0.95F},
                            PlotPoint{0.833F, 0.95F}, PlotPoint{0.833F, 0.4F}, PlotPoint{1.0F, 0.4F}};

struct NamedShape
{
    std::string_view name;
    std::span<const PlotPoint> shape;
};

constexpr std::array shapes{NamedShape{"Noise", noise},   NamedShape{"Saw", saw},           NamedShape{"Pulse", pulse},
                            NamedShape{"Square", square}, NamedShape{"Triangle", triangle}, NamedShape{"Random", random}};

} // namespace

// RQ-GUI-020
std::span<const PlotPoint> waveShapeOf(const jx10::Parameter& parameter, std::string_view step)
{
    if (!parameter.id.ends_with(waveformSuffix))
        return {};
    const auto found = std::ranges::find(shapes, step, &NamedShape::name);
    return found != shapes.end() ? found->shape : std::span<const PlotPoint>{};
}

} // namespace superjx::plugin::ui
