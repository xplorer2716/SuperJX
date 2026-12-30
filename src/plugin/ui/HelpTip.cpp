// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/HelpTip.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <utility>

namespace superjx::plugin::ui
{

namespace
{

/// Time that the pointer must rest on a place (RQ-GUI-024).
constexpr std::chrono::seconds restingTime{1};
constexpr int readingsPerSecond = 10;
constexpr float margin = design::spaceDefault;

} // namespace

// RQ-GUI-024, DEC-GUI-012
HelpTip::HelpTip(juce::Component& surroundingArea, Finder finder) : area(surroundingArea), textAt(std::move(finder))
{
    setInterceptsMouseClicks(false, false);
    startTimerHz(readingsPerSecond);
}

// RQ-GUI-024, DEC-GUI-012: another text always waits for the whole time.
void HelpTip::update(std::optional<juce::Point<int>> pointer, midi::TimePoint now)
{
    const auto found = pointer ? textAt(*pointer) : juce::String();
    if (found != text)
    {
        text = found;
        restsSince = now;
        setVisible(false);
    }
    else if (pointer && text.isNotEmpty() && !isVisible() && now - restsSince >= restingTime)
        showAt(*pointer);
}

// RQ-GUI-024
juce::String HelpTip::shownText() const
{
    return isVisible() ? text : juce::String();
}

// RQ-GUI-024, RQ-DSN-005: as a menu
void HelpTip::paint(juce::Graphics& g)
{
    g.fillAll(toJuce(design::surfaceKey));
    g.setColour(toJuce(design::borderControl));
    g.drawRect(getLocalBounds().toFloat(), design::strokeBorder);
    lines.draw(g, getLocalBounds().toFloat().reduced(margin));
}

// RQ-GUI-024
void HelpTip::timerCallback()
{
    update(pointerInArea(), midi::Clock::now());
}

// RQ-GUI-024: nothing while a menu or a question is open
std::optional<juce::Point<int>> HelpTip::pointerInArea() const
{
    const auto source = juce::Desktop::getInstance().getMainMouseSource();
    const auto* const under = source.isTouch() ? nullptr : source.getComponentUnderMouse();
    if (under == nullptr || (under != &area && !area.isParentOf(under)) || juce::Component::getCurrentlyModalComponent() != nullptr
        || juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown())
        return std::nullopt;
    return area.getLocalPoint(nullptr, source.getScreenPosition()).roundToInt();
}

// RQ-GUI-024, RQ-DSN-009: below the pointer, or above it at the bottom of the area
void HelpTip::showAt(juce::Point<int> pointer)
{
    juce::AttributedString words(text);
    words.setFont(fonts->menu());
    words.setColour(toJuce(design::textPrimary));
    lines.createLayout(words, design::layoutHelpWidth - 2 * margin);
    const int width = static_cast<int>(std::ceil(lines.getWidth() + 2 * margin));
    const int height = static_cast<int>(std::ceil(lines.getHeight() + 2 * margin));
    const int gap = static_cast<int>(design::sizeTargetMinimum);
    const bool isBelow = pointer.y + gap + height <= area.getHeight();
    const int left = std::clamp(pointer.x - width / 2, 0, std::max(0, area.getWidth() - width));
    setBounds(left, isBelow ? pointer.y + gap : pointer.y - gap - height, width, height);
    setVisible(true);
    toFront(false);
    repaint();
}

} // namespace superjx::plugin::ui
