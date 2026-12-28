// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Dependencies.hpp"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <regex>

using namespace superjx::tests;

namespace
{

/// Whole text of a file of the project (RQ-BLD-006).
std::string projectText(const char* name)
{
    std::ifstream stream(std::filesystem::path(SUPERJX_ROOT_DIR) / name, std::ios::binary);
    return {std::istreambuf_iterator<char>(stream), {}};
}

// RQ-BLD-006, DEC-DSN-009: name of the typeface in the build file and in the list.
constexpr auto typeface = "Arimo";

} // namespace

SCENARIO("Names and versions are read in both files", "[RQ-BLD-006]")
{
    GIVEN("a CMake text with two downloads")
    {
        THEN("both are found, and a leading v is left out")
        {
            const std::map<std::string, std::string> expected{{"JUCE", "9.0.7"}, {"Catch2", "3.16.1"}};
            CHECK(downloadedDependencies("FetchContent_Declare(JUCE\n    GIT_REPOSITORY https://a\n    GIT_TAG 9.0.7)\n"
                                         "FetchContent_Declare(Catch2\n    GIT_REPOSITORY https://b\n    GIT_TAG v3.16.1\n    SYSTEM)\n")
                  == expected);
        }
        THEN("a tag held by a variable is found too")
        {
            const std::map<std::string, std::string> expected{{"Catch2", "3.16.1"}};
            CHECK(downloadedDependencies("set(CATCH2_TAG v3.16.1)\nFetchContent_Declare(Catch2\n    GIT_TAG ${CATCH2_TAG}\n    SYSTEM)\n")
                  == expected);
        }
    }
    GIVEN("a Markdown table")
    {
        THEN("its first two columns are read, without the header")
        {
            const std::map<std::string, std::string> expected{{"JUCE", "9.0.7"}};
            CHECK(listedDependencies("Text | with a bar\n\n| Name | Version | Licence |\n|---|---|---|\n| JUCE | 9.0.7 | AGPL |\n")
                  == expected);
        }
        THEN("its licences are read, without what follows them in brackets")
        {
            const std::map<std::string, std::string> expected{{"JUCE", "AGPL"}, {"zlib", "Zlib"}};
            CHECK(listedLicences("| Name | Version | Licence | Use |\n|---|---|---|---|\n| JUCE | 9.0.7 | AGPL (or other) | All |\n"
                                 "| zlib | 1 | Zlib |\n")
                  == expected);
        }
    }
}

SCENARIO("Each downloaded dependency is listed with the same version", "[RQ-BLD-006][DEC-BLD-001]")
{
    GIVEN("the build file and DEPENDENCIES.md")
    {
        const auto downloaded = downloadedDependencies(projectText("CMakeLists.txt"));
        const auto listed = listedDependencies(projectText("DEPENDENCIES.md"));

        THEN("the build file has at least one dependency, and the list holds them all")
        {
            CHECK_FALSE(downloaded.empty());
            for (const auto& [name, version] : downloaded)
            {
                INFO(name);
                REQUIRE(listed.contains(name));
                CHECK(listed.at(name) == version);
            }
        }
    }
}

SCENARIO("A revision of files kept in the repository is read in the build file", "[RQ-BLD-006]")
{
    GIVEN("a CMake text with a revision")
    {
        THEN("it is found with its name")
        {
            const std::map<std::string, std::string> expected{{"Arimo", "0a1b"}};
            CHECK(vendoredDependencies("set(SUPERJX_Arimo_REVISION 0a1b)\nset(SUPERJX_Arimo_FOLDER third_party/arimo)\n") == expected);
        }
    }
}

SCENARIO("The typeface is listed with its revision and its licence, whose text is kept", "[RQ-BLD-006][DEC-DSN-009]")
{
    GIVEN("the build file, DEPENDENCIES.md and the licence file")
    {
        const auto vendored = vendoredDependencies(projectText("CMakeLists.txt"));
        const auto list = projectText("DEPENDENCIES.md");
        const auto listed = listedDependencies(list);

        THEN("each is listed with the same revision")
        {
            REQUIRE(vendored.contains(typeface));
            for (const auto& [name, revision] : vendored)
            {
                INFO(name);
                REQUIRE(listed.contains(name));
                CHECK(listed.at(name) == revision);
            }
        }
        THEN("Arimo is distributed under the SIL Open Font License, whose text is in the repository")
        {
            const auto distributed = list.substr(0, list.find("## Used for the tests only"));
            CHECK(std::regex_search(distributed, std::regex{R"(\|\s*Arimo\s*\|[^|]*\|\s*OFL-1\.1\s*\|)"}));
            CHECK(projectText("third_party/arimo/OFL.txt").find("SIL OPEN FONT LICENSE Version 1.1") != std::string::npos);
        }
    }
}
