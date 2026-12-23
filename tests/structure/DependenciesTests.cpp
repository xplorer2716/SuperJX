// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Dependencies.hpp"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <iterator>

using namespace superjx::tests;

namespace
{

/// Whole text of a file of the project (RQ-BLD-006).
std::string projectText(const char* name)
{
    std::ifstream stream(std::filesystem::path(SUPERJX_ROOT_DIR) / name, std::ios::binary);
    return {std::istreambuf_iterator<char>(stream), {}};
}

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
    }
    GIVEN("a Markdown table")
    {
        THEN("its first two columns are read, without the header")
        {
            const std::map<std::string, std::string> expected{{"JUCE", "9.0.7"}};
            CHECK(listedDependencies("Text | with a bar\n\n| Name | Version | Licence |\n|---|---|---|\n| JUCE | 9.0.7 | AGPL |\n")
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
