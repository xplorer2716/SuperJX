// SPDX-License-Identifier: AGPL-3.0-or-later
#include "jx10/ParameterSet.hpp"

#include "jx10/EmbeddedDescriptions.hpp"
#include "jx10/Protocol.hpp"

#include <juce_core/juce_core.h>

#include <algorithm>
#include <array>
#include <map>
#include <utility>

namespace superjx::jx10
{

namespace
{

// Field names of the data file (DEC-PRM-001)
namespace field
{
constexpr auto caption = "caption";
constexpr auto control = "control";
constexpr auto display = "display";
constexpr auto from = "from";
constexpr auto help = "help";
constexpr auto id = "id";
constexpr auto initial = "initial";
constexpr auto kind = "kind";
constexpr auto label = "label";
constexpr auto length = "length";
constexpr auto level = "level";
constexpr auto max = "max";
constexpr auto min = "min";
constexpr auto name = "name";
constexpr auto names = "names";
constexpr auto parameters = "parameters";
constexpr auto rom = "rom";
constexpr auto section = "section";
constexpr auto steps = "steps";
constexpr auto sysex = "sysex";
constexpr auto to = "to";
constexpr auto undescribed = "undescribed";
constexpr auto value = "value";
} // namespace field

// Fixed values of the data file (DEC-PRM-004, DEC-PRM-005)
constexpr auto toneLevel = "tone";
constexpr auto patchLevel = "patch";
constexpr auto rangeKind = "range";
constexpr auto stepsKind = "steps";
constexpr auto noteScale = "note";
const std::string wholeFile = "file"; // Not a literal: GCC warns of a dangling reference when list() is given a temporary

/// End of the identifier of a parameter that holds the last steps of another one (RQ-PAT-002, RQ-PAT-003).
constexpr std::string_view extensionSuffix = "Extension";

constexpr int notesPerOctave = 12;
constexpr int octaveOfNoteZero = -1; // The middle C, note 60 of MIDI, is C4 (FACT-VEC-067)
constexpr int lowestNote = 21;       // A0, which the JX-10 numbers 0 in its split points (RQ-PRM-003, FACT-HWT-196)
constexpr int highestTwoDigits = 99;
constexpr int longestHelp = 220; // RQ-PRM-007

// Characters of a name (RQ-TON-004, RQ-PAT-005, FACT-VEC-116)
constexpr char firstCharacter = 0x20;
constexpr char lastCharacter = 0x7E;

/// Stops the reading and names the faulty entry (RQ-PRM-005).
[[noreturn]] void refuse(const std::string& entry, const std::string& reason)
{
    throw InvalidDescription(entry + ": " + reason);
}

/// Field that must be there (RQ-PRM-005).
const juce::var& required(const juce::var& object, const char* name, const std::string& entry)
{
    const auto* properties = object.getDynamicObject();
    if (properties == nullptr || !properties->hasProperty(name))
        refuse(entry, std::string("missing field ") + name);
    return properties->getProperty(name);
}

/// Text field that is not empty (RQ-PRM-005).
std::string text(const juce::var& object, const char* name, const std::string& entry)
{
    const auto& value = required(object, name, entry);
    if (!value.isString() || value.toString().isEmpty())
        refuse(entry, std::string("text expected in ") + name);
    return value.toString().toStdString();
}

/// Whole number between two bounds (RQ-PRM-005).
int number(const juce::var& object, const char* name, const std::string& entry, int lowest, int highest)
{
    const auto& value = required(object, name, entry);
    if (!value.isInt() || static_cast<int>(value) < lowest || static_cast<int>(value) > highest)
        refuse(entry, std::string("whole number from ") + std::to_string(lowest) + " to " + std::to_string(highest)
                          + " expected in " + name);
    return static_cast<int>(value);
}

/// Whole number that fits in a MIDI data byte (RQ-PRM-005).
int dataNumber(const juce::var& object, const char* name, const std::string& entry)
{
    return number(object, name, entry, 0, maxDataValue);
}

/// List field that is not empty (RQ-PRM-005).
const juce::Array<juce::var>& list(const juce::var& object, const char* name, const std::string& entry)
{
    const auto* items = required(object, name, entry).getArray();
    if (items == nullptr || items->isEmpty())
        refuse(entry, std::string("list expected in ") + name);
    return *items;
}

/// Level of an entry (RQ-PRM-002, RQ-PRM-003).
Level level(const juce::var& object, const std::string& entry)
{
    const auto value = text(object, field::level, entry);
    if (value != toneLevel && value != patchLevel)
        refuse(entry, std::string("unknown ") + field::level + " " + value);
    return value == toneLevel ? Level::tone : Level::patch;
}

/// Positions of a stepped parameter, in increasing order (RQ-PRM-004, RQ-PRM-005).
std::vector<Step> readSteps(const juce::var& object, const std::string& entry)
{
    std::vector<Step> steps;
    for (const auto& item : list(object, field::steps, entry))
    {
        Step step{dataNumber(item, field::value, entry), text(item, field::label, entry)};
        if (!steps.empty() && step.value <= steps.back().value)
            refuse(entry, std::string("increasing values expected in ") + field::steps);
        steps.push_back(std::move(step));
    }
    return steps;
}

/// Scale of the JX-10 display (RQ-PRM-006, DEC-PRM-005).
DisplayScale readScale(const juce::var& object, const std::string& entry)
{
    const auto& display = required(object, field::display, entry);
    if (display.isString() && display.toString() == noteScale)
        return {true, 0, 0};
    const std::string scaleEntry = entry + ", " + field::display;
    const int from = number(display, field::from, scaleEntry, -maxDataValue, maxDataValue);
    return {false, from, number(display, field::to, scaleEntry, from + 1, maxDataValue)};
}

/// Starting value, which must be one that the parameter can have (RQ-MID-014, RQ-PRM-005, DEC-PRM-006).
int readInitial(const juce::var& object, const Parameter& parameter)
{
    const int initial = number(object, field::initial, parameter.id, parameter.minimum, parameter.maximum);
    if (!parameter.steps.empty() && std::ranges::find(parameter.steps, initial, &Step::value) == parameter.steps.end())
        refuse(parameter.id, std::string("one of the ") + field::steps + " expected in " + field::initial);
    return initial;
}

/// Help text, which a parameter without a control of its own does not have (RQ-PRM-007).
std::string readHelp(const juce::var& object, const std::string& entry)
{
    if (!object.hasProperty(field::help))
        return {};
    auto help = text(object, field::help, entry);
    if (juce::String::fromUTF8(help.c_str()).length() > longestHelp)
        refuse(entry, std::string("at most ") + std::to_string(longestHelp) + " characters expected in " + field::help);
    return help;
}

/// One parameter of the file (RQ-PRM-001, DEC-PRM-004).
Parameter readParameter(const juce::var& object, const std::string& position)
{
    Parameter parameter;
    parameter.id = text(object, field::id, position);
    const auto& entry = parameter.id;
    parameter.name = text(object, field::name, entry);
    parameter.caption = text(object, field::caption, entry);
    parameter.section = text(object, field::section, entry);
    parameter.help = readHelp(object, entry);
    parameter.level = level(object, entry);
    parameter.sysexNumber = dataNumber(object, field::sysex, entry);
    if (parameter.level == Level::tone)
        parameter.controlNumber = dataNumber(object, field::control, entry);
    const auto kind = text(object, field::kind, entry);
    if (kind == rangeKind)
    {
        parameter.maximum = dataNumber(object, field::max, entry);
        parameter.minimum = number(object, field::min, entry, 0, parameter.maximum - 1);
        parameter.scale = readScale(object, entry);
    }
    else if (kind == stepsKind)
    {
        parameter.steps = readSteps(object, entry);
        parameter.minimum = parameter.steps.front().value;
        parameter.maximum = parameter.steps.back().value;
    }
    else
        refuse(entry, std::string("unknown ") + field::kind + " " + kind);
    parameter.initial = readInitial(object, parameter);
    return parameter;
}

/// Name of a Tone or of a Patch, with its starting text (RQ-PRM-002, RQ-PRM-003, RQ-MID-014).
NameField readName(const juce::var& object, const std::string& position)
{
    NameField name;
    name.id = text(object, field::id, position);
    name.name = text(object, field::name, name.id);
    name.level = level(object, name.id);
    name.firstSysexNumber = dataNumber(object, field::sysex, name.id);
    name.length = number(object, field::length, name.id, 1, maxDataValue - name.firstSysexNumber + 1);
    const auto initial = name.completed(text(object, field::initial, name.id));
    if (!initial)
        refuse(name.id, std::string("name of the JX-10 expected in ") + field::initial);
    name.initial = *initial;
    return name;
}

/// Starting values of one level, which must leave no number without a value (RQ-MID-014, RQ-PRM-005, DEC-PRM-006).
class StartingSound
{
public:
    /// Notes the value of a number (RQ-MID-014).
    void add(int number, int value) { values.emplace(number, value); }

