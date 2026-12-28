// SPDX-License-Identifier: AGPL-3.0-or-later
// The version comes from the commit: no file of the build holds one (RQ-BLD-009, DEC-BLD-008).
#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <regex>
#include <string>

namespace
{

/// Text of a file of the project (RQ-BLD-009).
std::string projectFile(const std::string& name)
{
    std::ifstream stream(std::filesystem::path(SUPERJX_ROOT_DIR) / name, std::ios::binary);
    return {std::istreambuf_iterator<char>(stream), {}};
}

} // namespace

SCENARIO("No file of the build holds a product version", "[RQ-BLD-009][DEC-BLD-008]")
{
    GIVEN("the main build file")
    {
        const auto text = projectFile("CMakeLists.txt");

        THEN("the version of the project is a variable, 0.0.0.0-local unless the build is given one")
        {
            // Outside of CHECK: Visual Studio 2022 misreads there a raw string that holds quotes
            const std::regex numeric{R"re(set\(SUPERJX_VERSION_NUMERIC "0\.0\.0\.0" CACHE STRING)re"};
            const std::regex full{R"re(set\(SUPERJX_VERSION_FULL "0\.0\.0\.0-local" CACHE STRING)re"};
            CHECK(std::regex_search(text, std::regex{R"(project\(SuperJX VERSION \$\{SUPERJX_VERSION_NUMERIC\})"}));
            CHECK(std::regex_search(text, numeric));
            CHECK(std::regex_search(text, full));
        }
    }
    GIVEN("the files that receive the version")
    {
        THEN("none holds a number of version, written by hand")
        {
            for (const auto* name : {"src/plugin/CMakeLists.txt", "src/plugin/Version.cpp.in", "src/plugin/Version.rc.in",
                                     "src/plugin/StandaloneApp.cpp"})
            {
                INFO(name);
                const auto text = projectFile(name);
                CHECK_FALSE(text.empty());
                CHECK_FALSE(std::regex_search(text, std::regex{R"(\d+\.\d+\.\d+)"}));
            }
        }
    }
}
