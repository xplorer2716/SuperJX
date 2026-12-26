// SPDX-License-Identifier: AGPL-3.0-or-later
#include "CoreBench.hpp"
#include "SoundMessages.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::tests;

namespace
{

using Messages = std::vector<midi::Bytes>;

constexpr ParameterId bendRange{Target::patch, 0x17};
constexpr ParameterId keyMode{Target::patch, 0x18};
constexpr ParameterId keyModeExtension{Target::patch, 0x33};
constexpr ParameterId bendRangeExtension{Target::patch, 0x34};

/// Key mode with the values of 18H and 33H (RQ-PAT-002, FACT-VEC-246).
struct KeyModeCase
{
    KeyMode mode;
    int value;
    int extension;
};

/// Bend range with the values of 17H, if it is sent, and of 34H (RQ-PAT-003, FACT-VEC-218, FACT-VEC-219).
struct BendRangeCase
{
    int semitones;
    std::optional<int> value;
    int extension;
};

} // namespace

SCENARIO("A Patch parameter is sent as an IPR message of level 30", "[RQ-PAT-001][RQ-MID-004][DEC-MID-005]")
{
    GIVEN("control channel 1 and an open output")
    {
        OpenBench bench;

        WHEN("\"Portamento time\" becomes 64")
        {
            bench.userSets(portamentoTime, 64);
            THEN("its message is sent")
            {
                CHECK(bench.sendAll() == Messages{{0xF0, 0x41, 0x36, 0x00, 0x24, 0x30, 0x01, 0x16, 0x40, 0xF7}});
            }
            AND_WHEN("NRPN is chosen while it waits")
            {
                (void)bench.core.chooseTransport(Transport::nrpn);
                THEN("it does not leave, and is kept")
                {
                    CHECK(bench.sendAll().empty());
                    CHECK(bench.core.value(portamentoTime) == 64);
                }
            }
        }
    }
}

SCENARIO("A key mode sets two parameters", "[RQ-PAT-002]")
{
    GIVEN("an open output")
    {
        OpenBench bench;

        WHEN("a key mode is chosen after another one that was sent")
        {
            const auto chosen = GENERATE(KeyModeCase{KeyMode::dual, 0, 0}, KeyModeCase{KeyMode::split, 1, 0},
                                         KeyModeCase{KeyMode::wholeUpper, 2, 0}, KeyModeCase{KeyMode::wholeLower, 3, 0},
                                         KeyModeCase{KeyMode::xFade, 0, 1}, KeyModeCase{KeyMode::tVoice, 0, 2});
            REQUIRE_FALSE(bench.core.chooseKeyMode(chosen.mode == KeyMode::split ? KeyMode::tVoice : KeyMode::split).empty());
            REQUIRE(bench.sendAll().size() == 2);
            const auto changes = bench.core.chooseKeyMode(chosen.mode);
            THEN("both values are kept, told once and sent")
            {
                CHECK(changes == std::vector{SoundChange{Target::patch, Origin::user, {keyMode.number, keyModeExtension.number}}});
                CHECK(bench.core.value(keyMode) == chosen.value);
                CHECK(bench.core.value(keyModeExtension) == chosen.extension);
                CHECK(bench.sendAll() == Messages{ipr(keyMode, chosen.value), ipr(keyModeExtension, chosen.extension)});
            }
        }
        WHEN("T-Voice then Split are chosen during one delay")
        {
            REQUIRE_FALSE(bench.core.chooseKeyMode(KeyMode::tVoice).empty());
            REQUIRE_FALSE(bench.core.chooseKeyMode(KeyMode::split).empty());
            THEN("the last values sent are those of Split")
            {
                CHECK(bench.sendAll() == Messages{ipr(keyMode, 1), ipr(keyModeExtension, 0)});
            }
        }
    }
}