    /// All the values, in the order of their numbers; refuses a number without a value (RQ-PRM-005).
    [[nodiscard]] std::vector<int> complete(const char* levelName) const
    {
        std::vector<int> all;
        for (const auto& [number, value] : values)
        {
            if (static_cast<std::size_t>(number) != all.size())
                refuse(wholeFile, std::string("no ") + field::initial + " value for " + field::sysex + " "
                                      + std::to_string(all.size()) + " of the level " + levelName);
            all.push_back(value);
        }
        return all;
    }

private:
    std::map<int, int> values;
};

/// Finds what two entries share by mistake (RQ-PRM-005).
class Uniqueness
{
public:
    /// Notes an identifier; refuses the second entry that has it (RQ-PRM-005).
    void addId(const std::string& id)
    {
        if (!ids.emplace(id, id).second)
            refuse(id, std::string("repeated ") + field::id);
    }

    /// Notes a SysEx number; refuses the second entry that has it (RQ-PRM-005).
    void addSysex(const std::string& id, Level level, int number)
    {
        add(sysexNumbers, {level, number}, id, field::sysex, number);
    }

    /// Notes a control number; refuses the second entry that has it (RQ-PRM-005).
    void addControl(const std::string& id, int number)
    {
        add(controlNumbers, number, id, field::control, number);
    }

private:
    /// Common part of the numbers (RQ-PRM-005).
    template <typename Key>
    static void add(std::map<Key, std::string>& known, Key key, const std::string& id, const char* name, int number)
    {
        const auto [place, isNew] = known.emplace(std::move(key), id);
        if (!isNew)
            refuse(id, std::string(name) + " " + std::to_string(number) + " already used by " + place->second);
    }

