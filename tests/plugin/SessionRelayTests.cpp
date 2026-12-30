// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PendingMessages.hpp"
#include "editor/SoundMessages.hpp"
#include "midi/SimulatedPorts.hpp"
#include "plugin/SessionRelay.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <chrono>
#include <memory>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::plugin;
using namespace superjx::tests;

namespace
{

const midi::PortInfo input{"in-1", "JX-10 IN"};
const midi::PortInfo output{"out-1", "JX-10 OUT"};

constexpr int newValue = 64;
constexpr int otherChannel = 5;
constexpr int unknownChannel = 17;

/// Listener that records what it is told (RQ-MID-007, RQ-GUI-012).
class Recorder final : public RelayListener
{
public:
    // RQ-MID-007
    void soundChanged(const SoundChange& change) override { changes.push_back(change); }

    // RQ-GUI-012
    void connectionChanged() override { ++connectionCalls; }

    std::vector<SoundChange> changes;
    int connectionCalls = 0;
};

/// Relay with simulated ports and the message thread of JUCE (RQ-MID-012).
struct Bench
{
    const juce::ScopedJuceInitialiser_GUI gui;
    midi::SimulatedPorts ports;
    Recorder recorder;
    std::unique_ptr<SessionRelay> relay;

    /// Adds one port on each side (RQ-MID-012).
    Bench()
    {
        ports.addInput(input);
        ports.addOutput(output);
        relay = std::make_unique<SessionRelay>(jx10::ParameterSet::vecoven3(), ports);
    }
};

} // namespace

SCENARIO("A received change reaches the window on the message thread", "[RQ-MID-007][RQ-MID-012][DEC-GUI-002]")
{
    GIVEN("a relay with an open input and a listener")
    {
        Bench bench;
        bench.relay->choosePort(PortDirection::input, input.identifier);
        bench.relay->setListener(&bench.recorder);

        WHEN("two changes arrive")
        {
            REQUIRE(bench.ports.receive(input.identifier, ipr(resonanceB, 1)));
            REQUIRE(bench.ports.receive(input.identifier, ipr(resonanceB, newValue)));
            const bool wasToldAtOnce = !bench.recorder.changes.empty();
            runPendingMessages();

            THEN("the listener is told once for each, later, and the session holds the last value")
            {
                const SoundChange told{Target::toneB, Origin::synth, {resonanceB.number}};
                CHECK_FALSE(wasToldAtOnce);
                CHECK(bench.recorder.changes == std::vector{told, told});
                CHECK(bench.relay->session().value(resonanceB) == newValue);
            }
        }

        WHEN("a change arrives while there is no listener any more")
        {
            bench.relay->setListener(nullptr);
            REQUIRE(bench.ports.receive(input.identifier, ipr(resonanceB, newValue)));
            runPendingMessages();

            THEN("the session holds the value, and the earlier listener is not told")
            {
                CHECK(bench.recorder.changes.empty());
                CHECK(bench.relay->session().value(resonanceB) == newValue);
            }
        }

        WHEN("the relay is destroyed while a change waits")
        {
            REQUIRE(bench.ports.receive(input.identifier, ipr(resonanceB, newValue)));
            bench.relay.reset();
            runPendingMessages();

            THEN("nothing is told, and the port is closed")
            {
                CHECK(bench.recorder.changes.empty());
                CHECK_FALSE(bench.ports.isInputOpen(input.identifier));
            }
        }
    }
}

SCENARIO("A change of the user is told at once", "[RQ-MID-007][DEC-GUI-002]")
{
    GIVEN("a relay with a listener and no port")
    {
        Bench bench;
        bench.relay->setListener(&bench.recorder);

        WHEN("the user changes a value")
        {
            REQUIRE(bench.relay->session().change(resonanceA, newValue, Origin::user));
            THEN("the listener is told")
            {
                CHECK(bench.recorder.changes == std::vector<SoundChange>{{Target::toneA, Origin::user, {resonanceA.number}}});
            }
        }
    }
}

