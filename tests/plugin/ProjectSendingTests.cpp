// SPDX-License-Identifier: AGPL-3.0-or-later
#include "HostBench.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <string>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::plugin;
using namespace superjx::tests;

namespace
{

constexpr int soundByte = 5;
constexpr std::size_t messageCount = 3;

/// Text of a project whose bytes are all equal, set to an output (RQ-DAW-006).
std::string projectWith(const midi::PortInfo& output, Transport transport = Transport::sysEx)
{
    HostBench bench;
    bench.ports.addOutput({"other", "Other"});
    bench.relay.choosePort(PortDirection::input, hostInput.identifier);
    for (const auto target : {Target::patch, Target::toneA, Target::toneB})
        bench.receive(apr(target, soundByte));
    bench.relay.applySettings({std::nullopt, output, 1, transport, midi::defaultDelay});
    return bench.relay.projectText();
}

/// Messages of this project, in their order (RQ-DAW-008).
std::vector<midi::Bytes> projectMessages()
{
    return {apr(Target::patch, soundByte), apr(Target::toneA, soundByte), apr(Target::toneB, soundByte)};
}

} // namespace

SCENARIO("A reloaded project is sent to the JX-10", "[RQ-DAW-007][RQ-DAW-008][RQ-DAW-009][DEC-DAW-009]")
{
    GIVEN("a project set to an output, by its identifier or by its name only")
    {
        const auto saved = GENERATE(hostOutput, midi::PortInfo{"earlier-identifier", hostOutput.name});
        const auto text = projectWith(saved);
        WHEN("a new plugin loads it")
        {
            HostBench bench;
            REQUIRE(bench.relay.loadProject(text));
            THEN("the three messages of the sound leave, then a change made afterwards")
            {
                REQUIRE(bench.ports.waitUntilSent(hostOutput.identifier, messageCount, timeLimit));
                REQUIRE(bench.relay.session().change(resonanceB, 1, Origin::user));
                REQUIRE(bench.ports.waitUntilSent(hostOutput.identifier, messageCount + 1, timeLimit));
                auto expected = projectMessages();
                expected.push_back(ipr(resonanceB, 1));
                CHECK(bench.ports.sent(hostOutput.identifier) == expected);
                CHECK_FALSE(bench.relay.unsentSound());
            }
        }
    }
}

SCENARIO("A project with NRPN is loaded without being sent", "[RQ-DAW-008][RQ-DAW-017][RQ-GUI-021][RQ-MID-004][DEC-GUI-007]")
{
    GIVEN("a project with NRPN whose output opens")
    {
        const auto text = projectWith(hostOutput, Transport::nrpn);
        HostBench bench;
        REQUIRE(bench.relay.loadProject(text));
        THEN("the sound is complete, and the user is told that it needs SysEx")
        {
            CHECK(bench.relay.session().value(resonanceB) == soundByte);
            CHECK(bench.relay.unsentSound() == UnsentSound{});
            CHECK(bench.relay.isSendingBlocked());
            CHECK_FALSE(bench.relay.sendSound());
        }
        WHEN("SysEx is chosen, a value is changed, then the sound is asked for")
        {
            bench.relay.chooseTransport(Transport::sysEx);
            const bool isStillBlocked = bench.relay.isSendingBlocked();
            const bool isStillUnsent = bench.relay.unsentSound().has_value();
            REQUIRE(bench.relay.session().change(resonanceB, 1, Origin::user));
            REQUIRE(bench.ports.waitUntilSent(hostOutput.identifier, 1, timeLimit));
            REQUIRE(bench.relay.sendSound());
            REQUIRE(bench.ports.waitUntilSent(hostOutput.identifier, 1 + messageCount, timeLimit));
            THEN("the sound left at the request only")
            {
                CHECK_FALSE(isStillBlocked);
                CHECK(isStillUnsent);
                CHECK(bench.ports.sent(hostOutput.identifier).front() == ipr(resonanceB, 1));
                CHECK_FALSE(bench.relay.unsentSound());
            }
        }
    }
    GIVEN("a project with NRPN whose output is missing")
    {
        HostBench bench;
        REQUIRE(bench.relay.loadProject(projectWith({"gone", "Gone"}, Transport::nrpn)));
        THEN("the port is the reason, and NRPN blocks nothing")
        {
            CHECK(bench.relay.unsentSound() == UnsentSound{midi::PortFailure{{"gone", "Gone"}, midi::FailureReason::notFound}});
            CHECK_FALSE(bench.relay.isSendingBlocked());
        }
    }
}

