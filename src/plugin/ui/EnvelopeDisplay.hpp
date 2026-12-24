// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/EnvelopeShape.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

namespace superjx::plugin::ui
{

/// Drawing of an envelope on a small glass. It is a mark: the pointer goes through it.
class EnvelopeDisplay final : public juce::Component
{
public:
    EnvelopeDisplay();

    /// Changes the values; the same ones again ask for no drawing.
    void show(const EnvelopeValues& values);
    [[nodiscard]] const EnvelopeValues& shown() const noexcept;

    void paint(juce::Graphics& g) override;
    void enablementChanged() override;

private:
    [[nodiscard]] juce::Rectangle<float> plot() const;
    void paintGrid(juce::Graphics& g) const;
    [[nodiscard]] juce::Image lineImage(float scale) const;

    EnvelopeValues shownValues;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnvelopeDisplay)
};

} // namespace superjx::plugin::ui
