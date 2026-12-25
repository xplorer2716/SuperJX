// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace superjx::plugin::ui
{

/// Name being typed: its characters and the place of the cursor, which is that of the next character.
class NameEntry
{
public:
    /// Starts from a name, whose final spaces are left out, with the cursor at its end.
    NameEntry(std::string_view name, std::size_t greatestLength);

    [[nodiscard]] const std::string& text() const noexcept;
    [[nodiscard]] std::size_t cursor() const noexcept;

    /// Inserts a character at the cursor, a lower case letter as its capital; nothing changes if the name is full or if the
    /// JX-10 does not have it.
    void type(char32_t character);

    void eraseBefore();
    void eraseAfter();
    void moveLeft();
    void moveRight();
    void moveToStart();
    void moveToEnd();

private:
    std::string characters;
    std::size_t capacity;
    std::size_t place;
};

} // namespace superjx::plugin::ui
