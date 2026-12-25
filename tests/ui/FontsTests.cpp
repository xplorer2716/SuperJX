// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Fonts.hpp"

#include "FontData.h"
#include "design/Tokens.hpp"
#include "jx10/ParameterSet.hpp"

#include <catch2/catch_test_macros.hpp>
#include <juce_events/juce_events.h>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

using superjx::jx10::Parameter;
using superjx::jx10::ParameterSet;
using superjx::plugin::ui::Fonts;
namespace design = superjx::design;
namespace fontdata = superjx_fontdata;

namespace
{

constexpr auto typefaceName = "Arimo";
constexpr auto weightAxis = "wght";

// RQ-DSN-009: a text whose width and ink depend on the weight.
constexpr auto sampleText = "WHOLE UPPER Triangle 16'";

// Room for the rounding of a measured width, in canvas units (RQ-DSN-009).
constexpr float measureTolerance = 0.01f;

// Image in which a sample is drawn to count its ink (RQ-DSN-009).
constexpr int inkImageWidth = 400;
constexpr int inkImageHeight = 40;

// RQ-DSN-009, section 4 of FTR-DSN-001: more steps than this make a slider, more than the second one two columns.
constexpr std::size_t mostSelectorSteps = 6;
constexpr std::size_t mostStepsInOneColumn = 4;
constexpr int twoColumns = 2;

// RQ-DSN-009, section 2.3: longest label of a narrow column and of a normal one (rule of the mockup).
constexpr std::size_t narrowLabelLength = 3;
constexpr std::size_t wideLabelLength = 9;

// RQ-DSN-009: free space right of the frame of a column of keys, from docs/mockup/build_window_mockup.py; no token.
constexpr float frameGap = 2.0f;

// RQ-GUI-007: the second parameter of key mode and bend range adds its steps to the first one, but its first step.
constexpr std::string_view extensionSuffix = "Extension";

/// Text that the window prints in one cell (RQ-DSN-009).
struct Printed
{
    std::string parameter;
    juce::String text;
    float width = 0.0f;   ///< Width that the cell leaves to the text.
    bool isOnKey = false; ///< A key caption may shrink; a caption above a control may not.
};

/// Typeface name of a font, read on the typeface that draws it (RQ-DSN-009).
juce::String typefaceOf(const juce::Font& font)
{
    return font.getTypefacePtr()->getName();
}

/// Value of the weight axis configured in the typeface of a font, or nothing (RQ-DSN-009).
std::optional<float> weightOf(const juce::Font& font)
{
    const auto typeface = font.getTypefacePtr();
    for (const auto& setting : typeface->getConfiguredVariables())
        if (setting.tag == juce::FontFeatureTag::fromString(weightAxis))
            return setting.value;
    return std::nullopt;
}

/// Width of one line of text (RQ-DSN-009).
float widthOf(const juce::Font& font, const juce::String& text)
{
    return juce::GlyphArrangement::getStringWidth(font, text);
}

/// Sum of the opacity of the pixels of a drawn text (RQ-DSN-009).
double inkOf(const juce::Font& font)
{
    juce::Image image(juce::Image::ARGB, inkImageWidth, inkImageHeight, true, juce::SoftwareImageType{});
    {
        juce::Graphics graphics(image);
        graphics.setColour(juce::Colour(design::textPrimary.red, design::textPrimary.green, design::textPrimary.blue));
        graphics.setFont(font);
        graphics.drawText(sampleText, image.getBounds(), juce::Justification::centredLeft, false);
    }
    double ink = 0.0;
    for (int y = 0; y < image.getHeight(); ++y)
        for (int x = 0; x < image.getWidth(); ++x)
            ink += image.getPixelAt(x, y).getFloatAlpha();
    return ink;
}

/// Labels of the keys of a parameter, those of its extension included (RQ-GUI-003, RQ-GUI-007).
std::vector<juce::String> keyLabels(const Parameter& parameter)
{
    std::vector<juce::String> labels;
    for (const auto& step : parameter.steps)
        labels.emplace_back(juce::String::fromUTF8(step.label.c_str()));
    if (const auto* extension = ParameterSet::vecoven3().find(parameter.id + std::string(extensionSuffix)))
        for (std::size_t index = 1; index < extension->steps.size(); ++index)
            labels.emplace_back(juce::String::fromUTF8(extension->steps[index].label.c_str()));
    return labels;
}

/// Width of one column of keys, by the longest of its labels (section 2.3).
float columnWidth(const std::vector<juce::String>& labels)
{
    std::size_t longest = 0;
    for (const auto& label : labels)
        longest = std::max(longest, static_cast<std::size_t>(label.length()));
    if (longest <= narrowLabelLength)
        return design::sizeStepNarrowWidth;
    return longest > wideLabelLength ? design::sizeStepWideWidth : design::sizeStepWidth;
}

/// Every caption and step name of the descriptions, in capitals as printed, with the width of its cell (section 4).
std::vector<Printed> printedTexts()
{
    std::vector<Printed> printed;
    for (const auto& parameter : ParameterSet::vecoven3().parameters())
    {
        const auto id = juce::String(parameter.id);
        if (id.endsWith(juce::String(extensionSuffix.data(), extensionSuffix.size())))
            continue; // its caption and steps are those of the control that it extends

        const auto caption = juce::String::fromUTF8(parameter.caption.c_str()).toUpperCase();
        const auto labels = keyLabels(parameter);
        const bool isSlider = parameter.steps.empty() || labels.size() > mostSelectorSteps;
        const bool isToggle = labels.size() == 2 && labels[0] == "Off" && labels[1] == "On";

        // Key face of a toggle, or of one column of keys beside its light
        const float toggleKey = design::sizeToggleWidth - frameGap - design::spaceTight;
        const float column = isSlider || isToggle ? 0.0f : columnWidth(labels);
        const float stepKey = column - design::sizeLightSpace - frameGap - design::spaceTight;

        if (isToggle)
            printed.push_back({parameter.id, caption, toggleKey, true});
        else if (isSlider)
            printed.push_back({parameter.id, caption, design::sizeSliderWidth, false});
        else
        {
            const int columns = labels.size() > mostStepsInOneColumn ? twoColumns : 1;
            // Above the frames of the keys, from the left of the first to the right of the last
            const float above = column * static_cast<float>(columns) - design::sizeLightSpace - frameGap;
            printed.push_back({parameter.id, caption, above, false});
        }

        // A slider and a toggle print no step name on the window: each must still fit in their cell
        const float stepCell = isSlider ? design::sizeSliderWidth : isToggle ? toggleKey : stepKey;
        for (const auto& label : labels)
            printed.push_back({parameter.id, label.toUpperCase(), stepCell, true});

        // The first step of an extension, not printed, stands for no extension
        if (const auto* extension = ParameterSet::vecoven3().find(parameter.id + std::string(extensionSuffix)))
            printed.push_back({extension->id, juce::String(extension->steps.front().label).toUpperCase(), stepCell, true});
    }
    return printed;
}

} // namespace

