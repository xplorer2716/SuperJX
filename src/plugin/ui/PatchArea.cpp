// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/PatchArea.hpp"

#include "design/Tokens.hpp"

#include <algorithm>

namespace superjx::plugin::ui
{

namespace
{

constexpr auto unavailableWithNrpn = "NOT AVAILABLE WITH NRPN";

/// Area of the Patch on the canvas (RQ-GUI-007, section 2.3 of FTR-DSN-001).
juce::Rectangle<int> patchBounds()
{
    return juce::Rectangle<float>{design::spaceLoose, design::canvasHeight - design::layoutPatchHeight,
                                  design::canvasWidth - 2 * design::spaceLoose, design::layoutPatchHeight}
        .toNearestInt();
}

} // namespace

// RQ-GUI-007, DEC-GUI-003
PatchArea::PatchArea(SessionRelay& sessionRelay)
    : sections(*this, sessionRelay, editor::Target::patch, patchSections(sessionRelay.descriptions()),
                                    patchBounds().getPosition())
{
    setBounds(patchBounds());
    refreshAvailability();
}

// RQ-GUI-007
const std::vector<std::unique_ptr<ParameterControl>>& PatchArea::controls() const noexcept
{
    return sections.controls();
}

// RQ-GUI-013
const juce::String& PatchArea::reason() const noexcept
{
    return shownReason;
}

// DEC-GUI-004
void PatchArea::refresh(const editor::SoundChange& change)
{
    sections.refresh(change);
}

// RQ-GUI-013, RQ-MID-004: the transport is the only reason, and it is the same for the whole Patch.
void PatchArea::refreshAvailability()
{
    sections.refreshAvailability();
    const bool isAvailable = std::ranges::all_of(controls(), [](const auto& control) { return control->isAvailable(); });
    shownReason = isAvailable ? juce::String{} : juce::String{unavailableWithNrpn};
    repaint();
}

// RQ-GUI-007, RQ-GUI-013
void PatchArea::paint(juce::Graphics& g)
{
    sections.paintTitles(g, shownReason);
}

} // namespace superjx::plugin::ui
