// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Canvas.hpp"

namespace superjx::plugin::ui
{

// DEC-DSN-007, RQ-DSN-008
Canvas::Canvas()
{
    addAndMakeVisible(panel);
    setSize(panel.getWidth(), panel.getHeight());
}

} // namespace superjx::plugin::ui