SCENARIO("The state of each port is known at any time", "[RQ-GUI-012][RQ-MID-010][DEC-GUI-002]")
{
    GIVEN("a relay without a chosen port")
    {
        Bench bench;
        const auto direction = GENERATE(PortDirection::input, PortDirection::output);
        const auto otherDirection = direction == PortDirection::input ? PortDirection::output : PortDirection::input;
        const auto& port = direction == PortDirection::input ? input : output;
        const auto remove = [&]
        {
            if (direction == PortDirection::input)
                bench.ports.removeInput(port.identifier);
            else
                bench.ports.removeOutput(port.identifier);
        };

        THEN("both ports are not chosen, and the list of the system is given")
        {
            CHECK(bench.relay->portState(direction) == PortState{});
            CHECK(bench.relay->availablePorts(direction) == std::vector{port});
        }

        WHEN("a port is chosen")
        {
            bench.relay->setListener(&bench.recorder);
            bench.relay->choosePort(direction, port.identifier);
            THEN("it is open with its name, the listener is told once, and the other side does not change")
            {
                CHECK(bench.relay->portState(direction) == PortState{PortStatus::open, port});
                CHECK(bench.relay->portState(otherDirection) == PortState{});
                CHECK(bench.recorder.connectionCalls == 1);
            }
            AND_WHEN("it is closed")
            {
                bench.relay->closePort(direction);
                THEN("it is not chosen any more, and the listener is told once more")
                {
                    CHECK(bench.relay->portState(direction) == PortState{});
                    CHECK(bench.recorder.connectionCalls == 2);
                }
            }
        }

        WHEN("an open port disappears while there is no listener")
        {
            bench.relay->choosePort(direction, port.identifier);
            remove();
            bench.relay->setListener(&bench.recorder);
            THEN("the failure is still known, with the name of the port")
            {
                CHECK(bench.relay->portState(direction) == PortState{PortStatus::failed, port});
                CHECK(bench.relay->portState(otherDirection) == PortState{});
            }
            AND_WHEN("the side is closed")
            {
                bench.relay->closePort(direction);
                THEN("the failure is forgotten")
                {
                    CHECK(bench.relay->portState(direction) == PortState{});
                }
            }
        }

        WHEN("a port refuses to open")
        {
            bench.relay->setListener(&bench.recorder);
            if (direction == PortDirection::input)
                bench.ports.refuseInput(port.identifier, midi::FailureReason::refused);
            else
                bench.ports.refuseOutput(port.identifier, midi::FailureReason::refused);
            bench.relay->choosePort(direction, port.identifier);
            THEN("it has failed, and the listener is told once")
            {
                CHECK(bench.relay->portState(direction) == PortState{PortStatus::failed, port});
                CHECK(bench.recorder.connectionCalls == 1);
            }
        }
    }
}

SCENARIO("The window is told of the channel and of the transport", "[RQ-MID-001][RQ-MID-002][RQ-GUI-012]")
{
    GIVEN("a relay with a listener")
    {
        Bench bench;
        bench.relay->setListener(&bench.recorder);

        WHEN("another channel and another transport are chosen")
        {
            const bool isAccepted = bench.relay->chooseChannel(otherChannel);
            bench.relay->chooseTransport(Transport::nrpn);
            THEN("the session uses them, and the listener is told for each")
            {
                CHECK(isAccepted);
                CHECK(bench.relay->session().channel() == otherChannel);
                CHECK(bench.relay->session().transport() == Transport::nrpn);
                CHECK(bench.recorder.connectionCalls == 2);
            }
        }

        WHEN("a channel that does not exist is chosen")
        {
            const bool isAccepted = bench.relay->chooseChannel(unknownChannel);
            THEN("it is refused, and nothing is told")
            {
                CHECK_FALSE(isAccepted);
                CHECK(bench.recorder.connectionCalls == 0);
            }
        }
    }
}