SCENARIO("Each text style has the included typeface with the size and weight of its tokens", "[RQ-DSN-009][DEC-DSN-009]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuns;

    GIVEN("the fonts of the text styles")
    {
        const Fonts fonts;
        const float regularWeight = 400.0f; // default of the axis in the typeface file

        /// Expected size and weight of one text style (RQ-DSN-009).
        struct Style
        {
            const char* name;
            juce::Font font;
            float size;
            float weight;
        };
        const std::vector<Style> styles{
            {"caption", fonts.caption(), design::typeCaption, design::typeWeightStrong},
            {"reduced caption", fonts.caption(design::typeCaptionMinimum), design::typeCaptionMinimum, design::typeWeightStrong},
            {"label", fonts.label(), design::typeLabel, regularWeight},
            {"strong label", fonts.labelStrong(), design::typeLabel, design::typeWeightStrong},
            {"menu", fonts.menu(), design::typeMenu, regularWeight},
            {"title", fonts.title(), design::typeTitle, design::typeWeightStrong}};

        THEN("each has it, at its em size, without system fallback")
        {
            for (const auto& style : styles)
            {
                INFO(style.name);
                CHECK(typefaceOf(style.font) == typefaceName);
                CHECK(style.font.getHeightInPoints() == style.size);
                CHECK(weightOf(style.font).value_or(regularWeight) == style.weight);
                CHECK_FALSE(style.font.getFallbackEnabled());
            }
        }
        THEN("the same text is wider and darker in the strong weight than in the regular one")
        {
            const auto regular = fonts.label();
            const auto strong = fonts.labelStrong();
            CHECK(widthOf(strong, sampleText) > widthOf(regular, sampleText));
            CHECK(inkOf(strong) > inkOf(regular));
        }
        THEN("the size is that of the em square, as in the mockup: the advance of a capital H is 0.722 em")
        {
            constexpr float advanceOfCapitalH = 1479.0f / 2048.0f; // Arimo, as Arial
            CHECK(std::abs(widthOf(fonts.label(), "H") - design::typeLabel * advanceOfCapitalH) < measureTolerance);
        }
        THEN("no font made without a typeface gets it by default")
        {
            const juce::Font plain{juce::FontOptions{}};
            CHECK(plain.getTypefaceName() == juce::Font::getDefaultSansSerifFontName());
        }
    }
}

