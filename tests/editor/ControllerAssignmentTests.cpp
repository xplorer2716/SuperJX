// SPDX-License-Identifier: AGPL-3.0-or-later
#include "CoreBench.hpp"
#include "editor/SoundChoices.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <string>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::tests;

namespace
{

using Messages = std::vector<midi::Bytes>;

constexpr ParameterId cutoffB{Target::toneB, cutoffA.number};

/// Core with an output, a controller input and assigned controllers (RQ-STA-007).
struct AssignedBench : OpenBench
{
    std::uint64_t controllerOpening = core.startController();

    /// Assigns controllers to choices, by their identifiers (RQ-STA-009).
    void assign(const std::vector<std::pair<std::string, int>>& wanted)
    {
        const auto all = soundChoices(jx10::ParameterSet::vecoven3());
        std::vector<ControllerAssignment> assignments;
        for (const auto& [identifier, controller] : wanted)
            assignments.push_back({*std::ranges::find(all, identifier, &SoundChoice::identifier), controller});
        core.assignControllers(std::move(assignments));
    }

    /// Receives a controller, without applying it (RQ-STA-007).
    void turn(int controller, int value)
    {
        core.receiveController(controllerOpening,
                               midi::Bytes{0xB0, static_cast<std::uint8_t>(controller), static_cast<std::uint8_t>(value)});
    }
};

} // namespace

SCENARIO("An assigned controller changes its parameters as the user does", "[RQ-STA-007][RQ-STA-009][DEC-STA-010]")
{
    GIVEN("controller 20 assigned to \"LPF Cutoff\" of Tone A")
    {
        AssignedBench bench;
        bench.assign({{"a.tone.vcf.cutoff", 20}});
        WHEN("it arrives with the value 64")
        {
            bench.turn(20, 64);
            const auto changes = bench.apply();
            THEN("the parameter becomes 64, one IPR message leaves and the controller does not")
            {
                CHECK(changes == std::vector<SoundChange>{{Target::toneA, Origin::user, {cutoffA.number}}});
                CHECK(bench.core.value(cutoffA) == 64);
                CHECK(bench.sendAll() == Messages{ipr(cutoffA, 64)});
            }
        }
        WHEN("it arrives with the A+B link on")
        {
            bench.core.setLink(true);
            bench.turn(20, 64);
            (void)bench.apply();
            THEN("both Tones follow")
            {
                CHECK(bench.core.value(cutoffB) == 64);
            }
        }
        WHEN("it arrives 100 times during one delay")
        {
            bench.turn(20, 1);
            (void)bench.apply();
            (void)bench.startSending();
            for (int value = 2; value <= 100; ++value)
            {
                bench.turn(20, value);
                (void)bench.apply();
            }
            bench.endSending();
            THEN("one more message leaves, with the last value")
            {
                CHECK(bench.sendAll() == Messages{ipr(cutoffA, 100)});
            }
        }
        WHEN("another controller arrives")
        {
            bench.turn(21, 64);
            THEN("it is played")
            {
                CHECK(bench.apply().empty());
                CHECK(bench.sendAll() == Messages{{0xB0, 21, 64}});
            }
        }
        WHEN("the assignments are removed")
        {
            bench.assign({});
            bench.turn(20, 64);
            THEN("it is played, and changes nothing")
            {
                CHECK(bench.apply().empty());
                CHECK(bench.sendAll() == Messages{{0xB0, 20, 64}});
                CHECK(bench.core.value(cutoffA) == startingCutoff);
            }
        }
    }
    GIVEN("controller 20 assigned to the Resonance of both Tones, then of B only")
    {
        AssignedBench bench;
        bench.assign({{"a.tone.vcf.resonance", 20}, {"b.tone.vcf.resonance", 20}});
        bench.turn(20, 64);
        (void)bench.apply();
        CHECK(bench.core.value(resonanceA) == 64);
        CHECK(bench.core.value(resonanceB) == 64);
        bench.assign({{"b.tone.vcf.resonance", 20}});
        bench.turn(20, 65);
        (void)bench.apply();
        THEN("the second one still follows it")
        {
            CHECK(bench.core.value(resonanceA) == 64);
            CHECK(bench.core.value(resonanceB) == 65);
        }
    }
    GIVEN("controllers of an NRPN number, and the key mode, assigned")
    {
        AssignedBench bench;
        bench.assign({{"a.tone.vcf.cutoff", 6}, {"patch.common.keyMode", 99}});
        bench.turn(99, 127);
        bench.turn(98, 23);
        bench.turn(6, 64);
        (void)bench.apply();
        THEN("the assignment comes first, and the two values of the key mode leave")
        {
            CHECK(bench.core.value({Target::patch, 0x33}) == 2);
            CHECK(bench.core.value(cutoffA) == 64);
            CHECK(bench.sendAll().size() == 3);
        }
    }
}

SCENARIO("The pointer comes before a controller", "[RQ-STA-010]")
{
    GIVEN("controller 20 assigned to \"LPF Cutoff\" of Tone A, that the user holds in Tone A, or in Tone B with the link on")
    {
        AssignedBench bench;
        bench.assign({{"a.tone.vcf.cutoff", 20}, {"a.tone.vcf.resonance", 20}});
        const bool isLinked = GENERATE(false, true);
        bench.core.setLink(isLinked);
        bench.core.holdParameter(isLinked ? cutoffB : cutoffA);
        bench.turn(20, 64);
        (void)bench.apply();
        THEN("its value is kept, and the other parameter follows")
        {
            CHECK(bench.core.value(cutoffA) == startingCutoff);
            CHECK(bench.core.value(resonanceA) == 64);
        }
        WHEN("the user releases it")
        {
            bench.core.holdParameter(std::nullopt);
            bench.turn(20, 65);
            (void)bench.apply();
            THEN("it follows the controller")
            {
                CHECK(bench.core.value(cutoffA) == 65);
            }
        }
    }
    GIVEN("the same parameter held in the other Tone, without the link")
    {
        AssignedBench bench;
        bench.assign({{"a.tone.vcf.cutoff", 20}});
        bench.core.holdParameter(cutoffB);
        bench.turn(20, 64);
        (void)bench.apply();
        THEN("the controller is followed")
        {
            CHECK(bench.core.value(cutoffA) == 64);
        }
    }
}
