// SPDX-License-Identifier: AGPL-3.0-or-later
// Version that the code of the plugin gives (RQ-BLD-009, RQ-BLD-010, DEC-BLD-008).
#include "plugin/Version.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>

SCENARIO("The program knows the version of its build", "[RQ-BLD-009][RQ-BLD-010][DEC-BLD-008]")
{
    GIVEN("the version given to the build")
    {
        THEN("the full form is the one of the program, and the numeric form the one given to the host")
        {
            CHECK(std::string(superjx::plugin::fullVersion()) == SUPERJX_EXPECTED_VERSION_FULL);
            CHECK(std::string(JucePlugin_VersionString) == SUPERJX_EXPECTED_VERSION_NUMERIC);
        }
    }
}
