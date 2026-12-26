// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/SoundChoices.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <set>
#include <string>
#include <variant>
#include <vector>

using namespace superjx;
using namespace superjx::editor;

namespace
{

/// Choice with this identifier (RQ-STA-009).
SoundChoice choiceNamed(const std::string& identifier)
{
    const auto all = soundChoices(jx10::ParameterSet::vecoven3());
    const auto found = std::ranges::find(all, identifier, &SoundChoice::identifier);
    INFO("choice " << identifier);
    REQUIRE(found != all.end());
    return *found;
}

/// Value that a controller gives to a choice of one parameter (RQ-STA-008).
int valueFor(const SoundChoice& choice, int controllerValue)
{
    return std::get<HostValue>(choice.changeFor(controllerValue)).value;
}

} // namespace

SCENARIO("The choices of the sound are the parameters of both Tones and of the Patch", "[RQ-STA-009][RQ-DAW-001][RQ-DAW-002][DEC-STA-012]")
{
    GIVEN("the choices")
    {
        const auto all = soundChoices(jx10::ParameterSet::vecoven3());
        THEN("there are 88 for the Tones and 29 for the Patch, without a Tone number, all different")
        {
            CHECK(std::ranges::count(all, Target::patch, &SoundChoice::target) == 29);
            CHECK(all.size() == 117);
            std::set<std::string> identifiers;
            std::set<std::string> names;
            for (const auto& choice : all)
            {
                identifiers.insert(choice.identifier());
                names.insert(choice.name());
                CHECK_FALSE(choice.identifier().ends_with("toneNumber"));
            }
            CHECK(identifiers.size() == all.size());
            CHECK(names.size() == all.size());
        }
    }
}

SCENARIO("The values of a controller are spread over a parameter", "[RQ-STA-008]")
{
    GIVEN("a split point, from 21 to 108")
    {
        const auto choice = choiceNamed("patch.common.upperSplitPoint");
        THEN("0 and 127 give its limits, and every value is one of its own")
        {
            CHECK(valueFor(choice, 0) == 21);
            CHECK(valueFor(choice, 127) == 108);
            for (int value = 1; value < 128; ++value)
                CHECK(valueFor(choice, value) - valueFor(choice, value - 1) <= 1);
        }
    }
    GIVEN("a parameter from 0 to 127")
    {
        const auto choice = choiceNamed("a.tone.vcf.cutoff");
        THEN("each value is given as it is")
        {
            for (int value = 0; value < 128; ++value)
                CHECK(valueFor(choice, value) == value);
        }
    }
    GIVEN("\"DCO1 Range\", with four steps")
    {
        const auto choice = choiceNamed("a.tone.dco1.range");
        THEN("the steps have equal shares, from 16' to 2'")
        {
            std::vector<std::string> texts;
            for (const int value : {0, 31, 32, 63, 64, 95, 96, 127})
                texts.push_back(choice.described->displayText(valueFor(choice, value)));
            CHECK(texts == std::vector<std::string>{"16'", "16'", "8'", "8'", "4'", "4'", "2'", "2'"});
        }
    }
    GIVEN("a parameter of two steps")
    {
        const auto choice = choiceNamed("patch.upper.hold");
        THEN("63 gives the first one, and 64 the second one")
        {
            CHECK(valueFor(choice, 63) == choice.described->steps[0].value);
            CHECK(valueFor(choice, 64) == choice.described->steps[1].value);
        }
    }
    GIVEN("the key mode and the bend range, held by two parameters each")
    {
        const auto mode = choiceNamed("patch.common.keyMode");
        const auto range = choiceNamed("patch.common.bendRange");
        THEN("they are one choice, with equal shares")
        {
            CHECK(std::get<KeyMode>(mode.changeFor(0)) == KeyMode::dual);
            CHECK(std::get<KeyMode>(mode.changeFor(127)) == KeyMode::tVoice);
            CHECK(std::get<BendRange>(range.changeFor(0)).semitones == 2);
            CHECK(std::get<BendRange>(range.changeFor(127)).semitones == 12);
        }
    }
}
