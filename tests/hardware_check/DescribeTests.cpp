// SPDX-License-Identifier: AGPL-3.0-or-later
#include "hardware_check/Describe.hpp"
#include "jx10/SysEx.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>

using namespace superjx;
using namespace superjx::hardware_check;

namespace
{

/// Meaning with the descriptions of the Vecoven 3.x ROM (RQ-MID-007).
std::string meaning(const jx10::Bytes& bytes)
{
    return describe(bytes, jx10::ParameterSet::vecoven3());
}

} // namespace

SCENARIO("Bytes are written in hexadecimal", "[RQ-MID-007]")
{
    GIVEN("no byte, then three")
    {
        THEN("each one has two digits")
        {
            CHECK(hexOf(jx10::Bytes{}).empty());
            CHECK(hexOf(jx10::Bytes{0xF0, 0x04, 0x7F}) == "F0 04 7F");
        }
    }
}

SCENARIO("The messages of the JX-10 are explained", "[RQ-MID-007][RQ-SYX-002][RQ-SYX-003][RQ-SYX-004]")
{
    GIVEN("one message of each kind")
    {
        THEN("an IPR message gives its target, its channel and each value")
        {
            CHECK(meaning({0xF0, 0x41, 0x36, 0x00, 0x24, 0x20, 0x01, 0x22, 0x40, 0xF7})
                  == "IPR, Tone A (Upper), channel 1: LPF Cutoff = 64 (shown as 50)");
            CHECK(meaning({0xF0, 0x41, 0x36, 0x0F, 0x24, 0x20, 0x02, 0x22, 0x7F, 0x0A, 0x20, 0xF7})
                  == "IPR, Tone B (Lower), channel 16: LPF Cutoff = 127 (shown as 99), number 0AH = 32");
        }
        THEN("an APR message gives its target and its channel")
        {
            const auto tone = jx10::encode(jx10::SoundMessage{{2, jx10::Level::tone, jx10::Group::lower}, jx10::Bytes(59, 0)});
            const auto patch = jx10::encode(jx10::SoundMessage{{2, jx10::Level::patch, jx10::Group::upper}, jx10::Bytes(53, 0)});
            CHECK(meaning(tone) == "APR (whole sound), Tone B (Lower), channel 3");
            CHECK(meaning(patch) == "APR (whole sound), Patch, channel 3");
        }
        THEN("a program change and a bulk dump are named")
        {
            CHECK(meaning(jx10::encode(jx10::ProgramMessage{{0, jx10::Level::patch, jx10::Group::upper}, 5}))
                  == "PGR (program change), Patch, channel 1: number 5 counted from 0");
            CHECK(meaning(jx10::encode(jx10::BulkToneMessage{0, jx10::Memory::internal, 3, jx10::Bytes(59, 0)}))
                  == "BLD (bulk dump of one Tone), channel 1");
        }
        THEN("a control change gives its controller, its value and its channel")
        {
            CHECK(meaning({0xB1, 98, 23}) == "controller 98 = 23, channel 2");
        }
        THEN("any other message is not from the editing of the JX-10")
        {
            CHECK(meaning({0x90, 60, 100}) == "other MIDI message");
            CHECK(meaning({0xF0, 0x7E, 0x00, 0xF7}) == "other MIDI message");
            CHECK(meaning({}) == "other MIDI message");
        }
    }
}

SCENARIO("Targets and values are named as on the JX-10", "[RQ-MID-007]")
{
    GIVEN("the three targets and a parameter")
    {
        THEN("each one has its name")
        {
            CHECK(nameOf(editor::Target::toneA) == "Tone A (Upper)");
            CHECK(nameOf(editor::Target::toneB) == "Tone B (Lower)");
            CHECK(nameOf(editor::Target::patch) == "Patch");
            CHECK(valueText(*jx10::ParameterSet::vecoven3().find("tone.vcf.cutoff"), 0) == "LPF Cutoff = 0 (shown as 00)");
        }
    }
}
