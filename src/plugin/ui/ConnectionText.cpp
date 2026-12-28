// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ConnectionText.hpp"

namespace superjx::plugin::ui
{

using editor::PortDirection;

// RQ-GUI-012, RQ-GUI-015
juce::String captionOf(PortDirection direction)
{
    if (direction == PortDirection::controller)
        return "CTRL";
    return direction == PortDirection::input ? "IN" : "OUT";
}

// RQ-GUI-012, RQ-GUI-015
juce::String portText(PortDirection direction, const PortState& state)
{
    if (state.status != PortStatus::notChosen)
        return juce::String::fromUTF8(state.port.name.c_str());
    if (direction == PortDirection::controller)
        return "No controller";
    return direction == PortDirection::input ? "No input" : "No output";
}

// RQ-GUI-012: measured in the typeface, since the letters have different widths
juce::String cutToWidth(const juce::String& text, const juce::Font& font, float room)
{
    const auto isWithin = [&](const juce::String& shown) { return juce::GlyphArrangement::getStringWidth(font, shown) <= room; };
    if (isWithin(text))
        return text;
    const auto ending = juce::String::fromUTF8("\xE2\x80\xA6");
    for (int length = text.length() - 1; length > 0; --length)
        if (const auto cut = text.substring(0, length).trimEnd() + ending; isWithin(cut))
            return cut;
    return isWithin(ending) ? ending : juce::String();
}

} // namespace superjx::plugin::ui
