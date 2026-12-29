// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Fonts.hpp"

#include "FontData.h"
#include "design/Tokens.hpp"

#include <algorithm>

namespace superjx::plugin::ui
{

namespace
{

// DEC-DSN-009: axis of the variable typeface file that sets the weight.
constexpr auto weightAxis = "wght";

/// Font of a typeface at an em size, without any system typeface to replace a missing character (RQ-DSN-009).
juce::Font fontOf(const juce::Typeface::Ptr& typeface, float emSize)
{
    // A point height is the size of the em square, a JUCE height goes from ascent to descent
    return juce::FontOptions{typeface}.withPointHeight(emSize).withFallbackEnabled(false);
}

} // namespace

// RQ-DSN-009, DEC-DSN-009: the regular weight is the default of the typeface file. The strong one is a copy of the
// typeface with its weight axis set, since JUCE looks among the typefaces of the system for a font whose options set it.
Fonts::Fonts()
    : regular(juce::Typeface::createSystemTypefaceFor(superjx_fontdata::Arimowght_ttf,
                                                      static_cast<size_t>(superjx_fontdata::Arimowght_ttfSize)))
{
    jassert(regular != nullptr);
    const juce::FontVariableSetting weight{juce::FontFeatureTag::fromString(weightAxis), design::typeWeightStrong};
    strong = regular->cloneWithVariableSettings({&weight, 1});
    jassert(strong != nullptr);
}

// RQ-DSN-009
juce::Font Fonts::caption() const
{
    return caption(design::typeCaption);
}

// RQ-DSN-009
juce::Font Fonts::caption(float size) const
{
    return fontOf(strong, size);
}

// RQ-DSN-009
juce::Font Fonts::label() const
{
    return fontOf(regular, design::typeLabel);
}

// RQ-DSN-009
juce::Font Fonts::labelStrong() const
{
    return fontOf(strong, design::typeLabel);
}

// RQ-DSN-009, RQ-GUI-022
juce::Font Fonts::wordmarkNote() const
{
    const auto font = fontOf(regular, design::typeWordmarkNote);
    return font.withExtraKerningFactor(design::typeWordmarkNoteSpacing / font.getHeight());
}

// RQ-DSN-009, RQ-DSN-015
juce::Font Fonts::menu() const
{
    return fontOf(regular, design::typeMenu);
}

// RQ-DSN-009
juce::Font Fonts::title() const
{
    return fontOf(strong, design::typeTitle);
}

// RQ-DSN-009: the typeface is not hinted, so the width of a text is proportional to its size.
std::optional<float> Fonts::captionSizeFitting(const juce::String& text, float width) const
{
    const float normal = juce::GlyphArrangement::getStringWidth(caption(), text);
    if (normal <= width)
        return design::typeCaption;

    const float size = design::typeCaption * width / normal;
    if (size < design::typeCaptionMinimum)
        return std::nullopt;
    return size;
}

} // namespace superjx::plugin::ui
