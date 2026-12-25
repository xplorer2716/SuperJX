// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/EnvelopeShape.hpp"

namespace superjx::plugin::ui
{

// RQ-GUI-004, FACT-VEC-106: straight lines and proportions only, since the real durations and curves are not known.
std::array<EnvelopePoint, 5> envelopeLine(const EnvelopeValues& values)
{
    constexpr float part = 1.0F / static_cast<float>(envelopeParts);
    constexpr float releaseStart = 1 - part;
    const float attackEnd = values.attack * part;
    return {{{0, 0},
             {attackEnd, 1},
             {attackEnd + values.decay * part, values.sustain},
             {releaseStart, values.sustain},
             {releaseStart + values.release * part, 0}}};
}

} // namespace superjx::plugin::ui
