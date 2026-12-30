// SPDX-License-Identifier: AGPL-3.0-or-later
#include "jx10/EmbeddedDescriptions.hpp"
#include "jx10/ParameterSet.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <algorithm>
#include <map>
#include <ranges>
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
            {"id": "tone.name", "level": "tone", "name": "Tone Name", "sysex": 0, "length": 10, "initial": "TONE"},
            {"id": "patch.name", "level": "patch", "name": "Patch Name", "sysex": 0, "length": 18, "initial": "PATCH"}],
        "undescribed": [{"level": "tone", "sysex": 10, "initial": 32}],
        "parameters": [
            {"id": "tone.first", "level": "tone", "section": "A", "name": "First", "caption": "ONE", "sysex": 11, "control": 0,
             "kind": "range", "min": 0, "max": 127, "display": {"from": 0, "to": 99}, "initial": 100},
            {"id": "tone.second", "level": "tone", "section": "A", "name": "Second", "caption": "TWO", "sysex": 12, "control": 1,
             "kind": "steps", "steps": [{"value": 0, "label": "Off"}, {"value": 64, "label": "On"}], "initial": 64}]})";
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

SCENARIO("The waves of the DCOs have the values of the JX-10", "[RQ-PRM-002]")
{
    GIVEN("the waveform of either DCO")
    {
        for (const auto* identifier : {"tone.dco1.waveform", "tone.dco2.waveform"})
        {
            const auto& waveform = parameter(identifier);
            THEN(std::string(identifier) + " is Noise, Square, Pulse then Saw")
            {
                CHECK(waveform.displayText(0x00) == "Noise");
                CHECK(waveform.displayText(0x20) == "Square");
                CHECK(waveform.displayText(0x40) == "Pulse");
                CHECK(waveform.displayText(0x60) == "Saw");
            }
        }
    }
}

