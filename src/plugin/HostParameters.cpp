// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/HostParameters.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>

namespace superjx::plugin
{

namespace
{

using editor::Target;
using jx10::Level;
using jx10::Parameter;

/// Version of the plugin in which these parameters came, for the Audio Unit format (DEC-DAW-004). Later ones get a higher number.
constexpr int firstVersion = 1;
/// End of the identifiers of the parameters that select another Tone of the memory (RQ-DAW-002).
constexpr std::string_view toneNumberSuffix = "toneNumber";
/// Characters of a whole number (RQ-DAW-001).
constexpr auto numberCharacters = "+-0123456789";

/// Text of a description, in UTF-8 (RQ-DAW-001).
juce::String toJuce(const std::string& text)
{
    return juce::String::fromUTF8(text.c_str());
}

/// Continuous parameter, whose values have the texts of the JX-10 (RQ-DAW-001, RQ-PRM-006, DEC-DAW-003).
class ContinuousParameter final : public juce::AudioParameterInt
{
public:
    // RQ-DAW-001, DEC-DAW-003, DEC-DAW-004
    ContinuousParameter(const juce::ParameterID& identifier, const juce::String& name, const Parameter& parameter)
        : AudioParameterInt(identifier, name, parameter.minimum, parameter.maximum, parameter.initial,
                            juce::AudioParameterIntAttributes().withStringFromValueFunction(
                                [&parameter](int value, int) { return toJuce(parameter.displayText(value)); })),
          described(parameter)
    {
    }

    // RQ-DAW-001: several values can have the same text; the first one is taken. A text that none has changes nothing.
    float getValueForText(const juce::String& text) const override
    {
        const auto typed = text.trim();
        const bool isNumber = typed.isNotEmpty() && typed.containsOnly(numberCharacters);
        for (int value = described.minimum; value <= described.maximum; ++value)
        {
            const auto shown = toJuce(described.displayText(value));
            if (shown.equalsIgnoreCase(typed)
                || (isNumber && !described.scale.isNote && shown.getIntValue() == typed.getIntValue()))
                return convertTo0to1(static_cast<float>(value));
        }
        return convertTo0to1(static_cast<float>(get()));
    }

private:
    const Parameter& described;
};

/// Parameter with steps (RQ-DAW-001, DEC-DAW-003).
class SteppedParameter final : public juce::AudioParameterChoice
{
public:
    using AudioParameterChoice::AudioParameterChoice;

    // RQ-DAW-001: a text that no step has changes nothing.
    float getValueForText(const juce::String& text) const override
    {
        const int step = choices.indexOf(text.trim(), true);
        return convertTo0to1(static_cast<float>(step < 0 ? getIndex() : step));
    }
};

/// Names of the steps in the order of what they show, then those of the extension: its first step means that the other
/// parameter decides (RQ-DAW-002, DEC-PRM-003).
juce::StringArray stepNames(const Parameter& parameter, const Parameter* extension)
{
    juce::StringArray names;
    for (const int value : parameter.stepValuesInOrder())
        names.add(toJuce(parameter.displayText(value)));
    if (extension != nullptr)
        for (std::size_t step = 1; step < extension->steps.size(); ++step)
            names.add(toJuce(extension->steps[step].label));
    return names;
}

/// Parameter of the host for one of a target (RQ-DAW-001, RQ-DAW-002, DEC-DAW-003, DEC-DAW-004).
std::unique_ptr<juce::RangedAudioParameter> hostedParameter(Target target, const Parameter& parameter, const Parameter* extension)
{
    juce::String identifierStart;
    juce::String nameStart;
    if (target != Target::patch)
    {
        identifierStart = target == Target::toneA ? "a." : "b.";
        nameStart = target == Target::toneA ? "A " : "B ";
    }
    const juce::ParameterID identifier{identifierStart + toJuce(parameter.id), firstVersion};
    const auto name = nameStart + toJuce(parameter.name);
    if (parameter.steps.empty())
        return std::make_unique<ContinuousParameter>(identifier, name, parameter);
    const auto values = parameter.stepValuesInOrder();
    const int initial = parameter.steps[parameter.stepAt(parameter.initial)].value;
    return std::make_unique<SteppedParameter>(identifier, name, stepNames(parameter, extension),
                                              static_cast<int>(std::ranges::find(values, initial) - values.begin()));
}

} // namespace

// RQ-DAW-001, RQ-DAW-002, DEC-DAW-003
HostParameters::HostParameters(const jx10::ParameterSet& descriptions, juce::AudioProcessor& processor)
{
    for (const auto target : {Target::toneA, Target::toneB, Target::patch})
        for (const auto& parameter : descriptions.parameters())
        {
            if (parameter.level != editor::levelOf(target) || parameter.isExtension()
                || parameter.id.ends_with(toneNumberSuffix))
                continue;
            const auto* extension = descriptions.extensionOf(parameter);
            auto hosted = hostedParameter(target, parameter, extension);
            parameters.push_back({target, &parameter, extension, hosted.get()});
            processor.addParameter(hosted.release());
        }
}

// RQ-DAW-001
const std::vector<HostParameter>& HostParameters::all() const noexcept
{
    return parameters;
}

} // namespace superjx::plugin
