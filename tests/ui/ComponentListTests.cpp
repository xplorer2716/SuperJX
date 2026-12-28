// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ComponentList.hpp"
#include "plugin/Inventory.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <string>
#include <vector>

using namespace superjx::plugin;

namespace
{

/// Names of the components of a list, in its order (RQ-GUI-023).
std::vector<juce::String> namesOf(const ComponentList& list)
{
    std::vector<juce::String> names;
    for (const auto& component : list.components)
        names.push_back(component.name);
    return names;
}

/// Inventory of SuperJX with other packages (RQ-GUI-023).
std::string inventoryWith(const std::string& packages)
{
    return R"({"spdxVersion": "SPDX-2.3", "documentDescribes": ["SPDXRef-Own"], "packages": [
        {"SPDXID": "SPDXRef-Own", "name": "SuperJX", "versionInfo": "1"})"
           + packages + "]}";
}

} // namespace

SCENARIO("The inventory of the build is read", "[RQ-GUI-023][RQ-BLD-011][DEC-GUI-010]")
{
    GIVEN("the inventory in the plugin")
    {
        const auto list = componentsOf(inventoryText());
        const auto names = namesOf(list);
        THEN("JUCE, Arimo and LED-Segment-ASCII are listed with all their fields, and SuperJX is not")
        {
            CHECK(list.fault.isEmpty());
            for (const auto* name : {"JUCE", "Arimo", "LED-Segment-ASCII"})
            {
                INFO(name);
                const auto found = std::ranges::find(list.components, juce::String(name), &ComponentEntry::name);
                REQUIRE(found != list.components.end());
                CHECK(found->version.isNotEmpty());
                CHECK(found->licence.isNotEmpty());
                CHECK(found->website.startsWith("http"));
            }
            CHECK(std::ranges::find(names, juce::String("SuperJX")) == names.end());
        }
    }
}

SCENARIO("The components are in alphabetical order", "[RQ-GUI-023][DEC-GUI-010]")
{
    GIVEN("components in another order, in capitals or not")
    {
        const auto list = componentsOf(inventoryWith(R"(, {"name": "zlib"}, {"name": "JUCE"}, {"name": "arimo"})"));
        THEN("capitals do not count")
        {
            CHECK(namesOf(list) == std::vector<juce::String>{"arimo", "JUCE", "zlib"});
        }
    }
}

SCENARIO("A field without a value is empty", "[RQ-GUI-023][DEC-GUI-010]")
{
    GIVEN("a component whose fields are missing or without a value in SPDX")
    {
        const auto fields = GENERATE(as<std::string>{}, "", R"(, "homepage": "NOASSERTION", "versionInfo": "NONE")");
        const auto list = componentsOf(inventoryWith(R"(, {"name": "Lone")" + fields + "}"));
        THEN("they are empty")
        {
            REQUIRE(list.components.size() == 1);
            CHECK(list.components.front().website.isEmpty());
            CHECK(list.components.front().version.isEmpty());
            CHECK(list.components.front().licence.isEmpty());
        }
    }
}

SCENARIO("An inventory that cannot be read gives a reason", "[RQ-GUI-023][DEC-GUI-010]")
{
    GIVEN("a text that is not a list of components")
    {
        const auto text = GENERATE(as<std::string>{}, "", "{", "[]", "{}", R"({"spdxVersion": "SPDX-2.3"})",
                                   R"({"packages": [{"name": "JUCE"}]})", inventoryWith(""), inventoryWith(R"(, {"name": ""})"));
        INFO(text);
        const auto list = componentsOf(text);
        THEN("there is no component, and a reason")
        {
            CHECK(list.components.empty());
            CHECK(list.fault.isNotEmpty());
        }
    }
}