SCENARIO("The file gives the starting sound", "[RQ-MID-014][RQ-SYX-007][DEC-PRM-006]")
{
    GIVEN("the file placed in the library")
    {
        const auto& set = ParameterSet::vecoven3();
        const auto& tone = set.startingValues(Level::tone);
        const auto& patch = set.startingValues(Level::patch);

        THEN("a Tone has the 59 bytes of its APR message, and a Patch the 53 of its own")
        {
            CHECK(tone.size() == 59);
            CHECK(patch.size() == 53);
        }
        THEN("each parameter shows its text, and those that are not listed are 0, Off, None or centred")
        {
            const std::map<std::string, std::string> listed{
                {"tone.dco1.range", "8'"},           {"tone.dco2.range", "8'"},
                {"tone.dco1.waveform", "Saw"},       {"tone.dco2.waveform", "Saw"},
                {"tone.mixer.dco1Level", "99"},      {"tone.vcf.cutoff", "99"},
                {"tone.vca.level", "99"},            {"tone.vca.envMode", "Env2+"},
                {"tone.dco.envMode", "Env2+"},       {"tone.mixer.envMode", "Env2+"},
                {"tone.vcf.envMode", "Env2+"},       {"tone.lfo.waveform", "Triangle"},
                {"tone.lfo.rate", "50"},             {"tone.env1.decay", "50"},
                {"tone.env2.decay", "50"},           {"tone.env1.sustain", "99"},
                {"tone.env2.sustain", "99"},         {"tone.env1.release", "10"},
                {"tone.env2.release", "10"},         {"patch.common.keyMode", "Dual"},
                {"patch.common.balance", "50"},      {"patch.common.upperSplitPoint", "C4"},
                {"patch.common.lowerSplitPoint", "B3"}, {"patch.common.totalVolume", "99"},
                {"patch.common.bendRange", "2"},     {"patch.upper.toneNumber", "1"},
                {"patch.lower.toneNumber", "2"},     {"patch.upper.keyAssign", "Poly 1"},
                {"patch.lower.keyAssign", "Poly 1"}, {"patch.upper.hold", "On"},
                {"patch.lower.hold", "On"},          {"patch.upper.bender", "On"},
                {"patch.lower.bender", "On"},        {"patch.chase.time", "01"},
                {"patch.chase.mode", "U-L"}};
            const std::set<std::string> neutral{"0", "00", "Off", "None"};
            std::size_t listedCount = 0;
            for (const auto& entry : set.parameters())
            {
                INFO(entry.id);
                const auto& values = entry.level == Level::tone ? tone : patch;
                CHECK(values.at(static_cast<std::size_t>(entry.sysexNumber)) == entry.initial);
                const auto expected = listed.find(entry.id);
                if (expected == listed.end())
                    CHECK(neutral.contains(entry.displayText(entry.initial)));
                else
                {
                    ++listedCount;
                    CHECK(entry.displayText(entry.initial) == expected->second);
                }
            }
            CHECK(listedCount == listed.size());
        }
        THEN("the raw values are the agreed ones, and 0 for every other parameter")
        {
            const std::map<std::string, int> raw{
                {"tone.dco1.range", 32},              {"tone.dco2.range", 32},
                {"tone.dco1.waveform", 96},           {"tone.dco2.waveform", 96},
                {"tone.dco1.tune", 64},               {"tone.dco2.tune", 64},
                {"tone.dco2.fineTune", 64},           {"tone.mixer.dco1Level", 127},
                {"tone.dco.envMode", 32},             {"tone.mixer.envMode", 32},
                {"tone.vcf.envMode", 32},             {"tone.vcf.cutoff", 127},
                {"tone.vca.level", 127},              {"tone.vca.envMode", 64},
                {"tone.lfo.waveform", 64},            {"tone.lfo.rate", 64},
                {"tone.env1.decay", 64},              {"tone.env2.decay", 64},
                {"tone.env1.sustain", 127},           {"tone.env2.sustain", 127},
                {"tone.env1.release", 13},            {"tone.env2.release", 13},
                {"patch.common.balance", 64},         {"patch.common.dualDetune", 64},
                {"patch.common.upperSplitPoint", 39}, {"patch.common.lowerSplitPoint", 38},
                {"patch.common.totalVolume", 127},    {"patch.lower.toneNumber", 1},
                {"patch.upper.unisonDetune", 64},     {"patch.lower.unisonDetune", 64},
                {"patch.upper.hold", 1},              {"patch.lower.hold", 1},
                {"patch.upper.bender", 1},            {"patch.lower.bender", 1},
                {"patch.chase.time", 1}};
            std::size_t foundCount = 0;
            for (const auto& entry : set.parameters())
            {
                INFO(entry.id);
                const auto expected = raw.find(entry.id);
                foundCount += expected == raw.end() ? 0 : 1;
                CHECK(entry.initial == (expected == raw.end() ? 0 : expected->second));
            }
            CHECK(foundCount == raw.size());
        }
        THEN("the names are completed with spaces")
        {
            const std::string toneName = "INIT TONE ";
            const std::string patchName = "INIT PATCH        ";
            CHECK(std::ranges::equal(toneName, tone | std::views::take(10)));
            CHECK(std::ranges::equal(patchName, patch | std::views::take(18)));
        }
        THEN("the bytes that no parameter describes have those of the real Tones, and 0 in a Patch")
        {
            CHECK(tone.at(0x0A) == 0x20);
            for (const std::size_t number : {0x17, 0x18, 0x19, 0x39})
                CHECK(tone.at(number) == 0x7F);
            CHECK(patch.at(0x25) == 0);
            CHECK(patch.at(0x2E) == 0);
        }
    }
}

