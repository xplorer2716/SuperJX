// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Canvas.hpp"

namespace superjx::plugin::ui
{

// DEC-DSN-007, RQ-DSN-008, RQ-GUI-001, RQ-GUI-007, RQ-GUI-012
Canvas::Canvas(SessionRelay& relay)
    : connectionPanel(relay), columnA(relay, editor::Target::toneA), columnB(relay, editor::Target::toneB),
      patchArea(relay)
{
    setLookAndFeel(&look.get()); // for the menus, which are its children (DEC-GUI-005)
    addAndMakeVisible(panel);
    addAndMakeVisible(connectionPanel);
    addAndMakeVisible(columnA);
    addAndMakeVisible(columnB);
    addAndMakeVisible(patchArea);
    setSize(panel.getWidth(), panel.getHeight());
}

// DEC-DSN-005: JUCE wants no component to refer to a LookAndFeel that goes.
Canvas::~Canvas()
{
    setLookAndFeel(nullptr);
}

// DEC-GUI-002, DEC-GUI-004: each part ignores a change of another target.
void Canvas::soundChanged(const editor::SoundChange& change)
{
    columnA.refresh(change);
    columnB.refresh(change);
    patchArea.refresh(change);
}

// RQ-GUI-012, RQ-GUI-013, DEC-GUI-002
void Canvas::connectionChanged()
{
    connectionPanel.refresh();
    patchArea.refreshAvailability();
}

// RQ-GUI-012
ConnectionPanel& Canvas::connection() noexcept
{
    return connectionPanel;
}

// RQ-GUI-001
ToneColumn& Canvas::column(editor::Target tone) noexcept
{
    return tone == editor::Target::toneA ? columnA : columnB;
}

// RQ-GUI-007
PatchArea& Canvas::patch() noexcept
{
    return patchArea;
}

} // namespace superjx::plugin::ui
