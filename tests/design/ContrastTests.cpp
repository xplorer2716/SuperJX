// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Contrast.hpp"
#include "DocumentText.hpp"
#include "design/TokenTable.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <map>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

using superjx::design::Colour;
using superjx::tests::ContrastPair;
using superjx::tests::contrastFailures;
using superjx::tests::contrastRatio;
using superjx::tests::pairName;

namespace
{

/// Pairs of the table of section 6: update it with the table, so that no row is lost unnoticed (RQ-DSN-011).
constexpr std::size_t documentedPairs = 18;
/// Tenths in one unit: the precision of the "Computed" column (RQ-DSN-011).
constexpr double computedSteps = 10.0;

/// Pairs of the contrast table of section 6, with the ratios that it writes (RQ-DSN-011).
struct ContrastTable
{
    std::vector<ContrastPair> pairs;
    std::vector<double> computed;
};

/// Generated colours by token name (RQ-DSN-011).
std::map<std::string, Colour> generatedColours()
{
    std::map<std::string, Colour> colours;
    for (const auto& [name, value] : superjx::design::colourTokens)
        colours.emplace(std::string{name}, value);
    return colours;
}

/// Parts of a cell that are separated by " / " (RQ-DSN-011).
std::vector<std::string> alternatives(const std::string& cell)
{
    static const std::regex separator{" / "};
    return {std::sregex_token_iterator{cell.begin(), cell.end(), separator, -1}, std::sregex_token_iterator{}};
}

/// Token names of a cell, without their backticks (RQ-DSN-011).
std::vector<std::string> tokenNames(const std::string& cell)
{
    auto names = alternatives(cell);
    for (auto& name : names)
        name = name.substr(1, name.size() - 2);
    return names;
}

/// Reads a contrast table: each line that starts with a bar is its header, its rule or a row (RQ-DSN-011).
ContrastTable contrastTable(const std::string& section)
{
    static const std::string header = "| Foreground | Background | Minimum | Computed |";
    static const std::string rule = "|---|---|---|---|";
    static const std::regex row{R"(\| (`[A-Za-z.]+`(?: / `[A-Za-z.]+`)*) \| (`[A-Za-z.]+`(?: / `[A-Za-z.]+`)*))"
                                R"( \| (\d+(?:\.\d+)?) \| (\d+(?:\.\d+)?(?: / \d+(?:\.\d+)?)*) \|)"};
    ContrastTable table;
    std::istringstream lines{section};
    std::vector<std::string> bars;
    for (std::string line; std::getline(lines, line);)
    {
        line.erase(line.find_last_not_of(" \t\r") + 1);
        line.erase(0, line.find_first_not_of(" \t"));
        if (line.starts_with('|'))
            bars.push_back(line);
    }
    REQUIRE(bars.size() > 2);
    REQUIRE(bars[0] == header);
    REQUIRE(bars[1] == rule);
    for (std::size_t place = 2; place < bars.size(); ++place)
    {
        INFO("row: " << bars[place]);
        std::smatch cells;
        REQUIRE(std::regex_match(bars[place], cells, row));
        const auto foregrounds = tokenNames(cells[1]);
        const auto backgrounds = tokenNames(cells[2]);
        const auto ratios = alternatives(cells[4]);
        REQUIRE(ratios.size() == foregrounds.size() * backgrounds.size());
        std::size_t ratio = 0;
        for (const auto& foreground : foregrounds)
            for (const auto& background : backgrounds)
            {
                table.pairs.push_back({foreground, background, std::stod(cells[3])});
                table.computed.push_back(std::stod(ratios[ratio++]));
            }
    }
    return table;
}

/// Table of section 6 of the design system document (RQ-DSN-011).
ContrastTable documentedContrasts()
{
    const auto document = superjx::tests::textOf(SUPERJX_DESIGN_DOCUMENT);
    return contrastTable(superjx::tests::between(document, "## 6. ", "## 7. "));
}

} // namespace

SCENARIO("A pair below its minimum is reported with its name and ratio", "[RQ-DSN-011][DEC-DSN-006]")
{
    GIVEN("text.primary darkened to 4:1 on surface.panel")
    {
        const std::map<std::string, Colour> colours{{"text.primary", {200, 200, 200}},
                                                    {"surface.panel", superjx::design::surfacePanel}};
        const std::vector<ContrastPair> pairs{{"text.primary", "surface.panel", 4.5}};

        THEN("the failure names the pair and gives its ratio")
        {
            const auto failures = contrastFailures(pairs, colours);
            REQUIRE(failures.size() == 1);
            CHECK(failures.front().name == "text.primary on surface.panel");
            CHECK_THAT(failures.front().ratio, Catch::Matchers::WithinAbs(4.0, 0.01));
        }
        THEN("a minimum that it reaches gives no failure")
        {
            CHECK(contrastFailures({{"text.primary", "surface.panel", 3.0}}, colours).empty());
        }
    }
    GIVEN("black and white")
    {
        THEN("the ratio is 21 in both orders")
        {
            constexpr Colour black{0, 0, 0};
            constexpr Colour white{255, 255, 255};
            CHECK_THAT(contrastRatio(black, white), Catch::Matchers::WithinAbs(21.0, 1e-9));
            CHECK_THAT(contrastRatio(white, black), Catch::Matchers::WithinAbs(21.0, 1e-9));
        }
    }
}

SCENARIO("An indented row of a contrast table is read", "[RQ-DSN-011][DEC-DSN-006]")
{
    GIVEN("a table with a row after a space and a tab")
    {
        const std::string section = "| Foreground | Background | Minimum | Computed |\r\n|---|---|---|---|\r\n"
                                    "| `a.b` | `c.d` | 3 | 4.1 |\r\n \t| `e.f` | `c.d` | 3 | 4.1 |\r\n";
        THEN("both rows are read")
        {
            CHECK(contrastTable(section).pairs.size() == 2);
        }
    }
}

SCENARIO("Each pair of section 6 reaches its contrast ratio", "[RQ-DSN-011][DEC-DSN-006]")
{
    GIVEN("the contrast table of FTR-DSN-001 and the generated colours")
    {
        const auto table = documentedContrasts();
        const auto colours = generatedColours();
        REQUIRE(table.pairs.size() == documentedPairs);
        for (const auto& pair : table.pairs)
        {
            INFO("pair: " << pairName(pair));
            REQUIRE(colours.contains(pair.foreground));
            REQUIRE(colours.contains(pair.background));
        }

        THEN("no pair is below the minimum of its row")
        {
            for (const auto& failure : contrastFailures(table.pairs, colours))
                FAIL_CHECK(failure.name << ": " << failure.ratio << ":1");
        }
        THEN("the Computed column gives the ratios, to one decimal")
        {
            for (std::size_t place = 0; place < table.pairs.size(); ++place)
            {
                const auto& pair = table.pairs[place];
                INFO("pair: " << pairName(pair));
                const auto ratio = contrastRatio(colours.at(pair.foreground), colours.at(pair.background));
                CHECK(std::lround(ratio * computedSteps) == std::lround(table.computed[place] * computedSteps));
            }
        }
    }
}