SCENARIO("A name is completed with spaces or refused", "[RQ-MID-014][RQ-TON-004]")
{
    GIVEN("the name of a Tone, of 10 characters")
    {
        const auto& name = ParameterSet::vecoven3().nameField(Level::tone);
        THEN("a text of 10 characters at most, from 20H to 7EH, is accepted")
        {
            CHECK(name.completed("PAD") == "PAD       ");
            CHECK(name.completed("") == "          ");
            CHECK(name.completed(" ~23456789") == " ~23456789");
        }
        THEN("a longer text or another character is refused")
        {
            CHECK(name.completed("12345678901") == std::nullopt);
            CHECK(name.completed("\xC3\xA9") == std::nullopt);
            CHECK(name.completed("A\x1F") == std::nullopt);
            CHECK(name.completed("A\x7F") == std::nullopt);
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
        THEN("it is a note numbered as on the JX-10, with + for a sharp") // FACT-HWT-196
        {
            CHECK(split.displayText(7) == "E1");
            CHECK(split.displayText(38) == "B3");
            CHECK(split.displayText(39) == "C4");
            CHECK(split.displayText(40) == "C+4");
            CHECK(split.displayText(82) == "G7");
        }
        THEN("both split points go from A0 to C8")
        {
            for (const auto* identifier : {"patch.common.upperSplitPoint", "patch.common.lowerSplitPoint"})
            {
                INFO(identifier);
                const auto& described = parameter(identifier);
                CHECK(described.minimum == 0);
                CHECK(described.maximum == 87);
                CHECK(described.displayText(0) == "A0");
                CHECK(described.displayText(87) == "C8");
            }
        }
        THEN("a value outside its range shows the nearest bound")
        {
            CHECK(split.displayText(127) == split.displayText(87));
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

SCENARIO("The steps are given in the order of what they show", "[RQ-DAW-001][RQ-GUI-003]")
{
    GIVEN("a parameter with negative steps, one without, and a continuous one")
    {
        const auto& set = ParameterSet::vecoven3();
        THEN("the negative steps come first, and a continuous parameter has none")
        {
            const auto shifts = set.find("patch.upper.chromaticShift")->stepValuesInOrder();
            REQUIRE(shifts.size() == 49);
            CHECK(shifts.front() == 104);
            CHECK(shifts[23] == 127);
            CHECK(shifts[24] == 0);
            CHECK(shifts.back() == 24);
            CHECK(set.find("tone.dco1.range")->stepValuesInOrder() == std::vector{0x00, 0x20, 0x40, 0x60});
            CHECK(set.find("tone.vcf.cutoff")->stepValuesInOrder().empty());
        }
    }
}

SCENARIO("A parameter spread over two is found with its extension", "[RQ-DAW-002][RQ-PAT-002][RQ-PAT-003]")
{
    GIVEN("the parameters of the JX-10")
    {
        const auto& set = ParameterSet::vecoven3();
        THEN("only the key mode and the bend range have one")
        {
            for (const auto& parameter : set.parameters())
            {
                INFO(parameter.id);
                const bool isSpread = parameter.id == "patch.common.keyMode" || parameter.id == "patch.common.bendRange";
                const auto* extension = set.extensionOf(parameter);
                CHECK((extension != nullptr) == isSpread);
                CHECK((extension == nullptr || extension->isExtension()));
                CHECK(parameter.isExtension() == (parameter.id == "patch.common.keyModeExtension"
                                                  || parameter.id == "patch.common.bendRangeExtension"));
            }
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
    GIVEN("a help text that is empty or too long")
    {
        THEN("the entry is named")
        {
            const auto withHelp = [](std::size_t length)
            { return descriptionWith("\"caption\": \"ONE\"", "\"caption\": \"ONE\", \"help\": \"" + std::string(length, 'x') + "\""); };
            refused(withHelp(0), "tone.first", "help");
            refused(withHelp(221), "tone.first", "help");
            CHECK(ParameterSet::fromJson(withHelp(220)).find("tone.first")->help.size() == 220);
            CHECK(ParameterSet::fromJson(descriptionWith()).find("tone.first")->help.empty());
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
    GIVEN("a starting value that is missing or not possible")
    {
        THEN("the entry is named")
        {
            refused(descriptionWith(", \"initial\": 100", ""), "tone.first", "initial");
            refused(descriptionWith("\"initial\": 100", "\"initial\": 128"), "tone.first", "initial");
            refused(descriptionWith("\"min\": 0", "\"min\": 101"), "tone.first", "initial");
            refused(descriptionWith("\"initial\": 64", "\"initial\": 63"), "tone.second", "initial");
            refused(descriptionWith("\"TONE\"", "\"TONE NAME 1\""), "tone.name", "initial");
            refused(descriptionWith("\"PATCH\"", "\"P\xC3\xA9\""), "patch.name", "initial");
        }
        THEN("an undescribed byte that is missing, repeated or not possible is named")
        {
            refused(descriptionWith("\"undescribed\"", "\"other\""), "file", "undescribed");
            refused(descriptionWith("\"sysex\": 10,", "\"sysex\": 13,"), "file", "sysex 10 of the level tone");
            refused(descriptionWith("\"sysex\": 10,", "\"sysex\": 12,"), "undescribed 1", "tone.second");
            refused(descriptionWith("\"initial\": 32", "\"initial\": 128"), "undescribed 1", "initial");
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
