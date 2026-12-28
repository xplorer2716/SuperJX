// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/Change.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace superjx;
using namespace superjx::editor;

SCENARIO("Each part of the sound has its own address in the messages", "[RQ-TON-001][RQ-SYX-001][RQ-MID-007]")
{
    GIVEN("the three parts of the sound and a channel")
    {
        constexpr int channel = 4;

        THEN("the Tones use the groups upper and lower, and the Patch the group upper of its own level")
        {
            CHECK(addressOf(Target::toneA, channel) == jx10::Address{channel, jx10::Level::tone, jx10::Group::upper});
            CHECK(addressOf(Target::toneB, channel) == jx10::Address{channel, jx10::Level::tone, jx10::Group::lower});
            CHECK(addressOf(Target::patch, channel) == jx10::Address{channel, jx10::Level::patch, jx10::Group::upper});
        }
        THEN("each address leads back to its part and to its level")
        {
            for (const auto target : {Target::toneA, Target::toneB, Target::patch})
            {
                CHECK(targetOf(addressOf(target, channel)) == target);
                CHECK(levelOf(target) == addressOf(target, channel).level);
            }
        }
    }
}
