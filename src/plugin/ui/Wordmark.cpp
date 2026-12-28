// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Wordmark.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/Fonts.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

namespace superjx::plugin::ui
{

namespace
{

/// One letter of the wordmark: its place, the lines that are stroked and the shapes that are filled, as SVG paths. The shapes
/// are those of the mockup, except the ends of the R and of the J, in units of their own (RQ-DSN-013, section 4 of FTR-DSN-001).
struct Letter
{
    float x;
    const char* lines;
    const char* shapes;
};

constexpr std::array letters{
    Letter{0.0F, "M26 2.3H5Q2.3 2.3 2.3 4.6V5.6Q2.3 7.8 4.6 8.2L21.4 10.8Q23.7 11.2 23.7 13.4V14.4Q23.7 16.7 21 16.7H0", ""},
    Letter{30.5F, "M2.3 0V14Q2.3 16.7 5 16.7H21Q23.7 16.7 23.7 14V0", ""},
    Letter{61.0F, "M2.3 19V2.3H21Q23.7 2.3 23.7 5V8.6Q23.7 11.3 21 11.3H6.6", ""},
    Letter{91.5F, "M26 2.3H5Q2.3 2.3 2.3 5V14Q2.3 16.7 5 16.7H26M6.6 9.5H25", ""},
    Letter{122.0F, "M2.3 19V2.3H21Q23.7 2.3 23.7 5V7.6Q23.7 10.3 21 10.3H6.6M20 10.3H21Q23.7 10.3 23.7 13V19", ""},
    Letter{157.0F, "M23.7 0V14Q23.7 16.7 21 16.7H0", ""},
    Letter{187.5F, "", "M-1 0H6.6L13 6.3L19.4 0H27L16.9 9.5L27 19H19.4L13 12.7L6.6 19H-1L9.1 9.5Z"}};
constexpr float letterHeight = 19;
constexpr float letterThickness = 4.6F;

constexpr auto lineBelow = "ROLAND SUPER JX-10 EDITOR";

/// Outline of the whole word, in the units of the letters (RQ-DSN-013).
juce::Path wordOutline()
{
    juce::Path word;
    for (const auto& letter : letters)
    {
        const auto place = juce::AffineTransform::translation(letter.x, 0);
        juce::Path outline;
        const juce::PathStrokeType stroke(letterThickness);
        stroke.createStrokedPath(outline, juce::Drawable::parseSVGPath(letter.lines));
        word.addPath(outline, place);
        word.addPath(juce::Drawable::parseSVGPath(letter.shapes), place);
    }
    return word;
}

} // namespace

// RQ-DSN-013, RQ-GUI-022, DEC-GUI-011
void drawWordmark(juce::Graphics& g, juce::Point<float> corner)
{
    g.setColour(toJuce(design::textPrimary));
    g.fillPath(wordOutline(), juce::AffineTransform::scale(design::sizeWordmarkHeight / letterHeight)
                                  .translated(corner));

    const juce::SharedResourcePointer<Fonts> fonts;
    const auto font = fonts->labelStrong();
    g.setFont(font.withExtraKerningFactor(design::typeWordmarkSpacing / font.getHeight()));
    // The first letter has a little space on its left: it is moved to be below the edge of the S
    g.drawSingleLineText(lineBelow, static_cast<int>(corner.x - design::strokeBorder),
                         static_cast<int>(corner.y + design::layoutWordmarkLineOffset - design::layoutWordmarkOffset));
}

} // namespace superjx::plugin::ui
