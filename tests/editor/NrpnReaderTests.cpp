// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/NrpnReader.hpp"
#include "jx10/ParameterSet.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <optional>
#include <variant>
#include <vector>

using namespace superjx;
using namespace superjx::editor;

namespace
{

constexpr int channel = 3;
constexpr int cutoffControl = 23;
constexpr int cutoffNumber = 0x22;
constexpr int unknownControl = 127;

/// Reader of the parameters of the JX-10, on one channel (RQ-STA-021).
struct Bench
{
    NrpnReader reader{jx10::ParameterSet::vecoven3()};

    /// Reads controllers, and gives what the last one makes (RQ-STA-021).
    NrpnReading read(const std::vector<ControllerValue>& controllers)
    {
        NrpnReading last;
        for (const auto& controller : controllers)
            last = reader.read(channel, controller);
        return last;
    }
};

/// Target of a value of controller 99; nothing for both Tones (RQ-MID-003).
std::optional<Target> target(int tone)
{
    if (tone == 2)
        return std::nullopt;
    return tone == 0 ? Target::toneA : Target::toneB;
}

} // namespace

SCENARIO("An NRPN message that names a Tone parameter is one change", "[RQ-MID-015][RQ-STA-021][RQ-MID-003][DEC-STA-009]")
{
    GIVEN("a reader")
    {
        Bench bench;
        WHEN("the number of \"LPF Cutoff\" arrives for a Tone or for both, in any order, then a value")
        {
            const bool isToneFirst = GENERATE(true, false);
            const int tone = GENERATE(0, 1, 2);
            const ControllerValue first = isToneFirst ? ControllerValue{99, tone} : ControllerValue{98, cutoffControl};
            const ControllerValue second = isToneFirst ? ControllerValue{98, cutoffControl} : ControllerValue{99, tone};
            CHECK(bench.read({first, second}) == NrpnReading{});
            const auto reading = bench.read({{6, 64}});
            THEN("it is the change of this parameter")
            {
                CHECK(reading == NrpnReading{NrpnChange{target(tone), cutoffNumber, 64}});
            }
            AND_WHEN("other values follow, with controllers that the JX-10 does not need")
            {
                CHECK(bench.read({{38, 5}}) == NrpnReading{});
                CHECK(bench.read({{96, 0}}) == NrpnReading{});
                CHECK(bench.read({{97, 0}}) == NrpnReading{});
                THEN("each value is a change of the same parameter")
                {
                    CHECK(std::get<NrpnChange>(bench.read({{6, 65}})).value == 65);
                    CHECK(std::get<NrpnChange>(bench.read({{6, 66}})).value == 66);
                }
            }
            AND_WHEN("only the control number changes")
            {
                THEN("the Tone is kept")
                {
                    CHECK(bench.read({{98, cutoffControl + 1}, {6, 1}}) == NrpnReading{NrpnChange{target(tone), 0x23, 1}});
                }
            }
        }
    }
}

SCENARIO("A number that is not that of a Tone parameter goes with each of its values", "[RQ-STA-021][DEC-STA-009]")
{
    GIVEN("a reader")
    {
        Bench bench;
        WHEN("a value arrives without a number")
        {
            const int data = GENERATE(6, 38, 96, 97);
            THEN("nothing comes out")
            {
                CHECK(bench.read({{data, 1}}) == NrpnReading{});
            }
        }
        WHEN("an RPN number, an NRPN number that is not described, or half a number arrives")
        {
            using Controllers = std::vector<ControllerValue>;
            const auto number = GENERATE(Controllers{{101, 0}, {100, 1}}, Controllers{{99, 0}, {98, unknownControl}},
                                         Controllers{{99, 3}, {98, cutoffControl}}, Controllers{{98, cutoffControl}},
                                         Controllers{{99, 1}}, Controllers{{100, 0}});
            CHECK(bench.read(number) == NrpnReading{});
            THEN("it comes out before each value, and never alone")
            {
                for (const ControllerValue data : {ControllerValue{6, 2}, ControllerValue{38, 3}, ControllerValue{6, 4}, ControllerValue{96, 0}})
                {
                    auto expected = number;
                    expected.push_back(data);
                    CHECK(bench.read({data}) == NrpnReading{expected});
                }
            }
        }
        WHEN("an RPN number follows that of a Tone parameter")
        {
            (void)bench.read({{99, 0}, {98, cutoffControl}, {6, 64}, {101, 0}, {100, 0}});
            THEN("the next value is that of the RPN number")
            {
                CHECK(bench.read({{6, 12}}) == NrpnReading{std::vector<ControllerValue>{{101, 0}, {100, 0}, {6, 12}}});
            }
            AND_WHEN("half an NRPN number follows")
            {
                THEN("the earlier half is forgotten")
                {
                    CHECK(bench.read({{98, cutoffControl}, {6, 1}})
                          == NrpnReading{std::vector<ControllerValue>{{98, cutoffControl}, {6, 1}}});
                }
            }
        }
    }
}

SCENARIO("A number belongs to its channel, until the port is opened again", "[RQ-STA-021][DEC-STA-009]")
{
    GIVEN("a number received on a channel")
    {
        Bench bench;
        (void)bench.read({{99, 0}, {98, cutoffControl}});
        THEN("another channel does not have it")
        {
            CHECK(bench.reader.read(channel + 1, {6, 64}) == NrpnReading{});
            CHECK(std::holds_alternative<NrpnChange>(bench.read({{6, 64}})));
        }
        THEN("a reader that starts again does not have it")
        {
            bench.reader.restart();
            CHECK(bench.read({{6, 64}}) == NrpnReading{});
        }
    }
    GIVEN("the controllers of a MIDI message")
    {
        THEN("those of a number or of its values alone are for the reader")
        {
            for (int number = 0; number < 128; ++number)
                CHECK(NrpnReader::reads(number) == (number == 6 || number == 38 || (number >= 96 && number <= 101)));
        }
    }
}