    std::map<std::string, std::string> ids;
    std::map<std::pair<Level, int>, std::string> sysexNumbers;
    std::map<int, std::string> controlNumbers;
};

/// Name of a MIDI note as on the JX-10, where + is a sharp (RQ-PRM-006, FACT-VEC-067).
std::string noteText(int note)
{
    static constexpr std::array<const char*, notesPerOctave> names{"C", "C+", "D", "D+", "E", "F", "F+", "G", "G+", "A", "A+", "B"};
    return names[static_cast<std::size_t>(note % notesPerOctave)] + std::to_string(note / notesPerOctave + octaveOfNoteZero);
}

/// Number as on the JX-10: two digits, unless the scale reaches three (RQ-PRM-006, DEC-PRM-005).
std::string numberText(int shown, const DisplayScale& scale)
{
    const int size = std::abs(shown);
    std::string digits = std::to_string(size);
    if (scale.to <= highestTwoDigits && digits.size() < 2)
        digits.insert(0, "0");
    if (shown < 0)
        return "-" + digits;
    return scale.from < 0 && shown > 0 ? "+" + digits : digits;
}

} // namespace

// RQ-PRM-004: a value below the first position belongs to it.
std::size_t Parameter::stepAt(int rawValue) const noexcept
{
    const auto next = std::ranges::upper_bound(steps, rawValue, {}, &Step::value);
    return next == steps.begin() ? 0 : static_cast<std::size_t>(next - steps.begin()) - 1;
}

// RQ-TON-004, RQ-PAT-005, RQ-MID-014
std::optional<std::string> NameField::completed(std::string_view text) const
{
    const auto isKnown = [](char character) { return character >= firstCharacter && character <= lastCharacter; };
    if (text.size() > static_cast<std::size_t>(length) || !std::ranges::all_of(text, isKnown))
        return std::nullopt;
    std::string whole(text);
    whole.resize(static_cast<std::size_t>(length), firstCharacter);
    return whole;
}

// RQ-GUI-003, RQ-DAW-001, FACT-VEC-227: the raw values of the negative steps come after the others.
std::vector<int> Parameter::stepValuesInOrder() const
{
    constexpr char minusSign = '-';
    std::vector<int> values;
    for (const bool isNegative : {true, false})
        for (const auto& step : steps)
            if (step.label.starts_with(minusSign) == isNegative)
                values.push_back(step.value);
    return values;
}

// RQ-GUI-007, RQ-DAW-002
bool Parameter::isExtension() const noexcept
{
    return id.ends_with(extensionSuffix);
}

// RQ-PRM-006, DEC-PRM-005: each displayed value takes an equal share of the raw values.
std::string Parameter::displayText(int rawValue) const
{
    if (!steps.empty())
        return steps[stepAt(rawValue)].label;
    const int raw = std::clamp(rawValue, minimum, maximum);
    if (scale.isNote)
        return noteText(raw + lowestNote);
    const int shownCount = scale.to - scale.from + 1;
    const int rawCount = maximum - minimum + 1;
    return numberText(scale.from + (raw - minimum) * shownCount / rawCount, scale);
}

// RQ-PRM-001, RQ-PRM-005, RQ-MID-014: the whole file is refused at its first fault.
ParameterSet ParameterSet::fromJson(std::string_view json)
{
    juce::var root;
    const auto result = juce::JSON::parse(juce::String::fromUTF8(json.data(), static_cast<int>(json.size())), root);
    if (result.failed())
        refuse(wholeFile, "invalid JSON, " + result.getErrorMessage().toStdString());

    ParameterSet set;
    Uniqueness uniqueness;
    StartingSound tone;
    StartingSound patch;
    const auto soundOf = [&](Level level) -> StartingSound& { return level == Level::tone ? tone : patch; };
    set.romFamily = text(root, field::rom, wholeFile);
    for (const auto& item : list(root, field::names, wholeFile))
    {
        auto name = readName(item, "name " + std::to_string(set.names.size() + 1));
        uniqueness.addId(name.id);
        for (int i = 0; i < name.length; ++i)
        {
            uniqueness.addSysex(name.id, name.level, name.firstSysexNumber + i);
            soundOf(name.level).add(name.firstSysexNumber + i, name.initial[static_cast<std::size_t>(i)]);
        }
        set.names.push_back(std::move(name));
    }
    for (const auto& item : list(root, field::parameters, wholeFile))
    {
        auto parameter = readParameter(item, "parameter " + std::to_string(set.all.size() + 1));
        uniqueness.addId(parameter.id);
        uniqueness.addSysex(parameter.id, parameter.level, parameter.sysexNumber);
        if (parameter.controlNumber)
            uniqueness.addControl(parameter.id, *parameter.controlNumber);
        soundOf(parameter.level).add(parameter.sysexNumber, parameter.initial);
        set.all.push_back(std::move(parameter));
    }
    int position = 0;
    for (const auto& item : list(root, field::undescribed, wholeFile))
    {
        const auto entry = std::string(field::undescribed) + " " + std::to_string(++position);
        const auto byteLevel = level(item, entry);
        const int byteNumber = dataNumber(item, field::sysex, entry);
        uniqueness.addSysex(entry, byteLevel, byteNumber);
        soundOf(byteLevel).add(byteNumber, dataNumber(item, field::initial, entry));
    }
    for (const auto wanted : {Level::tone, Level::patch})
        if (std::ranges::find(set.names, wanted, &NameField::level) == set.names.end())
            refuse(wholeFile, std::string("a name is missing for ") + (wanted == Level::tone ? toneLevel : patchLevel));
    set.startingTone = tone.complete(toneLevel);
    set.startingPatch = patch.complete(patchLevel);
    return set;
}

// RQ-PRM-001, DEC-PRM-002
const ParameterSet& ParameterSet::vecoven3()
{
    static const ParameterSet set = fromJson(vecoven3Json());
    return set;
}

// RQ-PRM-001
const std::string& ParameterSet::rom() const noexcept
{
    return romFamily;
}

// RQ-PRM-001
const std::vector<Parameter>& ParameterSet::parameters() const noexcept
{
    return all;
}

// RQ-PRM-002, RQ-PRM-003: the reading makes sure that each level has a name.
const NameField& ParameterSet::nameField(Level level) const
{
    return *std::ranges::find(names, level, &NameField::level);
}

// RQ-MID-014, DEC-PRM-006
const std::vector<int>& ParameterSet::startingValues(Level level) const noexcept
{
    return level == Level::tone ? startingTone : startingPatch;
}

// RQ-PRM-001, DEC-PRM-003
const Parameter* ParameterSet::find(std::string_view id) const noexcept
{
    const auto found = std::ranges::find(all, id, &Parameter::id);
    return found == all.end() ? nullptr : &*found;
}

// RQ-GUI-007, RQ-DAW-002
const Parameter* ParameterSet::extensionOf(const Parameter& parameter) const noexcept
{
    const auto found = std::ranges::find_if(all, [&parameter](const Parameter& other)
                                            { return other.isExtension() && other.level == parameter.level
                                                     && other.id.size() == parameter.id.size() + extensionSuffix.size()
                                                     && other.id.starts_with(parameter.id); });
    return found == all.end() ? nullptr : &*found;
}

// RQ-PRM-002, RQ-PRM-003
const Parameter* ParameterSet::findBySysex(Level level, int number) const noexcept
{
    const auto found = std::ranges::find_if(all, [=](const Parameter& entry) {
        return entry.level == level && entry.sysexNumber == number;
    });
    return found == all.end() ? nullptr : &*found;
}

// RQ-PRM-002, RQ-MID-015, RQ-STA-021
const Parameter* ParameterSet::findByControl(int number) const noexcept
{
    const auto found = std::ranges::find(all, std::optional(number), &Parameter::controlNumber);
    return found == all.end() ? nullptr : &*found;
}

} // namespace superjx::jx10
