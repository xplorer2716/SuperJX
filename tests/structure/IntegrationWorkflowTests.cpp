// SPDX-License-Identifier: AGPL-3.0-or-later
// The workflows and the local actions of the continuous integration, read as plain text (FTR-CIN-001, ADR-CIN-002).
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <string>
#include <vector>

namespace
{

using Names = std::set<std::string>;

const std::filesystem::path root{SUPERJX_ROOT_DIR};
const auto workflowFolder = root / ".github/workflows";

/// Workflows that the script writes, by stream (RQ-CIN-001, RQ-CIN-008, RQ-CIN-009, DEC-CIN-010).
const Names canary{"linux-x64-debug-canary",   "linux-x64-release-canary", "macos-arm64-debug-canary",
                   "macos-arm64-release-canary", "windows-x64-debug-canary", "windows-x64-release-canary"};
const Names preprod{"linux-x64-debug-preprod",   "linux-x64-release-preprod", "macos-arm64-debug-preprod",
                    "macos-arm64-release-preprod", "windows-x64-debug-preprod", "windows-x64-release-preprod"};
const Names prod{"linux-x64-release-prod", "macos-arm64-release-prod", "windows-x64-release-prod"};
/// Workflows written by hand, started by hand (RQ-CIN-002, RQ-CIN-009, DEC-CIN-012).
constexpr auto cut = "cut-deployment";
constexpr auto lowerLayers = "linux-headless-release";

/// Names of several sets together (DEC-CIN-010).
Names allOf(std::initializer_list<Names> sets)
{
    Names all;
    for (const auto& each : sets)
        all.insert(each.begin(), each.end());
    return all;
}

/// Lines of a file without their comments, so that a comment satisfies no check (RQ-CIN-001, DEC-CIN-010).
std::vector<std::string> linesOf(const std::filesystem::path& file)
{
    std::ifstream stream(file);
    std::vector<std::string> lines;
    static const std::regex comment{R"((^|\s)#.*$)"};
    static const std::regex trailingSpace{R"(\s+$)"};
    // The end of line of Windows first, which `.` does not match
    for (std::string line; std::getline(stream, line);)
    {
        line = std::regex_replace(line, trailingSpace, "");
        lines.push_back(std::regex_replace(std::regex_replace(line, comment, ""), trailingSpace, ""));
    }
    return lines;
}

/// File of a workflow (DEC-CIN-010).
std::filesystem::path workflow(const std::string& name)
{
    return workflowFolder / (name + ".yml");
}

/// File of a local action (DEC-CIN-011).
std::filesystem::path action(const std::string& name)
{
    return root / ".github/actions" / name / "action.yml";
}

/// Number of lines of a file in which the expression is found (RQ-CIN-001).
int linesWith(const std::filesystem::path& file, const std::string& expression)
{
    const std::regex searched{expression};
    const auto lines = linesOf(file);
    return static_cast<int>(
        std::ranges::count_if(lines, [&searched](const std::string& line) { return std::regex_search(line, searched); }));
}

/// Index of the first line in which the expression is found, or -1 (RQ-CIN-009).
int firstLineWith(const std::filesystem::path& file, const std::string& expression)
{
    const std::regex searched{expression};
    const auto lines = linesOf(file);
    const auto found = std::ranges::find_if(
        lines, [&searched](const std::string& line) { return std::regex_search(line, searched); });
    return found == lines.end() ? -1 : static_cast<int>(found - lines.begin());
}

/// Patterns of a list `paths-ignore` of a workflow, all of them if it has two, as regular expressions on a path of the project
/// (RQ-CIN-001, DEC-CIN-003).
std::vector<std::regex> ignoredPaths(const std::string& name)
{
    std::vector<std::regex> patterns;
    bool inList = false;
    const std::regex item{R"(^\s+-\s+['"]?([^'"]+)['"]?$)"};
    for (const auto& line : linesOf(workflow(name)))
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

/// Files that a workflow ignores, as written: the other lists of a workflow hold a space (RQ-CIN-001, DEC-CIN-003).
Names ignoredFiles(const std::string& name)
{
    static const std::regex entry{R"(^      - \S+$)"};
    Names files;
    for (const auto& line : linesOf(workflow(name)))
        if (std::regex_search(line, entry))
            files.insert(line);
    return files;
}

} // namespace

SCENARIO("Each workflow builds one system in one configuration", "[RQ-CIN-001][RQ-CIN-008][RQ-CIN-009][DEC-CIN-010]")
{
    GIVEN("the folder of the workflows")
    {
        THEN("it has the 15 written by the script and the two started by hand, and nothing else")
        {
            Names found;
            for (const auto& entry : std::filesystem::directory_iterator(workflowFolder))
                found.insert(entry.path().stem().string());
            CHECK(found == allOf({canary, preprod, prod, {cut, lowerLayers}}));
        }
        THEN("the name of each file is that of its workflow and of its job")
        {
            for (const auto& name : allOf({canary, preprod, prod, {cut, lowerLayers}}))
            {
                INFO(name);
                CHECK(linesWith(workflow(name), "^name: " + name + "$") == 1);
                CHECK(linesWith(workflow(name), "^  " + name + ":$") == 1);
                CHECK(linesWith(workflow(name), "runs-on:") == 1);
            }
        }
        THEN("each runs on the named image of its system")
        {
            for (const auto& name : allOf({canary, preprod, prod}))
            {
                INFO(name);
                const std::string image = name.starts_with("windows") ? "windows-2022"
                                          : name.starts_with("macos") ? "macos-26"
                                                                      : "ubuntu-22\\.04";
                CHECK(linesWith(workflow(name), "runs-on: " + image + "$") == 1);
                const std::string configuration = name.find("-debug-") != std::string::npos ? "Debug" : "Release";
                CHECK(linesWith(workflow(name), "^          configuration: " + configuration + "$") == 1);
            }
            for (const auto* name : {cut, lowerLayers})
                CHECK(linesWith(workflow(name), "-latest") == 0);
        }
    }
}

SCENARIO("Each stream is started by its own event", "[RQ-CIN-001][RQ-CIN-008][RQ-CIN-009][DEC-CIN-017]")
{
    GIVEN("the workflows of each stream")
    {
        THEN("a push to a branch other than dev and main starts the canary")
        {
            for (const auto& name : canary)
            {
                INFO(name);
                CHECK(linesWith(workflow(name), R"(^    branches-ignore: \[dev, main\]$)") == 1);
                CHECK(linesWith(workflow(name), "pull_request|tags:|workflow_dispatch|schedule") == 0);
            }
        }
        THEN("a push or a pull request to dev starts the preprod")
        {
            for (const auto& name : preprod)
            {
                INFO(name);
                CHECK(linesWith(workflow(name), "^  push:$") == 1);
                CHECK(linesWith(workflow(name), "^  pull_request:$") == 1);
                CHECK(linesWith(workflow(name), R"(^    branches: \[dev\]$)") == 2);
            }
        }
        THEN("a tag alone starts the prod, which checks it before it builds")
        {
            for (const auto& name : prod)
            {
                INFO(name);
                CHECK(linesWith(workflow(name), "^    tags:$") == 1);
                CHECK(linesWith(workflow(name), "branches|pull_request|workflow_dispatch") == 0);
                const auto check = firstLineWith(workflow(name), R"(if \[ "\$TAG" != "\$VERSION" \])");
                CHECK(check >= 0);
                CHECK(check < firstLineWith(workflow(name), "actions/build-app"));
            }
        }
        THEN("the owner alone starts the two others")
        {
            for (const auto* name : {cut, lowerLayers})
            {
                INFO(name);
                CHECK(linesWith(workflow(name), "^  workflow_dispatch:$") == 1);
                CHECK(linesWith(workflow(name), "push:|pull_request|schedule") == 0);
            }
        }
    }
}

SCENARIO("A newer push cancels a check but no publication", "[RQ-CIN-003][DEC-CIN-017]")
{
    GIVEN("the workflows")
    {
        THEN("those of a branch have one group, whose earlier check is cancelled")
        {
            for (const auto& name : canary)
            {
                INFO(name);
                CHECK(linesWith(workflow(name), R"(^  group: \$\{\{ github\.workflow \}\}-\$\{\{ github\.ref \}\}$)") == 1);
                CHECK(linesWith(workflow(name), "^  cancel-in-progress: true$") == 1);
            }
        }
        THEN("those of dev have one group for each commit, and cancel pull requests only")
        {
            for (const auto& name : preprod)
            {
                INFO(name);
                CHECK(linesWith(workflow(name),
                                R"(^  group: .*github\.event_name == 'push' && github\.sha \|\| github\.ref \}\}$)") == 1);
                CHECK(linesWith(workflow(name),
                                R"(^  cancel-in-progress: \$\{\{ github\.event_name == 'pull_request' \}\}$)") == 1);
            }
        }
        THEN("a release is never cancelled")
        {
            for (const auto& name : prod)
                CHECK(linesWith(workflow(name), "concurrency|cancel") == 0);
        }
    }
}

SCENARIO("Every system builds and tests the plugin and the program", "[RQ-CIN-001][RQ-CIN-005][DEC-CIN-011]")
{
    GIVEN("the action that builds, called by each workflow")
    {
        const auto build = action("build-app");
        THEN("it configures, builds and tests the plugin preset, with a limit of compilations")
        {
            CHECK(linesWith(build, R"(cmake --preset plugin\b)") == 1);
            CHECK(linesWith(build, R"(cmake --build --preset plugin .*--parallel 3$)") == 1);
            CHECK(linesWith(build, R"(ctest --preset plugin\b)") == 1);
            CHECK(linesWith(build, "xvfb-run") == 1);
        }
        THEN("the version of the commit is given to the build")
        {
            CHECK(linesWith(build, "SUPERJX_VERSION_NUMERIC=") == 1);
            CHECK(linesWith(build, "SUPERJX_VERSION_FULL=") == 1);
            CHECK(linesWith(build, "SUPERJX_VERSION_TIMESTAMP=") == 1);
        }
        THEN("each workflow calls it once, then makes one archive")
        {
            for (const auto& name : allOf({canary, preprod, prod}))
            {
                INFO(name);
                const auto called = firstLineWith(workflow(name), R"(uses: \./\.github/actions/build-app$)");
                CHECK(called >= 0);
                CHECK(called < firstLineWith(workflow(name), R"(uses: \./\.github/actions/package-deployment$)"));
            }
        }
    }
}

SCENARIO("The lower layers are checked on Linux without any package", "[RQ-CIN-002][RQ-BLD-003]")
{
    GIVEN("the workflow of the lower layers")
    {
        const auto file = workflow(lowerLayers);
        THEN("it configures, builds and tests the core preset, and installs nothing")
        {
            CHECK(linesWith(file, "runs-on: ubuntu-") == 1);
            CHECK(linesWith(file, R"(cmake --preset core$)") == 1);
            CHECK(linesWith(file, R"(cmake --build --preset core\b)") == 1);
            CHECK(linesWith(file, R"(ctest --preset core\b)") == 1);
            CHECK(linesWith(file, "apt-get|--preset plugin") == 0);
        }
    }
}

SCENARIO("A test that did not run is refused", "[RQ-CIN-004][DEC-CIN-006]")
{
    GIVEN("the two files that run the tests")
    {
        THEN("each reads the report of CTest, whose counts of skipped and disabled tests are searched")
        {
            for (const auto& file : {action("build-app"), workflow(lowerLayers)})
            {
                INFO(file.string());
                CHECK(linesWith(file, R"(\bctest\b)") == 1);
                CHECK(linesWith(file, "--output-junit") == 1);
                CHECK(linesWith(file, R"(grep .*skipped\|disabled.*build/(core|plugin)/test-report\.xml)") == 1);
            }
        }
    }
}

SCENARIO("Only a push publishes", "[RQ-CIN-001][RQ-CIN-007][RQ-CIN-008][RQ-CIN-009][RQ-CIN-012][DEC-CIN-013][DEC-CIN-018]")
{
    GIVEN("the workflows")
    {
        THEN("a check of a branch publishes nothing, and keeps its archive")
        {
            for (const auto& name : canary)
            {
                INFO(name);
                CHECK(linesWith(workflow(name), "publish-deployment|attest-build-provenance") == 0);
                CHECK(linesWith(workflow(name), R"(path: \$\{\{ steps\.package\.outputs\.archive \}\}$)") == 1);
            }
        }
        THEN("a pull request keeps its archive, and a push publishes it")
        {
            for (const auto& name : preprod)
            {
                INFO(name);
                CHECK(linesWith(workflow(name), R"(^        if: github\.event_name == 'pull_request'$)") == 1);
                const auto publication = firstLineWith(workflow(name), R"(uses: \./\.github/actions/publish-deployment$)");
                REQUIRE(publication > 0);
                const auto lines = linesOf(workflow(name));
                CHECK(lines[static_cast<std::size_t>(publication) - 1] == "        if: github.event_name == 'push'");
            }
        }
        THEN("each file kept with a run stays 7 days")
        {
            for (const auto& name : allOf({canary, preprod, prod, {cut, lowerLayers}}))
            {
                INFO(name);
                CHECK(linesWith(workflow(name), "^          retention-days: 7$") ==
                      linesWith(workflow(name), "actions/upload-artifact@"));
            }
        }
        THEN("the archives are attested as soon as the repository is public")
        {
            for (const auto& name : allOf({preprod, prod}))
            {
                INFO(name);
                CHECK(linesWith(workflow(name), R"(^        if: .*!github\.event\.repository\.private)") == 1);
                CHECK(linesWith(workflow(name), "actions/attest-build-provenance@") == 1);
            }
        }
        THEN("the changes of a release need all the commits")
        {
            for (const auto& name : allOf({preprod, prod}))
                CHECK(linesWith(workflow(name), "fetch-depth: 0$") == 1);
        }
    }
}

SCENARIO("The macOS program is started for a feature branch", "[RQ-CIN-013]")
{
    GIVEN("the workflows")
    {
        THEN("only the Debug check of macOS starts it and keeps the picture")
        {
            for (const auto& name : allOf({canary, preprod, prod}))
            {
                INFO(name);
                const int expected = name == "macos-arm64-debug-canary" ? 1 : 0;
                CHECK(linesWith(workflow(name), "actions/screenshot-macos-app$") == expected);
                CHECK(linesWith(workflow(name), R"(steps\.start\.outputs\.picture)") == expected);
            }
            CHECK(linesWith(action("screenshot-macos-app"), "sleep 5$") == 1);
            CHECK(linesWith(action("screenshot-macos-app"), "pgrep -x SuperJX") == 1);
        }
    }
}

SCENARIO("A release is cut from main only, once", "[RQ-CIN-009][DEC-CIN-012]")
{
    GIVEN("the workflow that sets the tag")
    {
        const auto file = workflow(cut);
        THEN("it refuses another branch, a missing secret and a commit already tagged, before it sets the tag")
        {
            const auto push = firstLineWith(file, "git push origin");
            CHECK(push > 0);
            for (const auto* refusal : {R"("\$REFERENCE" != refs/heads/main)",
                                        R"(-z "\$TOKEN")", R"(refs/tags/\$VERSION" >/dev/null)"})
            {
                INFO(refusal);
                CHECK(firstLineWith(file, refusal) > 0);
                CHECK(firstLineWith(file, refusal) < push);
            }
            CHECK(linesWith(file, "exit 1$") == 3);
        }
        THEN("it builds nothing")
        {
            CHECK(linesWith(file, "cmake|build-app") == 0);
        }
    }
}

SCENARIO("The price of a workflow is bounded", "[RQ-CIN-006][DEC-CIN-007]")
{
    GIVEN("each workflow")
    {
        THEN("its job stops after 40 minutes at most")
        {
            for (const auto& name : allOf({canary, preprod, prod, {lowerLayers}}))
            {
                INFO(name);
                CHECK(linesWith(workflow(name), "timeout-minutes: 40$") == 1);
            }
            CHECK(linesWith(workflow(cut), "timeout-minutes: 5$") == 1);
        }
    }
}

SCENARIO("Each workflow has only the rights of its stream", "[RQ-CIN-007][DEC-CIN-015]")
{
    GIVEN("the workflows")
    {
        THEN("those that publish nothing can only read the source code")
        {
            for (const auto& name : allOf({canary, {cut, lowerLayers}}))
            {
                INFO(name);
                CHECK(linesWith(workflow(name), "^permissions:$") == 1);
                CHECK(linesWith(workflow(name), "^  contents: read$") == 1);
                CHECK(linesWith(workflow(name), R"(:\s*write\b|write-all)") == 0);
            }
        }
        THEN("the others write the contents and the attestations, and nothing else")
        {
            for (const auto& name : allOf({preprod, prod}))
            {
                INFO(name);
                CHECK(linesWith(workflow(name), "^permissions:$") == 1);
                CHECK(linesWith(workflow(name), "^  (contents|id-token|attestations): write$") == 3);
                CHECK(linesWith(workflow(name), R"(:\s*write\b|write-all)") == 3);
            }
        }
        THEN("the only secret is that of the tag, in one workflow")
        {
            for (const auto& name : allOf({canary, preprod, prod, {lowerLayers}}))
                CHECK(linesWith(workflow(name), R"(secrets\.)") == 0);
            CHECK(linesWith(workflow(cut), R"(secrets\.)") == linesWith(workflow(cut), R"(secrets\.CUT_DEPLOYMENT \}\}$)"));
        }
    }
    GIVEN("the workflows and the local actions")
    {
        std::vector<std::filesystem::path> files;
        for (const auto& name : allOf({canary, preprod, prod, {cut, lowerLayers}}))
            files.push_back(workflow(name));
        for (const auto& entry : std::filesystem::directory_iterator(root / ".github/actions"))
            files.push_back(entry.path() / "action.yml");
        THEN("the only actions of others are three of GitHub, given by the hash of a commit")
        {
            for (const auto& file : files)
            {
                INFO(file.string());
                REQUIRE(std::filesystem::exists(file));
                CHECK(linesWith(file, "uses:") ==
                      linesWith(file, R"(uses: (\./\.github/actions/[a-z-]+|)"
                                      R"(actions/(checkout|upload-artifact|attest-build-provenance)@[0-9a-f]{40})$)"));
            }
        }
        THEN("the token does not stay in the folder of the sources, except to push the tag")
        {
            for (const auto& name : allOf({canary, preprod, prod, {lowerLayers}}))
                CHECK(linesWith(workflow(name), "persist-credentials: false$") == 1);
        }
    }
}

SCENARIO("Only files without effect start no check", "[RQ-CIN-001][DEC-CIN-003]")
{
    GIVEN("the ignored paths of a workflow")
    {
        const auto patterns = ignoredPaths(*canary.begin());

        THEN("none covers a file read by the build or by the tests")
        {
            REQUIRE_FALSE(patterns.empty());
            std::vector<std::string> ignored;
            for (const auto* name : {".github/actions", ".github/workflows", "CMakeLists.txt", "CMakePresets.json",
                                     "DEPENDENCIES.md", "agnos-process/0.facts", "agnos-process/1.requirements", "cmake",
                                     "data", "src", "tests", "third_party", "tools"})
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
    GIVEN("the workflows started by a push to a branch")
    {
        THEN("all ignore the same files, for a pull request too")
        {
            const auto expected = ignoredFiles(*canary.begin());
            REQUIRE_FALSE(expected.empty());
            for (const auto& name : allOf({canary, preprod}))
            {
                INFO(name);
                CHECK(ignoredFiles(name) == expected);
            }
            for (const auto& name : preprod)
            {
                INFO(name);
                CHECK(linesWith(workflow(name), "paths-ignore:") == 2);
                CHECK(ignoredPaths(name).size() == 2 * ignoredPaths(*canary.begin()).size());
            }
        }
    }
}