SCENARIO("A project whose output cannot be opened keeps its sound", "[RQ-DAW-011][RQ-DAW-017]")
{
    GIVEN("a project whose output refuses to open")
    {
        const auto text = projectWith(hostOutput);
        HostBench bench;
        bench.ports.refuseOutput(hostOutput.identifier, midi::FailureReason::refused);

        WHEN("it is loaded")
        {
            REQUIRE(bench.relay.loadProject(text));
            THEN("the sound is complete, and the port and the reason are kept")
            {
                CHECK(bench.relay.session().value(resonanceB) == soundByte);
                CHECK(bench.relay.unsentSound() == UnsentSound{midi::PortFailure{hostOutput, midi::FailureReason::refused}});
                CHECK_FALSE(bench.relay.sendSound());
                CHECK(bench.relay.unsentSound());
            }
        }
        WHEN("it is loaded, the output is chosen once available, then the sound is sent on request")
        {
            REQUIRE(bench.relay.loadProject(text));
            bench.ports.removeOutput(hostOutput.identifier);
            const midi::PortInfo other{"out-2", "JX-10 OUT 2"};
            bench.ports.addOutput(other);
            bench.relay.choosePort(PortDirection::output, other.identifier);
            REQUIRE(bench.relay.session().change(cutoffA, 9, Origin::user));
            REQUIRE(bench.ports.waitUntilSent(other.identifier, 1, timeLimit));
            const bool isKept = bench.relay.unsentSound().has_value();
            REQUIRE(bench.relay.sendSound());
            THEN("nothing left before the request, and the reason is then forgotten")
            {
                CHECK(isKept);
                CHECK_FALSE(bench.relay.unsentSound());
                REQUIRE(bench.ports.waitUntilSent(other.identifier, 1 + messageCount, timeLimit));
                const auto sent = bench.ports.sent(other.identifier);
                CHECK(sent[0] == ipr(cutoffA, 9));
                CHECK(sent[1] == apr(Target::patch, soundByte));
                CHECK(sent[3] == apr(Target::toneB, soundByte));
            }
        }
    }
    GIVEN("a project whose output is missing")
    {
        const auto text = projectWith({"gone", "Gone"});
        HostBench bench;
        REQUIRE(bench.relay.loadProject(text));
        THEN("the missing port is named")
        {
            CHECK(bench.relay.unsentSound() == UnsentSound{midi::PortFailure{{"gone", "Gone"}, midi::FailureReason::notFound}});
        }
    }
    GIVEN("a project without an output")
    {
        HostBench bench;
        REQUIRE(bench.relay.loadProject(HostBench().relay.projectText()));
        THEN("there is nothing to report")
        {
            CHECK_FALSE(bench.relay.unsentSound());
        }
    }
}

SCENARIO("Two plugins do not share an output", "[RQ-DAW-013][DEC-DAW-008]")
{
    GIVEN("two plugins and one output")
    {
        const auto text = projectWith(hostOutput);
        HostBench first;
        SessionRelay second{jx10::ParameterSet::vecoven3(), first.ports};
        WHEN("both reload a project set to it")
        {
            REQUIRE(first.relay.loadProject(text));
            REQUIRE(second.loadProject(text));
            REQUIRE(first.ports.waitUntilSent(hostOutput.identifier, messageCount, timeLimit));
            THEN("only the first one sends, and the second one says that the output is in use")
            {
                REQUIRE(first.relay.session().change(resonanceB, 1, Origin::user));
                REQUIRE(first.ports.waitUntilSent(hostOutput.identifier, messageCount + 1, timeLimit));
                auto expected = projectMessages();
                expected.push_back(ipr(resonanceB, 1));
                CHECK(first.ports.sent(hostOutput.identifier) == expected);
                CHECK(second.session().value(resonanceB) == soundByte);
                CHECK(second.unsentSound() == UnsentSound{midi::PortFailure{hostOutput, midi::FailureReason::alreadyUsed}});
            }
            THEN("the second one can open it once the first one has left it")
            {
                first.relay.closePort(PortDirection::output);
                second.choosePort(PortDirection::output, hostOutput.identifier);
                CHECK(second.portState(PortDirection::output).status == PortStatus::open);
            }
        }
    }
}

SCENARIO("Nothing is sent without a project", "[RQ-DAW-010]")
{
    GIVEN("a new plugin, or the standalone program at its start")
    {
        HostBench bench;
        if (GENERATE(false, true))
            bench.relay.choosePort(PortDirection::output, hostOutput.identifier);
        else
            bench.relay.applySettings({hostInput, hostOutput, 1, Transport::sysEx, midi::defaultDelay});
        WHEN("the first change is made")
        {
            REQUIRE(bench.relay.session().change(resonanceB, 1, Origin::user));
            REQUIRE(bench.ports.waitUntilSent(hostOutput.identifier, 1, timeLimit));
            THEN("its message is the first one")
            {
                CHECK(bench.ports.sent(hostOutput.identifier) == std::vector<midi::Bytes>{ipr(resonanceB, 1)});
            }
        }
    }
}