SCENARIO("The first Patch is loaded once the user has opened both ports", "[RQ-SYC-009][RQ-DAW-010]")
{
    GIVEN("a relay without a port")
    {
        Bench bench;
        auto& relay = *bench.relay;
        const auto number = [&relay] { return relay.session().program(Target::patch); };
        const auto sent = [&bench]
        {
            REQUIRE(bench.ports.waitUntilSent(output.identifier, 1, std::chrono::seconds(5)));
            return bench.ports.sent(output.identifier);
        };
        using Messages = std::vector<midi::Bytes>;

        WHEN("both ports are chosen one after the other")
        {
            const bool isInputFirst = GENERATE(true, false);
            relay.choosePort(isInputFirst ? PortDirection::input : PortDirection::output,
                             isInputFirst ? input.identifier : output.identifier);
            const auto before = number();
            relay.choosePort(isInputFirst ? PortDirection::output : PortDirection::input,
                             isInputFirst ? output.identifier : input.identifier);
            THEN("A1 is loaded after the second one")
            {
                CHECK_FALSE(before.has_value());
                CHECK(number() == 0);
                CHECK(sent() == Messages{{0xC0, 0}});
            }
        }
        WHEN("both ports and a channel are accepted in the window of the settings")
        {
            REQUIRE(relay.accept({input, output, otherChannel, Transport::sysEx, midi::defaultDelay}, {}));
            THEN("A1 is loaded on this channel")
            {
                CHECK(number() == 0);
                CHECK(sent() == Messages{{0xC4, 0}});
            }
        }
        WHEN("the settings restore both ports")
        {
            relay.applySettings({input, output, 1, Transport::sysEx, midi::defaultDelay});
            THEN("nothing is loaded, even if a port is then chosen again")
            {
                CHECK_FALSE(number().has_value());
                relay.choosePort(PortDirection::output, output.identifier);
                CHECK_FALSE(number().has_value());
                CHECK(bench.ports.sent(output.identifier).empty());
            }
        }
        WHEN("the sound is edited, then both ports are chosen")
        {
            const bool isConfirming = GENERATE(true, false);
            relay.chooseLossConfirmation(isConfirming);
            REQUIRE(relay.session().change(resonanceB, newValue, Origin::user));
            relay.choosePort(PortDirection::input, input.identifier);
            relay.choosePort(PortDirection::output, output.identifier);
            THEN("the sound stays, whatever the choice of the confirmation")
            {
                CHECK_FALSE(number().has_value());
            }
        }
        WHEN("the JX-10 gives its number, then the output is chosen")
        {
            relay.choosePort(PortDirection::input, input.identifier);
            REQUIRE(bench.ports.receive(input.identifier, pgr(Target::patch, 12)));
            runPendingMessages();
            relay.choosePort(PortDirection::output, output.identifier);
            THEN("the number stays")
            {
                CHECK(number() == 12);
            }
        }
        WHEN("the output is refused, then another one is chosen")
        {
            const midi::PortInfo other{"out-2", "Second"};
            bench.ports.addOutput(other);
            bench.ports.refuseOutput(output.identifier, midi::FailureReason::alreadyUsed);
            relay.choosePort(PortDirection::input, input.identifier);
            relay.choosePort(PortDirection::output, output.identifier);
            const auto before = number();
            relay.choosePort(PortDirection::output, other.identifier);
            THEN("A1 is loaded with the one that opens")
            {
                CHECK_FALSE(before.has_value());
                CHECK(number() == 0);
            }
        }
    }
}

