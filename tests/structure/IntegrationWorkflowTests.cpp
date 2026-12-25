// SPDX-License-Identifier: AGPL-3.0-or-later
// The workflow of the continuous integration, read as plain text (FTR-CIN-001, ADR-CIN-001).
#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <regex>
#include <string>
#include <vector>

namespace
{

/// Lines of the workflow without their comments, so that a comment satisfies no check (RQ-CIN-001, DEC-CIN-001).
std::vector<std::string> workflowLines()
{
    std::ifstream stream(std::filesystem::path(SUPERJX_ROOT_DIR) / ".github/workflows/ci.yml");
    std::vector<std::string> lines;
    const std::regex comment{R"((^|\s)#.*$)"};
    const std::regex trailingSpace{R"(\s+$)"};
    // The end of line of Windows first, which `.` does not match
    for (std::string line; std::getline(stream, line);)
    {
        line = std::regex_replace(line, trailingSpace, "");
        lines.push_back(std::regex_replace(std::regex_replace(line, comment, ""), trailingSpace, ""));
    }
    return lines;
}

/// Number of lines of the workflow in which the expression is found (RQ-CIN-001).
int linesWith(const std::string& expression)
{
    const std::regex searched{expression};
    int count = 0;
    for (const auto& line : workflowLines())
        count += std::regex_search(line, searched) ? 1 : 0;
    return count;
}

/// Index of the first line in which the expression is found, or -1 (RQ-CIN-002, DEC-CIN-005).
int firstLineWith(const std::string& expression)
{
    const std::regex searched{expression};
    const auto lines = workflowLines();
    for (std::size_t index = 0; index < lines.size(); ++index)
        if (std::regex_search(lines[index], searched))
            return static_cast<int>(index);
    return -1;
}

/// Patterns of the list `paths-ignore`, as regular expressions on a path of the project (RQ-CIN-001, DEC-CIN-003).
std::vector<std::regex> ignoredPaths()
{
    std::vector<std::regex> patterns;
    bool inList = false;
    const std::regex item{R"(^\s+-\s+['"]?([^'"]+)['"]?$)"};
    for (const auto& line : workflowLines())
    {
        std::smatch found;
        if (line.ends_with("paths-ignore:"))
            inList = true;
        else if (inList && std::regex_match(line, found, item))
        {
            // `**` crosses folders, `*` does not; the dot is the only other special character of the list
            auto pattern = std::regex_replace(found[1].str(), std::regex{R"(\.)"}, R"(\.)");
            pattern = std::regex_replace(pattern, std::regex{R"(\*\*)"}, ".+");
            pattern = std::regex_replace(pattern, std::regex{R"(\*(?!\*))"}, "[^/]*");
            patterns.emplace_back(pattern);
        }
        else if (!line.empty())
            inList = false;
    }
    return patterns;
}

/// True when a change of this file alone starts no check (RQ-CIN-001, DEC-CIN-003).
bool isIgnored(const std::vector<std::regex>& patterns, const std::string& path)
{
    for (const auto& pattern : patterns)
        if (std::regex_match(path, pattern))
            return true;
    return false;
}

} // namespace

SCENARIO("A push to a branch starts one check on Windows", "[RQ-CIN-001][DEC-CIN-001][DEC-CIN-002]")
{
    GIVEN("the workflow")
    {
        THEN("pushes to all the branches start it, dev and main like the others, and pull requests do not")
        {
            CHECK(linesWith(R"(^  push:$)") == 1);
            CHECK(linesWith(R"(^    branches: \['\*\*'\]$)") == 1);
            CHECK(linesWith("pull_request|refs/heads|schedule:") == 0);
        }
        THEN("its single job runs on Windows unless another system is asked by hand")
        {
            CHECK(linesWith("runs-on:") == 1);
            CHECK(linesWith(R"(runs-on: \$\{\{ inputs\.system \|\| 'windows-2022' \}\}$)") == 1);
            CHECK(linesWith("matrix") == 0);
        }
    }
}

SCENARIO("Linux and macOS are checked by hand only, one system at a time", "[RQ-CIN-002][DEC-CIN-004]")
{
    GIVEN("the workflow")
    {
        THEN("a request by hand must choose one of the three named images")
        {
            CHECK(linesWith(R"(^  workflow_dispatch:$)") == 1);
            CHECK(linesWith(R"(^      system:$)") == 1);
            CHECK(linesWith(R"(required: true$)") == 1);
            CHECK(linesWith(R"(type: choice$)") == 1);
            CHECK(linesWith(R"(^\s+- (windows-2022|ubuntu-24\.04|macos-26)$)") == 3);
            CHECK(linesWith(R"(-latest)") == 0);
        }
    }
}

SCENARIO("Each system builds and tests the plugin, after the lower layers on Linux", "[RQ-CIN-001][RQ-CIN-002][DEC-CIN-005]")
{
    GIVEN("the workflow")
    {
        THEN("it configures, builds and tests the plugin preset")
        {
            CHECK(linesWith(R"(cmake --preset plugin$)") == 1);
            CHECK(linesWith(R"(cmake --build --preset plugin$)") == 1);
            CHECK(linesWith(R"(ctest --preset plugin\b)") == 1);
        }
        THEN("on Linux only, the core preset comes before the packages, and the tests have a virtual screen")
        {
            CHECK(linesWith(R"(if: runner\.os == 'Linux'$)") == 4);
            CHECK(linesWith(R"(\bif:)") == 4);
            const auto packages = firstLineWith("apt-get install");
            for (const auto* command : {R"(cmake --preset core$)", R"(cmake --build --preset core$)", R"(ctest --preset core\b)"})
            {
                INFO(command);
                CHECK(firstLineWith(command) >= 0);
                CHECK(firstLineWith(command) < packages);
            }
            CHECK(linesWith(R"(\blibxi-dev\b)") == 1);
            CHECK(linesWith("xvfb-run") == 1);
        }
    }
}

SCENARIO("A newer push cancels the check of its branch", "[RQ-CIN-002][RQ-CIN-003][DEC-CIN-002]")
{
    GIVEN("the workflow")
    {
        THEN("one group per event, branch and system cancels the check in progress")
        {
            CHECK(linesWith(R"(^  group: .*github\.event_name.*github\.ref.*inputs\.system)") == 1);
            CHECK(linesWith(R"(^  cancel-in-progress: true$)") == 1);
        }
    }
}

SCENARIO("A test that did not run is refused", "[RQ-CIN-004][DEC-CIN-006]")
{
    GIVEN("the workflow")
    {
        THEN("each test step writes the report of CTest, whose counts of skipped and disabled tests are searched")
        {
            CHECK(linesWith("--output-junit") == 2);
            CHECK(linesWith(R"(grep .*skipped\|disabled.*build/(core|plugin)/test-report\.xml)") == 2);
        }
    }
}

SCENARIO("The price of a check is bounded", "[RQ-CIN-006][DEC-CIN-007]")
{
    GIVEN("the workflow")
    {
        THEN("its job stops after 40 minutes")
        {
            CHECK(linesWith(R"(timeout-minutes: 40$)") == 1);
        }
    }
}

SCENARIO("The check can only read the source code", "[RQ-CIN-007][DEC-CIN-009]")
{
    GIVEN("the workflow")
    {
        THEN("its token reads the contents only, and no secret is used")
        {
            CHECK(linesWith(R"(^permissions:$)") == 1);
            CHECK(linesWith(R"(^  contents: read$)") == 1);
            CHECK(linesWith(R"(:\s*write\b|write-all|secrets\.)") == 0);
        }
        THEN("every action is given by the hash of a commit")
        {
            CHECK(linesWith(R"(uses:)") > 0);
            CHECK(linesWith(R"(uses:)") == linesWith(R"(uses: \S+@[0-9a-f]{40}$)"));
        }
    }
}

SCENARIO("Only files without effect start no check", "[RQ-CIN-001][DEC-CIN-003]")
{
    GIVEN("the ignored paths of the workflow")
    {
        const auto patterns = ignoredPaths();
        const std::filesystem::path root{SUPERJX_ROOT_DIR};

        THEN("none covers a file read by the build or by the tests")
        {
            REQUIRE_FALSE(patterns.empty());
            std::vector<std::string> ignored;
            for (const auto* name : {".github/workflows", "CMakeLists.txt", "CMakePresets.json", "DEPENDENCIES.md",
                                     "agnos-process/0.facts", "agnos-process/1.requirements", "cmake", "data", "src",
                                     "tests", "third_party", "tools"})
            {
                INFO(name);
                REQUIRE(std::filesystem::exists(root / name));
                std::vector<std::filesystem::path> files{root / name};
                if (std::filesystem::is_directory(root / name))
                    for (const auto& entry : std::filesystem::recursive_directory_iterator(root / name))
                        files.push_back(entry.path());
                for (const auto& file : files)
                    if (const auto path = file.lexically_relative(root).generic_string(); isIgnored(patterns, path))
                        ignored.push_back(path);
            }
            CHECK(ignored == std::vector<std::string>{});
        }
        THEN("documentation, decisions and plans are ignored")
        {
            for (const auto* path : {"README.md", "CODE_OF_CONDUCT.md", "SECURITY.md", "SUPPORT.md", "docs/mockup/index.html",
                                     "agnos-process/AGNOS-GETTING-STARTED.md",
                                     "agnos-process/2.architecture/ADR-CIN-001-continuous-integration-workflow.md",
                                     "agnos-process/3.plan/PLAN-CIN-001-continuous-integration.md"})
            {
                INFO(path);
                CHECK(isIgnored(patterns, path));
            }
        }
    }
}
