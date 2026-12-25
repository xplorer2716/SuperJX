// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/Change.hpp"
#include "jx10/ParameterSet.hpp"
#include "plugin/Processor.hpp"

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_processors/juce_audio_processors.h>

#include <algorithm>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace superjx;
using plugin::Processor;

namespace
{

constexpr int longestText = 64;

/// Parameters of the host with an identifier, in their order (RQ-DAW-001).
std::vector<juce::RangedAudioParameter*> parametersOf(const Processor& processor)
{
    std::vector<juce::RangedAudioParameter*> found;
    for (auto* parameter : processor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter))
            found.push_back(ranged);
    return found;
}

/// Parameter with this identifier (RQ-DAW-003).
juce::RangedAudioParameter* parameterNamed(const Processor& processor, const juce::String& identifier)
{
    const auto all = parametersOf(processor);
    const auto found = std::ranges::find_if(all, [&identifier](const juce::RangedAudioParameter* parameter)
                                            { return parameter->getParameterID() == identifier; });
    INFO("parameter " << identifier);
    REQUIRE(found != all.end());
    return *found;
}

/// Text of a value from its first one, which is 0 (RQ-DAW-001).
juce::String textAt(const juce::RangedAudioParameter& parameter, int position)
{
    const auto value = static_cast<float>(position) / static_cast<float>(parameter.getNumSteps() - 1);
    return parameter.getText(value, longestText);
}

/// Line of the recorded list for a parameter (RQ-DAW-003).
std::string recordOf(const juce::RangedAudioParameter& parameter)
{
    const auto identifier = parameter.getParameterID().toStdString();
    if (const auto* choice = dynamic_cast<const juce::AudioParameterChoice*>(&parameter))
        return identifier + ": " + choice->choices.joinIntoString(" | ").toStdString();
    const auto range = dynamic_cast<const juce::AudioParameterInt&>(parameter).getRange();
    return identifier + ": " + std::to_string(range.getStart()) + " to " + std::to_string(range.getEnd());
}

/// Lines of the recorded list, without its comments (RQ-DAW-003).
std::vector<std::string> recordedLines()
{
    std::ifstream stream(SUPERJX_HOST_PARAMETERS);
    std::vector<std::string> lines;
    for (std::string line; std::getline(stream, line);)
    {
        if (line.ends_with('\r'))
            line.pop_back();
        if (!line.empty() && !line.starts_with('#'))
            lines.push_back(line);
    }
    return lines;
}

} // namespace

SCENARIO("The host gets each parameter of both Tones and of the Patch", "[RQ-DAW-001][RQ-DAW-002][DEC-DAW-003]")
{
    GIVEN("a new plugin")
    {
        const Processor processor;
        const auto parameters = parametersOf(processor);
        REQUIRE(static_cast<int>(parameters.size()) == processor.getParameters().size());

        THEN("88 belong to a Tone, whose letter starts their name, and 29 to the Patch")
        {
            std::map<std::string, int> counts;
            for (const auto* parameter : parameters)
            {
                const auto identifier = parameter->getParameterID();
                const auto part = identifier.upToFirstOccurrenceOf(".", false, false).toStdString();
                ++counts[part];
                INFO(identifier);
                if (part != "patch")
                    CHECK(parameter->getName(longestText).startsWith(juce::String(part).toUpperCase() + " "));
            }
            CHECK(counts == std::map<std::string, int>{{"a", 44}, {"b", 44}, {"patch", 29}});
        }
        THEN("all can be automated, have different names, and none is a Tone number")
        {
            std::set<juce::String> names;
            for (const auto* parameter : parameters)
            {
                INFO(parameter->getParameterID());
                CHECK(parameter->isAutomatable());
                CHECK_FALSE(parameter->isMetaParameter());
                CHECK_FALSE(parameter->getParameterID().containsIgnoreCase("toneNumber"));
                names.insert(parameter->getName(longestText));
            }
            CHECK(names.size() == parameters.size());
            CHECK(names.contains("A LPF Cutoff"));
            CHECK(names.contains("B LPF Cutoff"));
        }
        THEN("the key mode and the bend range are one parameter each")
        {
            CHECK(recordOf(*parameterNamed(processor, "patch.common.keyMode"))
                  == "patch.common.keyMode: Dual | Split | Whole Upper | Whole Lower | X-Fade | T-Voice");
            CHECK(recordOf(*parameterNamed(processor, "patch.common.bendRange")) == "patch.common.bendRange: 2 | 3 | 4 | 7 | 12");
        }
        THEN("their values are those of the starting sound")
        {
            for (const auto* parameter : parameters)
            {
                INFO(parameter->getParameterID());
                CHECK(parameter->getValue() == parameter->getDefaultValue());
            }
            CHECK(parameterNamed(processor, "a.tone.dco1.range")->getCurrentValueAsText() == "8'");
            CHECK(parameterNamed(processor, "b.tone.lfo.waveform")->getCurrentValueAsText() == "Triangle");
            CHECK(parameterNamed(processor, "patch.upper.chromaticShift")->getCurrentValueAsText() == "0");
        }
    }
}