SCENARIO("A caption takes the largest size that fits its width", "[RQ-DSN-009]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuns;

    GIVEN("a text and its width at the normal caption size")
    {
        const Fonts fonts;
        const juce::String text = sampleText;
        const float normal = widthOf(fonts.caption(), text);
        const float smallest = widthOf(fonts.caption(design::typeCaptionMinimum), text);

        THEN("a wide enough cell gives the normal size")
        {
            CHECK(fonts.captionSizeFitting(text, normal * 2.0f) == design::typeCaption);
        }
        THEN("a narrower cell gives a smaller size at which the text fits")
        {
            const float width = (normal + smallest) / 2.0f;
            const auto size = fonts.captionSizeFitting(text, width);
            REQUIRE(size.has_value());
            CHECK(*size < design::typeCaption);
            CHECK(*size > design::typeCaptionMinimum);
            CHECK(widthOf(fonts.caption(*size), text) <= width + measureTolerance);
            CHECK(widthOf(fonts.caption(*size), text) >= width - measureTolerance);
        }
        THEN("a cell of exactly the width of the smallest size gives that size")
        {
            const auto size = fonts.captionSizeFitting(text, smallest);
            REQUIRE(size.has_value());
            CHECK(std::abs(*size - design::typeCaptionMinimum) < measureTolerance);
        }
        THEN("a cell too narrow for the smallest size gives none")
        {
            CHECK_FALSE(fonts.captionSizeFitting(text, smallest - 1.0f).has_value());
        }
        THEN("an empty text keeps the normal size")
        {
            CHECK(fonts.captionSizeFitting({}, 0.0f) == design::typeCaption);
        }
    }
}

SCENARIO("Every caption and step name fits in the cell of its control", "[RQ-DSN-009]")
{
    const juce::ScopedJuceInitialiser_GUI juceRuns;

    GIVEN("the captions and step names of the parameter descriptions")
    {
        const Fonts fonts;
        const auto printed = printedTexts();

        THEN("a key caption fits from the smallest caption size on, another caption at the normal size")
        {
            REQUIRE(printed.size() > ParameterSet::vecoven3().parameters().size());
            for (const auto& entry : printed)
            {
                const auto size = fonts.captionSizeFitting(entry.text, entry.width);
                INFO(entry.parameter << " \"" << entry.text << "\": " << widthOf(fonts.caption(), entry.text) << " wide at "
                                     << design::typeCaption << ", " << entry.width << " available");
                REQUIRE(size.has_value());
                CHECK(widthOf(fonts.caption(*size), entry.text) <= entry.width + measureTolerance);
                if (!entry.isOnKey)
                    CHECK(*size == design::typeCaption);
            }
        }
    }
}

SCENARIO("The program includes the typeface and its licence unchanged", "[RQ-BLD-006][DEC-DSN-009]")
{
    GIVEN("the files of the repository")
    {
        // RQ-BLD-006: whole content of a file of the typeface folder
        const auto fileBytes = [](const char* name) {
            std::ifstream stream(std::filesystem::path(SUPERJX_ARIMO_PATH) / name, std::ios::binary);
            return std::string{std::istreambuf_iterator<char>(stream), {}};
        };

        THEN("the program holds the same bytes")
        {
            CHECK(fileBytes("Arimo[wght].ttf") == std::string(fontdata::Arimowght_ttf, fontdata::Arimowght_ttfSize));
            CHECK(fileBytes("OFL.txt") == std::string(fontdata::OFL_txt, fontdata::OFL_txtSize));
        }
    }
}
