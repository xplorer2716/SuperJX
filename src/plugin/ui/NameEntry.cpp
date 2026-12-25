// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/NameEntry.hpp"

#include "plugin/ui/SegmentShapes.hpp"

namespace superjx::plugin::ui
{

namespace
{

/// Name without its final spaces, which only complete it (RQ-TON-004, RQ-PAT-005).
std::string_view withoutFinalSpaces(std::string_view name)
{
    return name.substr(0, name.find_last_not_of(' ') + 1);
}

} // namespace

// RQ-GUI-011, DEC-GUI-006
NameEntry::NameEntry(std::string_view name, std::size_t greatestLength)
    : characters(withoutFinalSpaces(name)), capacity(greatestLength), place(characters.size())
{
}

// RQ-GUI-011
const std::string& NameEntry::text() const noexcept
{
    return characters;
}

// RQ-GUI-011
std::size_t NameEntry::cursor() const noexcept
{
    return place;
}

// RQ-GUI-011, RQ-TON-004, RQ-PAT-005, FACT-VEC-119
void NameEntry::type(char32_t character)
{
    if (characters.size() >= capacity || character < static_cast<char32_t>(firstCharacter)
        || character > static_cast<char32_t>(lastCharacter))
        return;
    characters.insert(place, 1, capitalOf(static_cast<char>(character)));
    ++place;
}

// RQ-GUI-011
void NameEntry::eraseBefore()
{
    if (place > 0)
        characters.erase(--place, 1);
}

// RQ-GUI-011
void NameEntry::eraseAfter()
{
    if (place < characters.size())
        characters.erase(place, 1);
}

// RQ-GUI-011
void NameEntry::moveLeft()
{
    if (place > 0)
        --place;
}

// RQ-GUI-011
void NameEntry::moveRight()
{
    if (place < characters.size())
        ++place;
}

// RQ-GUI-011
void NameEntry::moveToStart()
{
    place = 0;
}

// RQ-GUI-011
void NameEntry::moveToEnd()
{
    place = characters.size();
}

} // namespace superjx::plugin::ui