SCENARIO("The identifiers of the host parameters are permanent", "[RQ-DAW-003][DEC-DAW-004]")
{
    GIVEN("a new plugin and the recorded list")
    {
        const Processor processor;
        const auto recorded = recordedLines();
        std::vector<std::string> present;
        for (const auto* parameter : parametersOf(processor))
            present.push_back(recordOf(*parameter));

        THEN("no recorded parameter is missing or changed")
        {
            REQUIRE_FALSE(recorded.empty());
            for (const auto& line : recorded)
            {
                INFO("removed or changed: " << line);
                CHECK(std::ranges::find(present, line) != present.end());
            }
        }
        THEN("each parameter is recorded")
        {
            for (const auto& line : present)
            {
                INFO("not recorded: " << line);
                CHECK(std::ranges::find(recorded, line) != recorded.end());
            }
        }
        THEN("their VST3 numbers are all different, and they belong to the first version")
        {
            std::set<std::uint32_t> numbers;
            for (const auto* parameter : parametersOf(processor))
            {
                numbers.insert(juce::VST3ClientExtensions::convertJuceParameterId(parameter->getParameterID()));
                CHECK(parameter->getVersionHint() == 1);
            }
            CHECK(numbers.size() == recorded.size());
        }
    }
}

SCENARIO("The host shows and reads the values as the JX-10 does", "[RQ-DAW-001][RQ-DAW-002][RQ-PRM-006]")
{
    GIVEN("a new plugin")
    {
        const Processor processor;

        THEN("each value of a continuous parameter has the text of the JX-10")
        {
            const auto& descriptions = jx10::ParameterSet::vecoven3();
            int count = 0;
            for (const auto& described : descriptions.parameters())
            {
                if (!described.steps.empty() || described.id.ends_with("toneNumber"))
                    continue;
                ++count;
                const juce::String prefix = described.level == jx10::Level::tone ? "b." : "";
                const auto* const parameter = parameterNamed(processor, prefix + juce::String(described.id));
                for (int raw = described.minimum; raw <= described.maximum; ++raw)
                    if (textAt(*parameter, raw - described.minimum) != juce::String(described.displayText(raw)))
                        FAIL_CHECK(described.id << " at " << raw);
            }
            CHECK(count > 0);
        }
        THEN("a shift goes from the lowest to the highest one")
        {
            const auto* const shift = parameterNamed(processor, "patch.lower.chromaticShift");
            CHECK(textAt(*shift, 0) == "-24");
            CHECK(textAt(*shift, 23) == "-1");
            CHECK(textAt(*shift, 24) == "0");
            CHECK(textAt(*shift, 48) == "+24");
        }
        THEN("a typed text gives the first value that has it, with or without its zeros and its sign")
        {
            const auto typed = [&processor](const char* identifier, const char* text)
            {
                const auto* const parameter = parameterNamed(processor, identifier);
                return parameter->getText(parameter->getValueForText(text), longestText);
            };
            const auto* const cutoff = parameterNamed(processor, "a.tone.vcf.cutoff");
            CHECK(cutoff->convertFrom0to1(cutoff->getValueForText("50")) == 64.0f);
            CHECK(typed("a.tone.vcf.cutoff", "7") == "07");
            CHECK(typed("a.tone.dco1.tune", "-12") == "-12");
            CHECK(typed("a.tone.dco1.tune", "5") == typed("a.tone.dco1.tune", "+05"));
            CHECK(typed("patch.common.upperSplitPoint", " c4 ") == "C4");
            CHECK(typed("a.tone.dco1.waveform", "Pulse") == "Pulse");
        }
        THEN("a text that no value has leaves the parameter at its value")
        {
            for (const auto* identifier : {"a.tone.vcf.cutoff", "a.tone.dco1.waveform", "patch.common.upperSplitPoint"})
            {
                const auto* const parameter = parameterNamed(processor, identifier);
                INFO(identifier);
                CHECK(parameter->getValueForText("nothing") == parameter->getValue());
                CHECK(parameter->getValueForText("500") == parameter->getValue());
            }
        }
    }
}
