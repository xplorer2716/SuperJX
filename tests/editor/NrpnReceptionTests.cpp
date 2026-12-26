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

constexpr ParameterId cutoffB{Target::toneB, cutoffA.number};

/// Receives the three controllers of a change of "LPF Cutoff" (RQ-MID-015, FACT-HWT-008).
void receiveNrpn(Bench& bench, int tone, int value, int channel = 0)
{
    const auto status = static_cast<std::uint8_t>(0xB0 | channel);
    for (const auto& [number, data] : {std::pair{99, tone}, {98, 23}, {6, value}})
        bench.receive({status, static_cast<std::uint8_t>(number), static_cast<std::uint8_t>(data)});
}

} // namespace

SCENARIO("A change made on the JX-10 is followed by NRPN alone", "[RQ-MID-015][RQ-MID-008]")
{
    GIVEN("a session with an open output, and SysEx or NRPN chosen")
    {
        OpenBench bench;
        (void)bench.core.chooseTransport(GENERATE(Transport::sysEx, Transport::nrpn));
        WHEN("\"LPF Cutoff\" of Tone B arrives by NRPN on the control channel")
        {
            receiveNrpn(bench, 1, 64);
            const auto changes = bench.apply();
            THEN("it changes, one notification is given and nothing is sent")
            {
                CHECK(changes == std::vector<SoundChange>{{Target::toneB, Origin::synth, {cutoffB.number}}});
                CHECK(bench.core.value(cutoffB) == 64);
                CHECK(bench.core.value(cutoffA) == startingCutoff);
                CHECK(bench.sendAll().empty());
            }
        }
        WHEN("it arrives for both Tones")
        {
            receiveNrpn(bench, 2, 64);
            THEN("both change, with one notification each")
            {
                CHECK(bench.apply().size() == 2);
                CHECK(bench.core.value(cutoffA) == 64);
                CHECK(bench.core.value(cutoffB) == 64);
            }
        }
        WHEN("it arrives on another channel, or with a number that is not described")
        {
            receiveNrpn(bench, 1, 64, 1);
            receiveNrpn(bench, 5, 64);
            THEN("nothing changes")
            {
                CHECK(bench.apply().empty());
                CHECK(bench.core.value(cutoffB) == startingCutoff);
            }
        }
    }
}

SCENARIO("A step sent by IPR then by NRPN is told once", "[RQ-MID-015][RQ-MID-007]")
{
    GIVEN("a session")
    {
        OpenBench bench;
        WHEN("two steps arrive as the JX-10 sends them")
        {
            for (const int value : {10, 11})
            {
                bench.receive(ipr(cutoffA, value));
                receiveNrpn(bench, 0, value);
            }
            std::vector<int> told;
            for (auto count = bench.core.startDispatch(); count > 0; --count)
                if (!bench.core.applyNext().empty())
                    told.push_back(*bench.core.value(cutoffA));
            THEN("each value is told once, in their order")
            {
                CHECK(told == std::vector{10, 11});
            }
        }
        WHEN("a value of the user waits while an NRPN change arrives")
        {
            bench.userSets(cutoffA, 60);
            receiveNrpn(bench, 0, 90);
            THEN("the value of the user is kept and sent")
            {
                CHECK(bench.apply().empty());
                CHECK(bench.sendAll() == std::vector<midi::Bytes>{ipr(cutoffA, 60)});
            }
        }
        WHEN("the input is changed between the number and the value")
        {
            bench.receive({0xB0, 99, 0});
            bench.receive({0xB0, 98, 23});
            bench.inputOpening = bench.core.changeInput();
            bench.receive({0xB0, 6, 64});
            THEN("the value names nothing")
            {
                CHECK(bench.apply().empty());
            }
        }
    }
}