SCENARIO("A bend range sets one or two parameters", "[RQ-PAT-003]")
{
    GIVEN("a bend range of 4 already sent")
    {
        constexpr int fourSemitones = 0x40;
        OpenBench bench;
        REQUIRE_FALSE(bench.core.chooseBendRange(4).empty());
        REQUIRE(bench.sendAll() == Messages{ipr(bendRange, fourSemitones), ipr(bendRangeExtension, 0)});

        WHEN("another one is chosen")
        {
            const auto chosen = GENERATE(BendRangeCase{2, 0x00, 0}, BendRangeCase{3, 0x20, 0}, BendRangeCase{7, 0x60, 0},
                                         BendRangeCase{12, std::nullopt, 1});
            const auto changes = bench.core.chooseBendRange(chosen.semitones);
            THEN("34H is sent, and 17H too except for 12, which keeps its value")
            {
                CHECK(changes.size() == 1);
                CHECK(bench.core.value(bendRange) == chosen.value.value_or(fourSemitones));
                CHECK(bench.core.value(bendRangeExtension) == chosen.extension);
                Messages expected;
                if (chosen.value)
                    expected.push_back(ipr(bendRange, *chosen.value));
                expected.push_back(ipr(bendRangeExtension, chosen.extension));
                CHECK(bench.sendAll() == expected);
            }
        }
        WHEN("a range that the JX-10 does not have is chosen")
        {
            const auto changes = bench.core.chooseBendRange(5);
            THEN("it is refused and nothing changes")
            {
                CHECK(changes.empty());
                CHECK(bench.core.value(bendRange) == fourSemitones);
                CHECK(bench.sendAll().empty());
            }
        }
    }
}

SCENARIO("A whole Patch is sent", "[RQ-PAT-004][RQ-MID-004][RQ-MID-006][DEC-MID-003]")
{
    GIVEN("a received Patch")
    {
        OpenBench bench;
        bench.receive(apr(Target::patch, 5));
        REQUIRE(bench.apply().size() == 1);

        WHEN("it is sent again")
        {
            const auto changes = bench.core.sendPatch();
            THEN("the same APR message leaves, and nothing is told")
            {
                REQUIRE(changes);
                CHECK(changes->empty());
                CHECK(bench.sendAll() == Messages{apr(Target::patch, 5)});
            }
        }
        WHEN("it is put in X-Fade mode with a bend range, other changes wait, and it is sent whole")
        {
            REQUIRE_FALSE(bench.core.chooseKeyMode(KeyMode::xFade).empty());
            REQUIRE_FALSE(bench.core.chooseBendRange(12).empty());
            bench.userSets(portamentoTime, 64);
            bench.userSets(cutoffA, 3);
            REQUIRE(bench.core.sendPatch());
            const auto messages = bench.sendAll();
            THEN("its APR message holds 33H and 34H, and only the change of the Tone leaves on its own")
            {
                auto expected = jx10::SoundMessage{addressOf(Target::patch, 0), jx10::Bytes(patchSize, 5)};
                expected.data[static_cast<std::size_t>(keyMode.number)] = 0;
                expected.data[static_cast<std::size_t>(portamentoTime.number)] = 64;
                expected.data[static_cast<std::size_t>(keyModeExtension.number)] = 1;
                expected.data[static_cast<std::size_t>(bendRangeExtension.number)] = 1;
                CHECK(messages == Messages{ipr(cutoffA, 3), jx10::encode(expected)});
            }
        }
        WHEN("33H changes while the whole Patch waits")
        {
            REQUIRE(bench.core.sendPatch());
            bench.userSets(keyModeExtension, 2);
            THEN("the APR message holds its new value, and nothing follows")
            {
                auto expected = jx10::SoundMessage{addressOf(Target::patch, 0), jx10::Bytes(patchSize, 5)};
                expected.data[static_cast<std::size_t>(keyModeExtension.number)] = 2;
                CHECK(bench.sendAll() == Messages{jx10::encode(expected)});
            }
        }
        WHEN("NRPN is chosen, or there is no output")
        {
            const bool isNrpn = GENERATE(true, false);
            if (isNrpn)
                (void)bench.core.chooseTransport(Transport::nrpn);
            else
                bench.core.stopOutput();
            const bool isSent = bench.core.sendPatch().has_value();
            bench.core.startOutput();
            THEN("the sending is refused")
            {
                CHECK_FALSE(isSent);
                CHECK(bench.sendAll().empty());
            }
        }
    }
}

