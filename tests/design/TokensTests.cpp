// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/TokenTable.hpp"
#include "design/Tokens.hpp"

#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <iterator>
#include <map>
#include <regex>
#include <string>
#include <type_traits>

using superjx::design::Colour;

namespace
{

/// Values of the token tables of a design system document, by token name (RQ-DSN-001).
struct Documented
{
    std::map<std::string, Colour> colours;
    std::map<std::string, float> numbers;
};

/// Whole text of a file (RQ-DSN-001).
std::string textOf(const char* path)
{
    std::ifstream stream(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(stream), {}};
}

/// Lines from a heading to another one, so that the tables of other sections are not read (RQ-DSN-001).
std::string between(const std::string& text, const std::string& first, const std::string& last)
{
    const auto start = text.find("\n" + first);
    const auto end = text.find("\n" + last);
    REQUIRE(start != std::string::npos);
    REQUIRE(end != std::string::npos);
    return text.substr(start, end - start);
}

/// Colour written as six hexadecimal digits (RQ-DSN-001).
Colour colourOf(const std::string& digits)
{
    const auto channel = [&digits](std::size_t place) {
        return static_cast<std::uint8_t>(std::stoi(digits.substr(place, 2), nullptr, 16));
    };
    return {channel(0), channel(2), channel(4)};
}

/// Reads sections 2 and 4 of the document (RQ-DSN-001, RQ-DSN-002).
Documented documentedTokens()
{
    static const std::regex globalRow{R"(\| `colour\.([a-z]+\.\d+)` \| `#([0-9A-F]{6})` \|)"};
    static const std::regex numberRow{R"(\| `([A-Za-z.]+)` \| (?:`[^`]+` \| )?(\d+(?:\.\d+)?)[ ,][^\n]*)"};
    static const std::regex colourRow{R"(\| `([A-Za-z.]+)` \| `([a-z]+\.\d+)` \| [A-Z])"};
    static const std::regex component{R"(`([a-z]+\.[A-Za-z]+)` = `([a-z]+\.[A-Za-z]+)`)"};
    const auto document = textOf(SUPERJX_DESIGN_DOCUMENT);
    const auto foundations = between(document, "## 2. ", "## 3. ");
    const auto catalogue = between(document, "## 4. ", "## 5. ");
    const std::sregex_iterator end;

    std::map<std::string, Colour> global;
    for (std::sregex_iterator row{foundations.begin(), foundations.end(), globalRow}; row != end; ++row)
        global.emplace((*row)[1], colourOf((*row)[2]));
    Documented tokens;
    for (std::sregex_iterator row{foundations.begin(), foundations.end(), numberRow}; row != end; ++row)
        tokens.numbers.emplace((*row)[1], std::stof((*row)[2]));
    for (std::sregex_iterator row{foundations.begin(), foundations.end(), colourRow}; row != end; ++row)
        tokens.colours.emplace((*row)[1], global.at((*row)[2]));
    for (std::sregex_iterator row{catalogue.begin(), catalogue.end(), component}; row != end; ++row)
        tokens.colours.emplace((*row)[1], tokens.colours.at((*row)[2]));
    return tokens;
}

} // namespace

SCENARIO("The tokens are the ones of the design system document", "[RQ-DSN-001][RQ-DSN-003][DEC-DSN-003]")
{
    GIVEN("the token tables of FTR-DSN-001")
    {
        const auto documented = documentedTokens();
        REQUIRE(documented.colours.size() > 1);
        REQUIRE(documented.numbers.size() > 1);

        THEN("each generated colour is documented with the same value")
        {
            for (const auto& [name, value] : superjx::design::colourTokens)
            {
                INFO("token: " << name);
                const auto found = documented.colours.find(std::string{name});
                REQUIRE(found != documented.colours.end());
                CHECK(found->second == value);
            }
        }
        THEN("each generated number is documented with the same value")
        {
            for (const auto& [name, value] : superjx::design::numberTokens)
            {
                INFO("token: " << name);
                const auto found = documented.numbers.find(std::string{name});
                REQUIRE(found != documented.numbers.end());
                CHECK(found->second == value);
            }
        }
        THEN("no documented token is missing from the code")
        {
            CHECK(superjx::design::colourTokens.size() == documented.colours.size());
            CHECK(superjx::design::numberTokens.size() == documented.numbers.size());
        }
    }
}

SCENARIO("The tokens are constants of the compiler, without JUCE", "[RQ-DSN-003][RQ-BLD-004][DEC-DSN-004]")
{
    GIVEN("a colour and a number")
    {
        THEN("the compiler knows their values")
        {
            STATIC_REQUIRE(std::is_same_v<decltype(superjx::design::textPrimary), const Colour>);
            STATIC_REQUIRE(superjx::design::canvasWidth > superjx::design::canvasHeight);
            STATIC_REQUIRE(superjx::design::sectionTitle == superjx::design::textPrimary);
        }
    }
    GIVEN("the generated header")
    {
        const auto header = textOf(SUPERJX_TOKEN_HEADER);
        THEN("it holds one constant for each token, and none for a global one")
        {
            static const std::regex constant{"inline constexpr "};
            const auto count = std::distance(std::sregex_iterator{header.begin(), header.end(), constant}, std::sregex_iterator{});
            CHECK(static_cast<std::size_t>(count)
                  == superjx::design::colourTokens.size() + superjx::design::numberTokens.size());
            CHECK(header.find("metal") == std::string::npos);
        }
    }
}
