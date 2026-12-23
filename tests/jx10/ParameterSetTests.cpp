// SPDX-License-Identifier: AGPL-3.0-or-later
#include "jx10/EmbeddedDescriptions.hpp"
#include "jx10/ParameterSet.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <algorithm>
#include <set>
#include <utility>

using namespace superjx::jx10;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::MessageMatches;

namespace
{

/// Parameter that a test needs; the test stops if it is missing (RQ-PRM-001).
const Parameter& parameter(std::string_view id)
{
    const Parameter* found = ParameterSet::vecoven3().find(id);
    INFO("parameter " << id);
    REQUIRE(found != nullptr);
    return *found;
}

/// Small valid file, with one text replaced by another (RQ-PRM-005).
std::string descriptionWith(std::string_view text = {}, std::string_view replacement = {})
{
    std::string json = R"({"rom": "test",
        "names": [
            {"id": "tone.name", "level": "tone", "name": "Tone Name", "sysex": 0, "length": 10},
            {"id": "patch.name", "level": "patch", "name": "Patch Name", "sysex": 0, "length": 18}],
        "parameters": [
            {"id": "tone.first", "level": "tone", "section": "A", "name": "First", "caption": "ONE", "sysex": 11, "control": 0,
             "kind": "range", "min": 0, "max": 127, "display": {"from": 0, "to": 99}},
            {"id": "tone.second", "level": "tone", "section": "A", "name": "Second", "caption": "TWO", "sysex": 12, "control": 1,
             "kind": "steps", "steps": [{"value": 0, "label": "Off"}, {"value": 64, "label": "On"}]}]})";
    if (!text.empty())
    {
        const auto position = json.find(text);
        REQUIRE(position != std::string::npos);
        json.replace(position, text.size(), replacement);
    }
    return json;
}

} // namespace

SCENARIO("The data file describes the whole JX-10", "[RQ-PRM-001][RQ-PRM-002][RQ-PRM-003][DEC-PRM-001][DEC-PRM-002]")
{
    GIVEN("the file placed in the library")
    {
        const auto& set = ParameterSet::vecoven3();

        THEN("it holds 44 Tone and 33 Patch parameters, whose numbers are all different")
        {
            CHECK_FALSE(vecoven3Json().empty());
            CHECK(set.rom() == "vecoven-3.x");
            std::set<std::pair<Level, int>> numbers;
            std::set<int> controls;
            std::set<std::string> names;
            for (const auto& entry : set.parameters())
            {
                numbers.emplace(entry.level, entry.sysexNumber);
                names.insert(entry.name);
                if (entry.controlNumber)
                    controls.insert(*entry.controlNumber);
            }
            const auto tones = std::ranges::count(set.parameters(), Level::tone, &Parameter::level);
            CHECK(tones == 44);
            CHECK(set.parameters().size() == 44 + 33);
            CHECK(numbers.size() == 44 + 33);
            CHECK(names.size() == 44 + 33);
            CHECK(controls.size() == 44);
        }
        THEN("the names have 10 and 18 characters")
        {
            CHECK(set.nameField(Level::tone).length == 10);
            CHECK(set.nameField(Level::patch).length == 18);
        }
        THEN("known parameters have their numbers")
        {
            CHECK(parameter("tone.vcf.cutoff").sysexNumber == 0x22);
            CHECK(parameter("tone.vcf.cutoff").controlNumber == 23);
            CHECK(parameter("tone.vca.envMode").sysexNumber == 0x3A);
            CHECK(parameter("tone.vca.envMode").controlNumber == 47);
            CHECK_FALSE(parameter("patch.chase.level").controlNumber.has_value());
        }
        THEN("a number finds its parameter, and a number that is not described finds none")
        {
            CHECK(set.findBySysex(Level::tone, 0x22) == set.find("tone.vcf.cutoff"));
            CHECK(set.findBySysex(Level::patch, 0x22) != set.find("tone.vcf.cutoff"));
            CHECK(set.findBySysex(Level::tone, 0x17) == nullptr);
            CHECK(set.find("tone.unknown") == nullptr);
        }
    }
}