SCENARIO("What NRPN prevents from being sent is remembered", "[RQ-GUI-021][RQ-MID-004][DEC-GUI-007]")
{
    GIVEN("a relay with NRPN, an open output and a clock")
    {
        Bench bench;
        midi::TimePoint now{std::chrono::hours(1)};
        SessionRelay relay{jx10::ParameterSet::vecoven3(), bench.ports, nullptr, [&now] { return now; }};
        relay.choosePort(PortDirection::input, input.identifier);
        relay.choosePort(PortDirection::output, output.identifier);
        relay.chooseTransport(Transport::nrpn);
        CHECK_FALSE(relay.isSendingBlocked());

        WHEN("a Tone parameter changes")
        {
            REQUIRE(relay.session().change(cutoffA, newValue, Origin::user));
            THEN("nothing is blocked")
            {
                CHECK_FALSE(relay.isSendingBlocked());
            }
        }
        WHEN("a Patch parameter is changed by the user, by the host or by a controller")
        {
            REQUIRE(relay.session().change(portamentoTime, newValue, GENERATE(Origin::user, Origin::host, Origin::controller)));
            const bool isBlocked = relay.isSendingBlocked();
            now += std::chrono::milliseconds(1999);
            REQUIRE(relay.session().change(cutoffA, newValue, Origin::user));
            const bool isKeptEarly = relay.isSendingBlocked();
            THEN("it is remembered for 2 seconds at least")
            {
                CHECK(isBlocked);
                CHECK(isKeptEarly);
            }
            AND_WHEN("a Tone parameter changes after 2 seconds")
            {
                now += std::chrono::milliseconds(1);
                REQUIRE(relay.session().change(cutoffA, newValue, Origin::user));
                THEN("it is forgotten")
                {
                    CHECK_FALSE(relay.isSendingBlocked());
                }
            }
            AND_WHEN("a value of the synthesizer arrives after 2 seconds")
            {
                now += std::chrono::seconds(3);
                REQUIRE(bench.ports.receive(input.identifier, ipr(resonanceB, newValue)));
                runPendingMessages();
                THEN("it is still remembered")
                {
                    CHECK(relay.session().value(resonanceB) == newValue);
                    CHECK(relay.isSendingBlocked());
                }
            }
            AND_WHEN("SysEx is chosen")
            {
                relay.chooseTransport(Transport::sysEx);
                THEN("it is forgotten at once")
                {
                    CHECK_FALSE(relay.isSendingBlocked());
                }
            }
        }
        WHEN("a Patch and a Tone parameter are automated together, 50 times per second")
        {
            int absences = 0;
            for (int count = 0; count < 500; ++count)
            {
                now += std::chrono::milliseconds(20);
                REQUIRE(relay.session().change(portamentoTime, count % 128, Origin::host));
                absences += relay.isSendingBlocked() ? 0 : 1;
                REQUIRE(relay.session().change(cutoffA, count % 128, Origin::host));
                absences += relay.isSendingBlocked() ? 0 : 1;
            }
            THEN("it is remembered without a break")
            {
                CHECK(absences == 0);
            }
        }
        WHEN("the output is closed, then a Patch parameter changes")
        {
            relay.closePort(PortDirection::output);
            REQUIRE(relay.session().change(portamentoTime, newValue, Origin::user));
            THEN("NRPN is not the cause")
            {
                CHECK_FALSE(relay.isSendingBlocked());
            }
        }
    }
    GIVEN("a Patch change that waits behind a blocked sending")
    {
        Bench bench;
        bench.relay->choosePort(PortDirection::output, output.identifier);
        bench.ports.blockSending(output.identifier);
        REQUIRE(bench.relay->session().change(cutoffA, newValue, Origin::user));
        REQUIRE(bench.ports.waitUntilSendBlocked(output.identifier, std::chrono::seconds(5)));
        REQUIRE(bench.relay->session().change(portamentoTime, newValue, Origin::user));
        WHEN("NRPN is chosen")
        {
            bench.relay->chooseTransport(Transport::nrpn);
            THEN("the change that will not leave is told")
            {
                CHECK(bench.relay->isSendingBlocked());
            }
        }
        bench.ports.releaseSending(output.identifier);
    }
}
