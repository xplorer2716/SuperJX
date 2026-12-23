// SPDX-License-Identifier: AGPL-3.0-or-later
#include "hardware_check/Journal.hpp"
#include "hardware_check/RecordingPorts.hpp"
#include "midi/SimulatedPorts.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <memory>
#include <variant>
#include <vector>

using namespace superjx;
using namespace superjx::hardware_check;
using namespace std::chrono_literals;

namespace
{

const midi::PortInfo port{"id-1", "MIDI Interface"};
const midi::Bytes sentBytes{0xB0, 6, 64};
const midi::Bytes receivedBytes{0x90, 60, 100};
constexpr std::chrono::milliseconds sendingTime{30};

/// Journal with a clock that the test moves (RQ-MID-012).
struct Bench
{
    midi::TimePoint now{};
    Journal journal{[this] { return now; }};
};

} // namespace

SCENARIO("A message received just after a sending may be a repetition", "[RQ-MID-008][DEC-MID-007]")
{
    GIVEN("a journal without any sending")
    {
        Bench bench;

        WHEN("a message is received")
        {
            bench.journal.received(receivedBytes);
            THEN("it is not a repetition")
            {
                CHECK(bench.journal.take() == std::vector<Entry>{{bench.now, Event::received, receivedBytes, false}});
            }
        }
        WHEN("messages are received during a sending, at the end of the window after its return, and later")
        {
            const auto begin = bench.now;
            bench.journal.sending(sentBytes);
            bench.journal.received(receivedBytes);
            bench.now += sendingTime;
            bench.journal.sendingEnded(sentBytes, true);
            bench.now += repetitionWindow;
            bench.journal.received(receivedBytes);
            bench.now += 1ms;
            bench.journal.received(receivedBytes);
            THEN("the first two are marked, each entry has its time, and they are given once")
            {
                const auto end = begin + sendingTime + repetitionWindow;
                CHECK(bench.journal.take()
                      == std::vector<Entry>{{begin, Event::sending, sentBytes, false},
                                            {begin, Event::received, receivedBytes, true},
                                            {end, Event::received, receivedBytes, true},
                                            {end + 1ms, Event::received, receivedBytes, false}});
                CHECK(bench.journal.take().empty());
            }
        }
    }
}

SCENARIO("Every message that goes through the ports is noted", "[RQ-MID-001][RQ-MID-010][DEC-MID-001]")
{
    GIVEN("recording ports on simulated ones")
    {
        Bench bench;
        midi::SimulatedPorts simulated;
        simulated.addInput(port);
        simulated.addOutput(port);
        RecordingPorts ports(simulated, bench.journal);

        THEN("the lists are those of the system")
        {
            CHECK(ports.inputs() == simulated.inputs());
            CHECK(ports.outputs() == simulated.outputs());
        }
        WHEN("a message is sent, then another one that fails")
        {
            auto opened = ports.openOutput(port.identifier);
            REQUIRE(std::holds_alternative<std::unique_ptr<midi::OutputPort>>(opened));
            auto& output = *std::get<std::unique_ptr<midi::OutputPort>>(opened);
            const bool hasLeft = output.send(sentBytes);
            simulated.failSending(port.identifier);
            const bool hasFailedOneLeft = output.send(sentBytes);
            THEN("both are noted, with the failure, and only the first one is counted")
            {
                CHECK(output.info() == port);
                CHECK(hasLeft);
                CHECK_FALSE(hasFailedOneLeft);
                CHECK(simulated.sent(port.identifier) == std::vector<midi::Bytes>{sentBytes});
                CHECK(bench.journal.take()
                      == std::vector<Entry>{{bench.now, Event::sending, sentBytes, false},
                                            {bench.now, Event::sending, sentBytes, false},
                                            {bench.now, Event::sendingFailed, sentBytes, false}});
                CHECK(bench.journal.leftCount() == 1);
            }
        }
        WHEN("a message is received")
        {
            std::vector<midi::Bytes> given;
            const auto opened = ports.openInput(port.identifier, [&](std::span<const std::uint8_t> bytes)
                                                { given.emplace_back(bytes.begin(), bytes.end()); });
            REQUIRE(std::holds_alternative<std::unique_ptr<midi::InputPort>>(opened));
            REQUIRE(simulated.receive(port.identifier, receivedBytes));
            THEN("it is noted and given to the receiver")
            {
                CHECK(given == std::vector<midi::Bytes>{receivedBytes});
                CHECK(bench.journal.take() == std::vector<Entry>{{bench.now, Event::received, receivedBytes, false}});
            }
        }
        WHEN("a port refuses to open")
        {
            simulated.refuseInput(port.identifier, midi::FailureReason::refused);
            simulated.refuseOutput(port.identifier, midi::FailureReason::refused);
            const auto input = ports.openInput(port.identifier, [](std::span<const std::uint8_t>) {});
            const auto output = ports.openOutput(port.identifier);
            THEN("its failure is given unchanged")
            {
                const midi::PortFailure expected{port, midi::FailureReason::refused};
                REQUIRE(std::holds_alternative<midi::PortFailure>(input));
                REQUIRE(std::holds_alternative<midi::PortFailure>(output));
                CHECK(std::get<midi::PortFailure>(input) == expected);
                CHECK(std::get<midi::PortFailure>(output) == expected);
            }
        }
        WHEN("the list changes")
        {
            int calls = 0;
            ports.onListChange([&] { ++calls; });
            simulated.removeInput(port.identifier);
            THEN("the listener is called")
            {
                CHECK(calls == 1);
            }
        }
    }
}
