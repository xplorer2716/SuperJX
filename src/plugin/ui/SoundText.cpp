// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/SoundText.hpp"

#include "plugin/ui/DisplayLayout.hpp"
#include "plugin/ui/SegmentShapes.hpp"

#include <algorithm>

namespace superjx::plugin::ui
{

namespace
{

using editor::Target;

constexpr char space = ' ';
constexpr auto unknownNumber = "--";
constexpr char firstBank = 'A';
constexpr int patchesInBank = 8;

} // namespace

// RQ-GUI-008, RQ-TON-004, RQ-PAT-005
std::string nameOf(const editor::EditorSession& session, const jx10::ParameterSet& descriptions, Target target)
{
    const auto& field = descriptions.nameField(editor::levelOf(target));
    std::string name;
    for (int index = 0; index < field.length; ++index)
    {
        const int character = session.value({target, field.firstSysexNumber + index}).value_or(firstCharacter);
        name += character >= firstCharacter && character <= lastCharacter ? static_cast<char>(character) : space;
    }
    return name;
}

// RQ-SYC-001, FACT-VEC-027, FACT-HWT-203
std::string numberText(Target target, std::optional<int> number)
{
    const bool isPatch = target == Target::patch;
    if (!number || *number < 0 || *number > (isPatch ? editor::highestPatchNumber : editor::highestToneNumber))
        return unknownNumber;
    if (!isPatch)
        return std::to_string(*number + 1);
    return static_cast<char>(firstBank + *number / patchesInBank) + std::to_string(*number % patchesInBank + 1);
}

// RQ-GUI-013, RQ-MID-004
bool isNameAvailable(const editor::EditorSession& session, const jx10::ParameterSet& descriptions, Target target)
{
    return !session.unavailability({target, descriptions.nameField(editor::levelOf(target)).firstSysexNumber}).has_value();
}

// RQ-GUI-011: one message or gesture changes one value, a few of them or the name alone; only a whole sound holds more values than the
// name. The values edited since then are not in it, so that their exact count cannot be expected.
bool isWholeSound(const editor::SoundChange& change, const jx10::ParameterSet& descriptions)
{
    return change.numbers.size() > static_cast<std::size_t>(descriptions.nameField(editor::levelOf(change.target)).length);
}

// RQ-GUI-009, RQ-TON-003
std::string_view labelOf(Target target, bool isLinked)
{
    if (target == Target::patch)
        return "P";
    if (isLinked)
        return "A+B";
    return target == Target::toneA ? "A" : "B";
}

// RQ-GUI-009, FACT-VEC-095: in capitals, as the JX-10 writes its parameters. The longest texts of the description leave a space
// before the value, which a test checks.
std::string editedLine(std::string_view target, std::string_view name, std::string_view value)
{
    const auto columns = static_cast<std::size_t>(measuresOf(DisplayKind::main).columns);
    std::string line = std::string{target} + space + std::string{name};
    line.resize(std::max(line.size() + 1, columns - std::min(columns, value.size())), space);
    line += value;
    std::ranges::transform(line, line.begin(), capitalOf);
    return line;
}

} // namespace superjx::plugin::ui
