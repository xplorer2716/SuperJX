// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace superjx::tests
{

/// Whole text of a file (RQ-BLD-003).
inline std::string textOf(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(stream), {}};
}

/// Lines from a heading to another one, so that the tables of other sections are not read (RQ-BLD-003).
inline std::string between(const std::string& text, const std::string& first, const std::string& last)
{
    const auto start = text.find("\n" + first);
    const auto end = text.find("\n" + last);
    REQUIRE(start != std::string::npos);
    REQUIRE(end != std::string::npos);
    return text.substr(start, end - start);
}

} // namespace superjx::tests