SCENARIO("A Patch received without 33H and 34H is completed when it is sent", "[RQ-PAT-004][RQ-MID-006][RQ-SYX-004]")
{
    GIVEN("a Patch received with 51 data bytes, as in old files")
    {
        OpenBench bench;
        bench.receive(documentedPatchApr(5));
        REQUIRE(bench.apply().size() == 1);
        const auto completed = [](int keyModeValue, int bendRangeValue)
        {
            auto message = jx10::SoundMessage{addressOf(Target::patch, 0), jx10::Bytes(patchSize, 5)};
            message.data[static_cast<std::size_t>(keyModeExtension.number)] = static_cast<std::uint8_t>(keyModeValue);
            message.data[static_cast<std::size_t>(bendRangeExtension.number)] = static_cast<std::uint8_t>(bendRangeValue);
            return jx10::encode(message);
        };

        WHEN("it is sent")
        {
            const auto changes = bench.core.sendPatch();
            THEN("33H and 34H become 00H, which is told, and leave in the only message")
            {
                REQUIRE(changes);
                CHECK(*changes
                      == std::vector{SoundChange{Target::patch, Origin::user, {keyModeExtension.number, bendRangeExtension.number}}});
                CHECK(bench.core.value(keyModeExtension) == 0);
                CHECK(bench.core.value(bendRangeExtension) == 0);
                CHECK(bench.sendAll() == Messages{completed(0, 0)});
            }
        }
        WHEN("it is sent twice with 33H known before the first message leaves")
        {
            bench.userSets(keyModeExtension, 1);
            const auto changes = bench.core.sendPatch();
            REQUIRE(bench.core.sendPatch());
            THEN("the known value is kept, only 34H is told, and one message leaves")
            {
                REQUIRE(changes);
                CHECK(*changes == std::vector{SoundChange{Target::patch, Origin::user, {bendRangeExtension.number}}});
                CHECK(bench.sendAll() == Messages{completed(1, 0)});
            }
        }
        WHEN("it is sent, then the JX-10 gives its own Patch in 53 data bytes")
        {
            REQUIRE(bench.core.sendPatch());
            REQUIRE(bench.sendAll().size() == 1);
            bench.receive(completed(2, 1));
            REQUIRE(bench.apply().size() == 1);
            THEN("33H and 34H take its values, and nothing is sent back")
            {
                CHECK(bench.core.value(keyModeExtension) == 2);
                CHECK(bench.core.value(bendRangeExtension) == 1);
                CHECK(bench.core.value(portamentoTime) == 5);
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("the same old Patch is received again while the completed one waits")
        {
            REQUIRE(bench.core.sendPatch());
            bench.receive(documentedPatchApr(7));
            bench.apply();
            THEN("the completed Patch leaves, with all its values")
            {
                CHECK(bench.sendAll() == Messages{completed(0, 0)});
            }
        }
        WHEN("NRPN is chosen, so that the sending is refused")
        {
            (void)bench.core.chooseTransport(Transport::nrpn);
            THEN("33H and 34H stay unknown")
            {
                CHECK_FALSE(bench.core.sendPatch());
                CHECK(bench.core.value(keyModeExtension) == std::nullopt);
                CHECK(bench.core.value(bendRangeExtension) == std::nullopt);
            }
        }
    }
}

SCENARIO("A Patch is named", "[RQ-PAT-005]")
{
    GIVEN("a received Patch")
    {
        OpenBench bench;
        bench.receive(apr(Target::patch, 5));
        REQUIRE(bench.apply().size() == 1);

        WHEN("a name of 18 characters is given")
        {
            const std::string name = "EIGHTEEN CHARACTER";
            REQUIRE_FALSE(bench.core.setName(Target::patch, name).empty());
            THEN("each character is kept and sent")
            {
                Messages expected;
                for (int number = 0; const char character : name)
                {
                    CHECK(bench.core.value({Target::patch, number}) == character);
                    expected.push_back(ipr({Target::patch, number++}, character));
                }
                CHECK(bench.sendAll() == expected);
                CHECK(bench.core.value({Target::patch, 18}) == 5);
            }
        }
        WHEN("a name of 19 characters is given")
        {
            const auto changes = bench.core.setName(Target::patch, "NINETEEN CHARACTERS");
            THEN("it is refused and the earlier name is kept")
            {
                CHECK(changes.empty());
                CHECK(bench.core.value({Target::patch, 0}) == 5);
                CHECK(bench.sendAll().empty());
            }
        }
    }
}
