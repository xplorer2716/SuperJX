// SPDX-License-Identifier: AGPL-3.0-or-later
#include "CoreBench.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::tests;

namespace
{

constexpr std::size_t keyModeExtension = 0x33;

/// Sound whose bytes are all equal (RQ-DAW-006).
SoundValues soundOf(int value)
{
    return {std::vector<std::optional<int>>(toneSize, value), std::vector<std::optional<int>>(toneSize, value),
            std::vector<std::optional<int>>(patchSize, value)};
}

/// Messages of such a sound, in their order (RQ-DAW-008).
std::vector<midi::Bytes> messagesOf(int value)
{
    return {apr(Target::patch, value), apr(Target::toneA, value), apr(Target::toneB, value)};
}

} // namespace

SCENARIO("The whole sound leaves in three messages", "[RQ-DAW-008][RQ-DAW-009][RQ-DAW-017][DEC-DAW-009]")
{
    GIVEN("an open output, with SysEx or NRPN chosen, and changes that wait")
    {
        OpenBench bench;
        bench.core.chooseTransport(GENERATE(Transport::sysEx, Transport::nrpn));
        bench.userSets(cutoffA, 1);
        bench.userSets(resonanceB, 2);

        WHEN("a project is loaded and its sound sent")
        {
            REQUIRE(bench.core.replaceSound(soundOf(3)).size() == targetCount);
            const auto changes = bench.core.sendSound();
            THEN("the Patch, Tone A and Tone B leave in this order, and nothing else")
            {
                REQUIRE(changes);
                CHECK(changes->empty());
                CHECK(bench.sendAll() == messagesOf(3));
            }
        }
        WHEN("two projects are loaded before the first message leaves")
        {
            for (const int value : {3, 4})
            {
                (void)bench.core.replaceSound(soundOf(value));
                REQUIRE(bench.core.sendSound());
            }
            THEN("only the last sound is sent")
            {
                CHECK(bench.sendAll() == messagesOf(4));
            }
        }
        WHEN("the second project is loaded while the first message leaves")
        {
            (void)bench.core.replaceSound(soundOf(3));
            REQUIRE(bench.core.sendSound());
            CHECK(bench.startSending() == std::vector<midi::Bytes>{apr(Target::patch, 3)});
            (void)bench.core.replaceSound(soundOf(4));
            REQUIRE(bench.core.sendSound());
            bench.endSending();
            THEN("the three messages of the last sound follow")
            {
                CHECK(bench.sendAll() == messagesOf(4));
            }
        }
        WHEN("the sound of the project has an unknown value")
        {
            auto sound = soundOf(3);
            sound[static_cast<std::size_t>(Target::patch)][keyModeExtension] = std::nullopt;
            (void)bench.core.replaceSound(sound);
            const auto changes = bench.core.sendSound();
            THEN("it becomes 0, which is told, and the messages leave")
            {
                REQUIRE(changes);
                CHECK(*changes == std::vector<SoundChange>{{Target::patch, Origin::project, {static_cast<int>(keyModeExtension)}}});
                CHECK(bench.core.value({Target::patch, static_cast<int>(keyModeExtension)}) == 0);
                CHECK(bench.sendAll().size() == targetCount);
            }
        }
    }
    GIVEN("no open output")
    {
        Bench bench;
        (void)bench.core.replaceSound(soundOf(3));
        THEN("the sending is refused, and nothing waits for a later output")
        {
            CHECK_FALSE(bench.core.sendSound());
            bench.core.startOutput();
            CHECK(bench.sendAll().empty());
        }
    }
}
