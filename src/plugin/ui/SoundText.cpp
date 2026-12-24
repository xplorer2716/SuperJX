// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/SoundText.hpp"

#include "plugin/ui/DisplayLayout.hpp"

#include <algorithm>

namespace superjx::plugin::ui
{

namespace
{

using editor::Target;

constexpr char space = ' ';
constexpr int firstCharacter = 0x20;
constexpr int lastCharacter = 0x7E;

/// Capital of an ASCII letter, as the JX-10 writes its parameters (RQ-GUI-009, FACT-VEC-095).
char capital(char character)
{
    constexpr char toCapital = 'A' - 'a';
    return character >= 'a' && character <= 'z' ? static_cast<char>(character + toCapital) : character;
}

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

// RQ-GUI-013, RQ-MID-004
bool isNameAvailable(const editor::EditorSession& session, const jx10::ParameterSet& descriptions, Target target)
{
    return !session.unavailability({target, descriptions.nameField(editor::levelOf(target)).firstSysexNumber}).has_value();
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

// RQ-GUI-009: the longest texts of the description leave a space before the value, which a test checks.
std::string editedLine(std::string_view target, std::string_view name, std::string_view value)
{
    const auto columns = static_cast<std::size_t>(measuresOf(DisplayKind::main).columns);
    std::string line = std::string{target} + space + std::string{name};
    line.resize(std::max(line.size() + 1, columns - std::min(columns, value.size())), space);
    line += value;
    std::ranges::transform(line, line.begin(), capital);
    return line;
}

} // namespace superjx::plugin::ui
