// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Dependencies.hpp"

#include <catch2/catch_test_macros.hpp>
#include <juce_core/juce_core.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>

using namespace superjx::tests;

namespace
{

/// Whole text of a file (RQ-BLD-011).
std::string textOf(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(stream), {}};
}

/// Text field of an object of the inventory (RQ-BLD-011).
std::string field(const juce::var& object, const char* name)
{
    return object[name].toString().toStdString();
}

/// One field of each component of the inventory by component name, SuperJX itself left out (RQ-BLD-011).
std::map<std::string, std::string> componentFields(const juce::var& inventory, const char* name)
{
    std::map<std::string, std::string> found;
    if (const auto* packages = inventory["packages"].getArray())
        for (const auto& package : *packages)
            if (field(package, "SPDXID") != inventory["documentDescribes"][0].toString().toStdString())
                found[field(package, "name")] = field(package, name);
    return found;
}

} // namespace

SCENARIO("The inventory has the components of DEPENDENCIES.md", "[RQ-BLD-011][RQ-BLD-006][DEC-BLD-010]")
{
    GIVEN("the inventory made by the build and the list")
    {
        const auto inventory = juce::JSON::parse(juce::String{textOf(SUPERJX_INVENTORY)});
        const auto list = textOf(std::filesystem::path(SUPERJX_ROOT_DIR) / "DEPENDENCIES.md");

        THEN("the components and their versions are the same")
        {
            const auto listed = listedDependencies(list);
            CHECK_FALSE(listed.empty());
            CHECK(componentFields(inventory, "versionInfo") == listed);
        }
        THEN("their licences are the same")
        {
            CHECK(componentFields(inventory, "licenseConcluded") == listedLicences(list));
            CHECK(componentFields(inventory, "licenseDeclared") == listedLicences(list));
        }
        THEN("each has a website")
        {
            for (const auto& [name, website] : componentFields(inventory, "homepage"))
            {
                INFO(name);
                CHECK(website.starts_with("http"));
            }
        }
    }
}

SCENARIO("The inventory depends on the commit only", "[RQ-BLD-011][DEC-BLD-010]")
{
    GIVEN("the inventory made by the build")
    {
        const auto text = textOf(SUPERJX_INVENTORY);
        const auto inventory = juce::JSON::parse(juce::String{text});

        THEN("it is an SPDX 2.3 document, whose date and version are those of the commit")
        {
            CHECK(field(inventory, "spdxVersion") == "SPDX-2.3");
            CHECK(field(inventory["creationInfo"], "created") == SUPERJX_EXPECTED_TIMESTAMP);
            REQUIRE(inventory["packages"].isArray());
            CHECK(field(inventory["packages"][0], "name") == "SuperJX");
            CHECK(field(inventory["packages"][0], "versionInfo") == SUPERJX_EXPECTED_VERSION_FULL);
        }
        THEN("no variable of the template is left")
        {
            CHECK_FALSE(text.empty());
            CHECK(text.find("@SUPERJX") == std::string::npos);
        }
    }
}
