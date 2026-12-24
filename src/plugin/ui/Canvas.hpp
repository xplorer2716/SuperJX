// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/Panel.hpp"

namespace superjx::plugin::ui
{

/// Whole content of the window, at a fixed logical size: nothing on it knows the scale.
class Canvas final : public juce::Component
{
public:
    Canvas();

private:
    Panel panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Canvas)
};

} // namespace superjx::plugin::ui
