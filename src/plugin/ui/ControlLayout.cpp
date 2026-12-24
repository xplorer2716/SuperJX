// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ControlLayout.hpp"

#include "design/Tokens.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string_view>
#include <utility>

namespace superjx::plugin::ui
{

namespace
{

using jx10::Level;
using jx10::Parameter;

// Rules of section 4 of FTR-DSN-001 (RQ-GUI-003)
constexpr std::size_t mostSteps = 6;
constexpr int mostKeysInColumn = 4;
constexpr std::size_t longestNarrowLabel = 3;
constexpr std::size_t longestPlainLabel = 9;
constexpr std::string_view offLabel = "Off";
constexpr std::string_view onLabel = "On";
constexpr char minusSign = '-';
/// End of the identifier of a parameter that holds the last steps of another one (RQ-GUI-007).
constexpr std::string_view extensionSuffix = "Extension";
/// Ends of the identifiers of the values of an envelope (RQ-GUI-004).
constexpr std::string_view attackSuffix = ".attack";
constexpr std::string_view decaySuffix = ".decay";
constexpr std::string_view sustainSuffix = ".sustain";
constexpr std::string_view releaseSuffix = ".release";
/// Ends of the identifiers of the values of an LFO (RQ-GUI-019).
constexpr std::string_view waveformSuffix = ".waveform";
constexpr std::string_view delaySuffix = ".delay";
constexpr std::string_view rateSuffix = ".rate";
/// Part of the free width on each side that the line of a title takes: that of the mockup (RQ-GUI-002).
constexpr float titleOverhang = 0.22F;

/// One section of a row, as section 5 of FTR-DSN-001 lists them (RQ-GUI-002, RQ-GUI-007).
struct SectionRule
{
    std::string_view title;
    Accent accent = Accent::tone;
    bool isKeysFirst = false; ///< The selectors come before the sliders, whatever their order in the description.
};

/// Whole units of a token (RQ-DSN-008).
constexpr int units(float length)
{
    return static_cast<int>(length);
}

/// Tells whether a parameter is a continuous range or has too many steps for a selector (RQ-GUI-003).
bool isSlider(const Parameter& parameter)
{
    return parameter.steps.empty() || parameter.steps.size() > mostSteps;
}

/// Tells whether the values shown go below zero (RQ-GUI-003).
bool hasSign(const Parameter& parameter)
{
    if (parameter.steps.empty())
        return !parameter.scale.isNote && parameter.scale.from < 0;
    return std::ranges::any_of(parameter.steps, [](const auto& step) { return step.label.starts_with(minusSign); });
}

/// Raw values of the steps of a slider in the order of what they show, the negative ones first (RQ-GUI-003, FACT-VEC-227).
std::vector<int> valuesInOrder(const std::vector<jx10::Step>& steps)
{
    std::vector<int> values;
    for (const bool isNegative : {true, false})
        for (const auto& step : steps)
            if (step.label.starts_with(minusSign) == isNegative)
                values.push_back(step.value);
    return values;
}

/// Width of one column of keys, from its longest name (RQ-GUI-003, section 2.3 of FTR-DSN-001).
int keyColumnWidth(const std::vector<std::string>& steps)
{
    const auto longest = std::ranges::max(steps, {}, &std::string::size).size();
    if (longest <= longestNarrowLabel)
        return units(design::sizeStepNarrowWidth);
    return units(longest > longestPlainLabel ? design::sizeStepWideWidth : design::sizeStepWidth);
}

/// Control of a parameter, at the left and at the top of the window until it is placed (RQ-GUI-003, RQ-DSN-012).
ControlPlace controlOf(const Parameter& parameter, const Parameter* extension, Accent accent)
{
    ControlPlace control;
    control.parameter = &parameter;
    control.extension = extension;
    control.accent = accent;
    constexpr int above = units(design::spaceLoose);
    const auto sized = [&control](int width) { control.area = {0, 0, width, above + units(design::sizeControlHeight)}; };
    if (isSlider(parameter))
    {
        control.isSigned = hasSign(parameter);
        control.values = valuesInOrder(parameter.steps);
        sized(units(design::sizeSliderWidth));
        control.targets = {{0, above, control.area.width, units(design::sizeControlHeight)}};
        return control;
    }
    for (const auto& step : parameter.steps)
        control.steps.push_back(step.label);
    if (extension != nullptr) // its first step means that the other parameter decides
        for (std::size_t step = 1; step < extension->steps.size(); ++step)
            control.steps.push_back(extension->steps[step].label);
    if (control.steps.size() == 2 && control.steps.front() == offLabel && control.steps.back() == onLabel)
    {
        control.kind = ControlKind::key;
        sized(units(design::sizeToggleWidth));
        control.targets = {{0, above, control.area.width, units(design::sizeToggleHeight)}};
        return control;
    }
    control.kind = ControlKind::selector;
    const int count = static_cast<int>(control.steps.size());
    const int columns = count > mostKeysInColumn ? 2 : 1;
    const int rows = (count + columns - 1) / columns;
    const int width = keyColumnWidth(control.steps);
    constexpr int pitch = units(design::sizeKeyPitch);
    sized(width * columns);
    for (int step = 0; step < count; ++step)
        control.targets.push_back({step / rows * width, above + step % rows * pitch, width, pitch});
    return control;
}

/// Order of a control in its section: the sliders stay side by side, and the single keys come last (RQ-GUI-002).
int rankOf(const ControlPlace& control, bool isKeysFirst)
{
    if (control.kind == ControlKind::key)
        return 2;
    return isKeysFirst && control.kind == ControlKind::slider ? 1 : 0;
}

/// Controls of a section, not placed yet; two parameters that belong together give one (RQ-GUI-002, RQ-GUI-007).
std::vector<ControlPlace> controlsOf(const jx10::ParameterSet& descriptions, Level level, const SectionRule& rule)
{
    std::vector<ControlPlace> controls;
    for (const auto& parameter : descriptions.parameters())
    {
        if (parameter.level != level || parameter.section != rule.title || parameter.id.ends_with(extensionSuffix))
            continue;
        const auto* extension = descriptions.find(parameter.id + std::string{extensionSuffix});
        controls.push_back(controlOf(parameter, extension, rule.accent));
    }
    std::ranges::stable_sort(controls, {}, [&rule](const auto& control) { return rankOf(control, rule.isKeysFirst); });
    return controls;
}

/// Places the controls of a section side by side, and joins the scales of neighbouring sliders (RQ-GUI-003, FACT-PHO-024).
void place(std::vector<ControlPlace>& controls, int left, int top)
{
    const auto isSliderAt = [&controls](std::size_t index)
    { return index < controls.size() && controls[index].kind == ControlKind::slider; };
    for (std::size_t index = 0; index < controls.size(); ++index)
    {
        auto& control = controls[index];
        const auto moved = [left, top](Area area) { return Area{left + area.x, top + area.y, area.width, area.height}; };
        control.area = moved(control.area);
        for (auto& target : control.targets)
            target = moved(target);
        if (control.kind == ControlKind::slider)
        {
            control.startsScale = index == 0 || !isSliderAt(index - 1);
            control.endsScale = !isSliderAt(index + 1);
        }
        left += control.area.width;
    }
}

/// Parameter of a section whose identifier has this end, or nothing (RQ-GUI-004, RQ-GUI-019).
const Parameter* parameterOf(const std::vector<ControlPlace>& controls, std::string_view suffix)
{
    const auto found = std::ranges::find_if(controls, [suffix](const auto& control)
                                            { return control.parameter->id.ends_with(suffix); });
    return found == controls.end() ? nullptr : found->parameter;
}

/// Place of the drawing above the controls of a section that are placed (RQ-GUI-004, RQ-GUI-019).
Area drawingAbove(const std::vector<ControlPlace>& controls, int rowTop)
{
    constexpr int inset = units(design::layoutEnvelopeInset);
    const int left = controls.front().area.x + inset;
    return {left, rowTop + units(design::layoutEnvelopeOffset), controls.back().area.right() - inset - left,
            units(design::sizeEnvelopeHeight)};
}

/// Drawing of the envelope of a section whose controls are placed, or nothing if it has none (RQ-GUI-004).
std::optional<EnvelopePlace> envelopeOf(const std::vector<ControlPlace>& controls, int rowTop)
{
    EnvelopePlace found{{}, parameterOf(controls, attackSuffix), parameterOf(controls, decaySuffix),
                        parameterOf(controls, sustainSuffix), parameterOf(controls, releaseSuffix)};
    if (found.attack == nullptr || found.decay == nullptr || found.sustain == nullptr || found.release == nullptr)
        return std::nullopt;
    found.area = drawingAbove(controls, rowTop);
    return found;
}

/// Drawing of the LFO of a section whose controls are placed, or nothing if it has none (RQ-GUI-019).
std::optional<LfoPlace> lfoOf(const std::vector<ControlPlace>& controls, int rowTop)
{
    LfoPlace found{{}, parameterOf(controls, waveformSuffix), parameterOf(controls, delaySuffix),
                   parameterOf(controls, rateSuffix)};
    if (found.waveform == nullptr || found.delay == nullptr || found.rate == nullptr)
        return std::nullopt;
    found.area = drawingAbove(controls, rowTop);
    return found;
}

/// Sections of a row, with the free width shared between them (RQ-GUI-002, section 5 of FTR-DSN-001).
std::vector<SectionPlace> rowOf(const jx10::ParameterSet& descriptions, Level level, const std::vector<SectionRule>& rules,
                                Area row, int spaceForEnvelopes)
{
    std::vector<SectionPlace> sections;
    std::vector<int> widths;
    int used = 0;
    for (const auto& rule : rules)
    {
        auto controls = controlsOf(descriptions, level, rule);
        int width = 0;
        for (const auto& control : controls)
            width += control.area.width;
        widths.push_back(width);
        used += width;
        sections.push_back({std::string{rule.title}, rule.accent, {}, std::move(controls), {}, {}});
    }
    const float gap = static_cast<float>(row.width - used) / static_cast<float>(rules.size());
    const int overhang = static_cast<int>(std::lround(gap * titleOverhang));
    const int top = row.y + units(design::layoutControlOffset) + spaceForEnvelopes - units(design::spaceLoose);
    float left = static_cast<float>(row.x) + gap / 2;
    for (std::size_t index = 0; index < sections.size(); ++index)
    {
        // Whole units, so that both columns and the pixels of a window at 100 % agree
        const int start = static_cast<int>(std::lround(left));
        place(sections[index].controls, start, top);
        sections[index].envelope = envelopeOf(sections[index].controls, row.y);
        sections[index].lfo = lfoOf(sections[index].controls, row.y);
        constexpr int textHeight = units(design::typeLabel);
        sections[index].titleLine = {start - overhang, row.y + units(design::layoutTitleOffset) - textHeight / 2,
                                     widths[index] + 2 * overhang, textHeight};
        left += static_cast<float>(widths[index]) + gap;
    }
    return sections;
}

} // namespace

// RQ-GUI-001
int columnDistance() noexcept
{
    return units(design::layoutColumnWidth + design::layoutCommandWidth + 2 * design::spaceDefault);
}

// RQ-GUI-001, RQ-GUI-002, DEC-GUI-003
std::vector<SectionPlace> toneSections(const jx10::ParameterSet& descriptions)
{
    Area row{units(design::spaceLoose), units(design::layoutHeaderHeight + design::layoutToneHeaderHeight),
             units(design::layoutColumnWidth), units(design::layoutRowHeight)};
    std::vector<SectionPlace> sections;
    const auto add = [&](const std::vector<SectionRule>& rules, int spaceForEnvelopes)
    {
        std::ranges::move(rowOf(descriptions, Level::tone, rules, row, spaceForEnvelopes), std::back_inserter(sections));
        row.y += row.height;
    };
    add({{"DCO-1"}, {"DCO-2"}, {"DCO MOD"}}, 0);
    add({{"MIXER"}, {"VCF"}, {"VCA"}}, 0);
    add({{"LFO"}, {"ENV-1"}, {"ENV-2"}, {"CHORUS"}}, units(design::layoutEnvelopeSpace));
    return sections;
}

// RQ-GUI-007, DEC-GUI-003
std::vector<SectionPlace> patchSections(const jx10::ParameterSet& descriptions)
{
    const Area row{units(design::spaceLoose),
                   units(design::canvasHeight - design::layoutPatchHeight + design::layoutPatchOffset),
                   units(design::canvasWidth - 2 * design::spaceLoose),
                   units(design::layoutPatchHeight - design::layoutPatchOffset)};
    return rowOf(descriptions, Level::patch,
                 {{"KEYS", Accent::function, true},
                  {"PERFORMANCE", Accent::patch, true},
                  {"PART A", Accent::toneA},
                  {"PART B", Accent::toneB},
                  {"CHASE PLAY", Accent::function, true}},
                 row, 0);
}

} // namespace superjx::plugin::ui
