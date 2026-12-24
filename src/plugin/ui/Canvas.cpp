// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Canvas.hpp"

namespace superjx::plugin::ui
{

// DEC-DSN-007, RQ-DSN-008, RQ-GUI-001, RQ-GUI-012
Canvas::Canvas(SessionRelay& relay)
    : connectionPanel(relay), columnA(relay, editor::Target::toneA), columnB(relay, editor::Target::toneB)
{
    setLookAndFeel(&look.get()); // for the menus, which are its children (DEC-GUI-005)
    addAndMakeVisible(panel);
    addAndMakeVisible(connectionPanel);
    addAndMakeVisible(columnA);
    addAndMakeVisible(columnB);
    setSize(panel.getWidth(), panel.getHeight());
}

// DEC-DSN-005: JUCE wants no component to refer to a LookAndFeel that goes.
Canvas::~Canvas()
{
    setLookAndFeel(nullptr);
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

} // namespace superjx::plugin::ui
