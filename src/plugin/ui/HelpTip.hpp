// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi/SendQueue.hpp"
#include "plugin/ui/Fonts.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <optional>

namespace superjx::plugin::ui
{

/// Help text shown beside the pointer after it has rested on a place that has one. It takes no click.
class HelpTip final : public juce::Component, private juce::Timer
{
public:
    /// Finds the text of a place of the area; empty if there is none.
    using Finder = std::function<juce::String(juce::Point<int> place)>;

    /// Child of an area, which adds it and lives longer. Hidden at first.
    HelpTip(juce::Component& surroundingArea, Finder finder);

    /// Shows or hides the text for the place of the pointer in the area, or for a pointer that is elsewhere or whose button is down.
    void update(std::optional<juce::Point<int>> pointer, midi::TimePoint now);

    /// Text shown, or an empty one.
    [[nodiscard]] juce::String shownText() const;

    void paint(juce::Graphics& g) override;

private:
    void timerCallback() override;
    [[nodiscard]] std::optional<juce::Point<int>> pointerInArea() const;
    void showAt(juce::Point<int> pointer);

    juce::Component& area;
    const Finder textAt;
    juce::SharedResourcePointer<Fonts> fonts;
    juce::String text;
    midi::TimePoint restsSince{};
    juce::TextLayout lines;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HelpTip)
};

} // namespace superjx::plugin::ui
