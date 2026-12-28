// SPDX-License-Identifier: AGPL-3.0-or-later
#include "jx10/Protocol.hpp"

#include <catch2/catch_test_macros.hpp>

using superjx::jx10::isDataValue;

SCENARIO("A MIDI data value goes from 0 to 127", "[RQ-PRM-005][RQ-SYX-008]")
{
    GIVEN("the limits of a data byte")
    {
        THEN("0 and 127 are accepted")
        {
            CHECK(isDataValue(0));
            CHECK(isDataValue(127));
        }
        THEN("-1, 128 and the F7H printed in the manual are refused (FACT-VEC-247)")
        {
            CHECK_FALSE(isDataValue(-1));
            CHECK_FALSE(isDataValue(128));
            CHECK_FALSE(isDataValue(0xF7));
        }
    }
}
