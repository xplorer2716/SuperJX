// SPDX-License-Identifier: AGPL-3.0-or-later
#include "DocumentText.hpp"
#include "RawValues.hpp"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <string>
#include <vector>

using superjx::tests::rawVisualValues;
using Reports = std::vector<std::string>;

namespace
{

constexpr std::string_view file = "ui.cpp";

/// Number of reports of a source text (RQ-DSN-010).
std::size_t count(std::string_view text)
{
    return rawVisualValues(file, text).size();
}

} // namespace

SCENARIO("A raw visual value is reported with its file and line", "[RQ-DSN-010][DEC-DSN-006]")
{
    GIVEN("the examples of the acceptance criteria")
    {
        THEN("the colour is reported")
        {
            CHECK(rawVisualValues(file, "int a;\n    g.setColour (juce::Colour (0xff15181b));\n")
                  == Reports{"ui.cpp:2: juce::Colour (0xff15181b)"});
        }
        THEN("the height is reported")
        {
            CHECK(rawVisualValues(file, "\n\nauto r = bounds.withHeight (11.0f);\n") == Reports{"ui.cpp:3: withHeight (11.0f)"});
        }
        THEN("each value of a text is reported")
        {
            CHECK(count("juce::Colour (0xff15181b);\nr.withHeight (11.0f);\n") == 2);
        }
    }
    GIVEN("each pattern of section 8")
    {
        THEN("it is found")
        {
            for (const std::string_view text :
                 {"Colour (0xff000000)", "Colour (0, 0, 0)", "juce::Colour { 0xff000000 }", "juce::Colour fill {0xff000000};",
                  "juce::Colour fill (20, g, b);", "juce::Colour::fromRGB (r, g, b)", "Colour::fromString (s)",
                  "juce::Colours::black", "Colours :: white", "r.withHeight (2)", "p.setLineThickness (2.0f)",
                  "juce::PathStrokeType (1.5f)", "juce::PathStrokeType stroke { 1.5f };", "g.drawRect (r, 1)",
                  "g.drawRoundedRectangle (r, radius, 2.0f)", "g.fillRoundedRectangle (r, .5f)", "r.reduced (4)",
                  "r.removeFromTop (10)", "r.removeFromLeft (w, 3)", "r.withTrimmedBottom (0x10)"})
            {
                INFO("text: " << text);
                CHECK(count(text) == 1);
            }
        }
        THEN("blanks, new lines and nested parentheses do not hide a number")
        {
            CHECK(rawVisualValues(file, "r.reduced\n    (\n        4\n    );") == Reports{"ui.cpp:1: reduced ( 4 )"});
            CHECK(count("g.drawRect (r.getCentre ().translated (dx, f (1)), width)") == 1);
            CHECK(count("g.drawRect (juce::Rectangle<int> (w, h), width, 3)") == 1);
            CHECK(count("r.reduced (0, 2)") == 1);
            CHECK(count("r.reduced (.0e1f, 1'000)") == 1);
            CHECK(count("r.reduced (0b01)") == 1);
        }
        THEN("a quote between digits does not open a literal")
        {
            CHECK(count("int a = 1'000; r.reduced (2);") == 1);
        }
    }
}

SCENARIO("Only a raw string prefix opens a raw string", "[RQ-DSN-010][DEC-DSN-006]")
{
    GIVEN("a macro that ends in R before a text literal")
    {
        THEN("the code after it is still read")
        {
            CHECK(count("log (PREFIX_ERR\"failed\"); r.reduced (4);") == 1);
            CHECK(count("log (BAR\"(\"); r.reduced (4);") == 1);
        }
    }
    GIVEN("each prefix of a raw string")
    {
        THEN("the literal is skipped whole")
        {
            for (const std::string_view prefix : {"R", "LR", "uR", "UR", "u8R"})
            {
                INFO("prefix: " << prefix);
                CHECK(count(std::string{prefix} + "\"x( \" reduced (4) )x\"; r.reduced (4);") == 1);
            }
        }
    }
}

SCENARIO("A declaration of a colour is judged by what builds it", "[RQ-DSN-010][DEC-DSN-006]")
{
    GIVEN("functions that return a colour")
    {
        THEN("their parameters are not values")
        {
            for (const std::string_view text :
                 {"juce::Colour getAccent (int tone = 0);",
                  "juce::Colour shade (std::array<float, 2> values) { return values; }",
                  "void paint (juce::Colour fill, int width = 2);", "juce::Colour a, b (base);"})
            {
                INFO("text: " << text);
                CHECK(count(text) == 0);
            }
        }
    }
    GIVEN("variables built from a number")
    {
        THEN("each one is reported")
        {
            for (const std::string_view text :
                 {"juce::Colour panel (0xff15181b);", "juce::Colour panel { 0xff15181b };",
                  "juce::Colour const panel { 0xff15181b };", "juce::Colour a, b (0xff15181b);",
                  "juce::Colour a (base), b {0xff15181b};", "juce::Colour a = f (x, y), b (0xff15181b);"})
            {
                INFO("text: " << text);
                CHECK(count(text) == 1);
            }
        }
    }
}

SCENARIO("What is not a raw visual value is accepted", "[RQ-DSN-010][DEC-DSN-006]")
{
    GIVEN("zero, constants and names that hold digits")
    {
        THEN("nothing is reported")
        {
            for (const std::string_view text :
                 {"r.reduced (0)", "r.reduced (0.0f, 0)", "r.reduced (0x0, 0u)", "r.withHeight (0.f)",
                  "r.reduced (design::spaceTight)", "r.withHeight (row2.height)", "toJuce (design::surfaceKey)",
                  "juce::Colour (colour.red, colour.green, colour.blue)", "const juce::Colour fill = toJuce (x);",
                  "juce::ColourGradient gradient (a, 1.0f, 2.0f, b, 3.0f, 4.0f, false);", "setColour (textColourId, c)",
                  "int reduced = 4;", "r.expanded (4)", "g.drawRect (r);"})
            {
                INFO("text: " << text);
                CHECK(count(text) == 0);
            }
        }
    }
    GIVEN("comments and text literals")
    {
        THEN("nothing is reported")
        {
            CHECK(count("// juce::Colour (0xff15181b)\n/* r.reduced (4)\n Colours::black */") == 0);
            CHECK(count("log (\"Colour (1) Colours::red reduced (4)\"); auto c = '\\'';") == 0);
            CHECK(count("auto s = R\"x( \" reduced (4) )x\";") == 0);
            CHECK(count("r.reduced (size /* 4 */, f (\"2)\"))") == 0);
        }
        THEN("the code after them is still read, at its line")
        {
            CHECK(rawVisualValues(file, "/* one\n two */ auto s = \"//\";\nr.reduced (4);")
                  == Reports{"ui.cpp:3: reduced (4)"});
        }
    }
}

SCENARIO("The sources of the user interface hold no raw visual value", "[RQ-DSN-010][DEC-DSN-006]")
{
    GIVEN("every C++ file of the plugin layer")
    {
        const std::filesystem::path folder{SUPERJX_PLUGIN_SOURCE_DIR};
        int files = 0;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(folder))
        {
            const auto extension = entry.path().extension();
            if (extension != ".cpp" && extension != ".hpp")
                continue;
            ++files;
            const auto relative = std::filesystem::relative(entry.path(), folder).generic_string();
            CHECK(rawVisualValues(relative, superjx::tests::textOf(entry.path())) == Reports{});
        }
        THEN("at least one file was read")
        {
            CHECK(files > 0);
        }
    }
}
