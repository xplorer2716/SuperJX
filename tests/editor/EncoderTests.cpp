// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/Encoder.hpp"

#include <catch2/catch_test_macros.hpp>

#include <vector>

using namespace superjx;
using namespace superjx::editor;

namespace
{

using Messages = std::vector<midi::Bytes>;

constexpr int cutoff = 0x22;
constexpr int undescribedNumber = 0x17;
constexpr int portamentoTime = 0x16;

} // namespace

SCENARIO("The NRPN encoder writes three controllers", "[RQ-MID-002][RQ-MID-003][RQ-TON-001][DEC-MID-005]")
{
    const NrpnEncoder encoder{jx10::ParameterSet::vecoven3()};

    GIVEN("the value 64 of \"LPF Cutoff\", whose control number is 23")
    {
        THEN("controllers 99, 98 and 6 hold 0, 23 and 64 for Tone A, and 1, 23 and 64 for Tone B")
        {
            CHECK(encoder.encode({Target::toneA, cutoff}, 64, 0) == Messages{{0xB0, 99, 0}, {0xB0, 98, 23}, {0xB0, 6, 64}});
            CHECK(encoder.encode({Target::toneB, cutoff}, 64, 0) == Messages{{0xB0, 99, 1}, {0xB0, 98, 23}, {0xB0, 6, 64}});
        }
        THEN("the three messages carry the channel")
        {
            CHECK(encoder.encode({Target::toneA, cutoff}, 127, 15) == Messages{{0xBF, 99, 0}, {0xBF, 98, 23}, {0xBF, 6, 127}});
        }
    }
}

SCENARIO("The SysEx encoder writes one message", "[RQ-MID-002][RQ-TON-001][RQ-SYX-001][DEC-MID-005]")
{
    const SysExEncoder encoder;

    GIVEN("a value of each part of the sound")
    {
        THEN("the message holds the channel, the level, the group, the number and the value")
        {
            CHECK(encoder.encode({Target::toneA, cutoff}, 64, 0)
                  == Messages{{0xF0, 0x41, 0x36, 0x00, 0x24, 0x20, 0x01, 0x22, 0x40, 0xF7}});
            CHECK(encoder.encode({Target::toneB, cutoff}, 64, 2)
                  == Messages{{0xF0, 0x41, 0x36, 0x02, 0x24, 0x20, 0x02, 0x22, 0x40, 0xF7}});
            CHECK(encoder.encode({Target::patch, portamentoTime}, 64, 0)
                  == Messages{{0xF0, 0x41, 0x36, 0x00, 0x24, 0x30, 0x01, 0x16, 0x40, 0xF7}});
        }
    }
}

SCENARIO("Each encoder tells what it cannot send, and why", "[RQ-MID-004][DEC-MID-005]")
{
    const SysExEncoder sysEx;
    const NrpnEncoder nrpn{jx10::ParameterSet::vecoven3()};

    GIVEN("a Tone parameter")
    {
        THEN("both encoders can send it")
        {
            CHECK(sysEx.unavailability({Target::toneB, cutoff}) == std::nullopt);
            CHECK(nrpn.unavailability({Target::toneB, cutoff}) == std::nullopt);
        }
    }
    GIVEN("a Patch parameter, and a character of the Patch name")
    {
        THEN("only SysEx can send them, since NRPN reaches no Patch")
        {
            for (const int number : {portamentoTime, 0})
            {
                CHECK(sysEx.unavailability({Target::patch, number}) == std::nullopt);
                CHECK(nrpn.unavailability({Target::patch, number}) == Unavailability::patchByNrpn);
            }
        }
    }
    GIVEN("a character of a Tone name, and an undescribed byte of a Tone")
    {
        THEN("only SysEx can send them, since they have no NRPN number")
        {
            for (const int number : {0, undescribedNumber})
            {
                CHECK(sysEx.unavailability({Target::toneA, number}) == std::nullopt);
                CHECK(nrpn.unavailability({Target::toneA, number}) == Unavailability::noNrpnNumber);
            }
        }
    }
}

SCENARIO("Each encoder tells what it can send for a whole sound and for both Tones", "[RQ-MID-004][RQ-TON-002][RQ-TON-003][DEC-MID-005]")
{
    const SysExEncoder sysEx;
    const NrpnEncoder nrpn{jx10::ParameterSet::vecoven3()};

    GIVEN("a whole sound")
    {
        THEN("only SysEx can send it")
        {
            CHECK(sysEx.wholeUnavailability() == std::nullopt);
            CHECK(nrpn.wholeUnavailability() == Unavailability::wholeByNrpn);
        }
    }
    GIVEN("a value for both Tones")
    {
        THEN("only NRPN has a message for it, if the number is a parameter")
        {
            CHECK(sysEx.encodeForBothTones(cutoff, 64, 0).empty());
            CHECK(nrpn.encodeForBothTones(cutoff, 64, 1) == Messages{{0xB1, 99, 2}, {0xB1, 98, 23}, {0xB1, 6, 64}});
            CHECK(nrpn.encodeForBothTones(undescribedNumber, 64, 0).empty());
        }
    }
}