SCENARIO("A value between two positions belongs to the lower one", "[RQ-PRM-004]")
{
    GIVEN("DCO1 Range")
    {
        const auto& range = parameter("tone.dco1.range");
        THEN("each position covers 32 values")
        {
            CHECK(range.steps.at(range.stepAt(0x00)).label == "16'");
            CHECK(range.steps.at(range.stepAt(0x1F)).label == "16'");
            CHECK(range.steps.at(range.stepAt(0x3F)).label == "8'");
            CHECK(range.steps.at(range.stepAt(0x40)).label == "4'");
            CHECK(range.steps.at(range.stepAt(0x7F)).label == "2'");
        }
        THEN("8' is sent as 20H")
        {
            CHECK(range.steps.at(1).label == "8'");
            CHECK(range.steps.at(1).value == 0x20);
        }
    }
    GIVEN("the chromatic shift of the upper Tone")
    {
        const auto& shift = parameter("patch.upper.chromaticShift");
        THEN("68H means -24 and 18H means +24")
        {
            CHECK(shift.displayText(0x68) == "-24");
            CHECK(shift.displayText(0x18) == "+24");
        }
    }
}

SCENARIO("A value is shown as on the JX-10", "[RQ-PRM-006][DEC-PRM-005]")
{
    GIVEN("a parameter shown from 00 to 99")
    {
        const auto& cutoff = parameter("tone.vcf.cutoff");
        THEN("the texts are 00, 50 and 99")
        {
            CHECK(cutoff.displayText(0x00) == "00");
            CHECK(cutoff.displayText(0x40) == "50");
            CHECK(cutoff.displayText(0x41) == "50");
            CHECK(cutoff.displayText(0x7F) == "99");
        }
        THEN("the 128 raw values give the 100 texts in order")
        {
            std::set<std::string> texts;
            std::string previous;
            for (int raw = 0; raw <= 0x7F; ++raw)
            {
                const auto text = cutoff.displayText(raw);
                CHECK(previous <= text);
                texts.insert(text);
                previous = text;
            }
            CHECK(texts.size() == 100);
        }
    }
    GIVEN("parameters with a sign")
    {
        THEN("the most frequent tunes of the supplied Tones are all 0")
        {
            const auto& tune = parameter("tone.dco1.tune");
            CHECK(tune.displayText(0x00) == "-12");
            CHECK(tune.displayText(0x3E) == "00");
            CHECK(tune.displayText(0x40) == "00");
            CHECK(tune.displayText(0x42) == "00");
            CHECK(tune.displayText(0x47) == "+01");
            CHECK(tune.displayText(0x7F) == "+12");
        }
        THEN("the fine tune goes from -50 to +50")
        {
            const auto& fine = parameter("tone.dco2.fineTune");
            CHECK(fine.displayText(0x00) == "-50");
            CHECK(fine.displayText(0x40) == "00");
            CHECK(fine.displayText(0x7F) == "+50");
        }
    }
    GIVEN("a split point")
    {
        const auto& split = parameter("patch.common.upperSplitPoint");
        THEN("it is a note, with + for a sharp")
        {
            CHECK(split.displayText(60) == "C4");
            CHECK(split.displayText(61) == "C+4");
            CHECK(split.displayText(28) == "E1");
            CHECK(split.displayText(103) == "G7");
        }
        THEN("a value outside its range shows the nearest bound")
        {
            CHECK(split.displayText(0) == split.displayText(21));
            CHECK(split.displayText(127) == split.displayText(108));
        }
    }
    GIVEN("scales that start at 1")
    {
        THEN("both ends are reached")
        {
            CHECK(parameter("patch.upper.toneNumber").displayText(0) == "1");
            CHECK(parameter("patch.upper.toneNumber").displayText(99) == "100");
            CHECK(parameter("patch.chase.time").displayText(1) == "01");
            CHECK(parameter("patch.chase.time").displayText(127) == "99");
        }
    }
}

