// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/Inventory.hpp"

#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <iterator>
#include <string>

SCENARIO("The plugin holds the inventory made by the build", "[RQ-BLD-011][DEC-BLD-010]")
{
    GIVEN("the file made by the build")
    {
        std::ifstream stream(SUPERJX_INVENTORY, std::ios::binary);
        const std::string made{std::istreambuf_iterator<char>(stream), {}};

        THEN("the text in the plugin is the same")
        {
            CHECK_FALSE(made.empty());
            CHECK(superjx::plugin::inventoryText() == made);
        }
    }
}