SCENARIO("A parameter added to the file needs no code", "[RQ-PRM-001]")
{
    GIVEN("a file that describes other parameters")
    {
        const auto set = ParameterSet::fromJson(descriptionWith());
        THEN("they can be read")
        {
            REQUIRE(set.parameters().size() == 2);
            const auto& first = set.parameters().front();
            CHECK(first.name == "First");
            CHECK(first.caption == "ONE");
            CHECK(first.section == "A");
            CHECK(first.steps.empty());
            CHECK(set.parameters().back().steps.size() == 2);
        }
    }
}

SCENARIO("An invalid file is refused and names its fault", "[RQ-PRM-005]")
{
    const auto refused = [](const std::string& json, const std::string& entry, const std::string& reason) {
        INFO(json);
        CHECK_THROWS_MATCHES(ParameterSet::fromJson(json), InvalidDescription,
                             MessageMatches(ContainsSubstring(entry) && ContainsSubstring(reason)));
    };
    GIVEN("a repeated number")
    {
        THEN("both entries are named")
        {
            refused(descriptionWith("\"sysex\": 12", "\"sysex\": 11"), "tone.second", "tone.first");
            refused(descriptionWith("\"control\": 1", "\"control\": 0"), "tone.second", "tone.first");
            refused(descriptionWith("tone.second", "tone.first"), "tone.first", "id");
            refused(descriptionWith("\"sysex\": 11", "\"sysex\": 9"), "tone.first", "tone.name");
        }
    }
    GIVEN("a missing field")
    {
        THEN("the entry and the field are named")
        {
            for (const std::string field : {"section", "name", "caption", "sysex", "control", "min", "max", "display"})
                refused(descriptionWith("\"" + field + "\": " + (field == "section" ? "\"A\"" : field == "name" ? "\"First\""
                                        : field == "caption" ? "\"ONE\"" : field == "sysex" ? "11" : field == "control" ? "0"
                                        : field == "min" ? "0" : field == "max" ? "127" : "{\"from\": 0, \"to\": 99}"),
                                        "\"other\": 0"),
                        "tone.first", field);
            refused(descriptionWith("\"id\": \"tone.first\", ", ""), "parameter 1", "id");
            refused(descriptionWith("\"value\": 64, ", ""), "tone.second", "value");
        }
    }
    GIVEN("a value that is not possible")
    {
        THEN("the entry is named")
        {
            refused(descriptionWith("\"max\": 127", "\"max\": 128"), "tone.first", "max");
            refused(descriptionWith("\"value\": 64", "\"value\": 200"), "tone.second", "value");
            refused(descriptionWith("\"sysex\": 11", "\"sysex\": -1"), "tone.first", "sysex");
            refused(descriptionWith("\"min\": 0", "\"min\": 127"), "tone.first", "min");
            refused(descriptionWith("\"value\": 64", "\"value\": 0"), "tone.second", "steps");
            refused(descriptionWith("\"to\": 99", "\"to\": 0"), "tone.first", "display");
            refused(descriptionWith("\"range\"", "\"knob\""), "tone.first", "kind");
            refused(descriptionWith("\"level\": \"tone\", \"section\"", "\"level\": \"bank\", \"section\""), "tone.first", "level");
        }
    }
    GIVEN("a text that is not a description")
    {
        THEN("it is refused")
        {
            refused("{", "file", "JSON");
            refused("{}", "file", "rom");
            refused(descriptionWith("\"patch\", \"name\": \"Patch Name\"", "\"tone\", \"name\": \"Patch Name\""), "patch.name", "tone.name");
        }
    }
}
