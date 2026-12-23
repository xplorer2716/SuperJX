// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi/SimulatedPorts.hpp"

#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <optional>
#include <stdexcept>
#include <thread>
#include <utility>
#include <variant>

using namespace superjx::midi;

namespace
{

using Messages = std::vector<Bytes>;

const PortInfo firstPort{"id-1", "MIDI Interface"};
const PortInfo secondPort{"id-2", "MIDI Interface"}; // Same name as the first one
const std::string unknownIdentifier = "id-unknown";
const Bytes message{0xF0, 0x41, 0xF7};
const Bytes otherMessage{0xB0, 0x63, 0x01};

// Long enough never to be reached by a test that passes, so that a test that fails still ends
constexpr std::chrono::seconds timeLimit{10};
// Shows that something has not happened yet
constexpr std::chrono::milliseconds shortWait{50};

/// Receiver of a test that looks at the messages in no way (RQ-MID-012).
void ignore(std::span<const std::uint8_t>) {}

/// Opened port; the test stops if the opening failed (RQ-MID-001).
template <typename Port>
std::unique_ptr<Port> opened(std::variant<std::unique_ptr<Port>, PortFailure> result)
{
    REQUIRE(std::holds_alternative<std::unique_ptr<Port>>(result));
    auto port = std::get<std::unique_ptr<Port>>(std::move(result));
    REQUIRE(port != nullptr);
    return port;
}

/// Failure of an opening, or nothing if it gave a port (RQ-MID-010).
template <typename Port>
std::optional<PortFailure> failure(const std::variant<std::unique_ptr<Port>, PortFailure>& result)
{
    if (const auto* found = std::get_if<PortFailure>(&result))
        return *found;
    return std::nullopt;
}

/// Sending on another thread. Its end releases the output, so that a failed test does not wait forever (RQ-MID-012).
class BackgroundSending
{
public:
    /// Starts the sending (RQ-MID-012).
    BackgroundSending(SimulatedPorts& ports, OutputPort& output, const Bytes& content = message)
        : simulated(ports), identifier(output.info().identifier),
          result(std::async(std::launch::async, [&output, content] { return output.send(content); }))
    {
    }

    /// Ends the sending if the test has not done it (RQ-MID-012).
    ~BackgroundSending()
    {
        if (result.valid())
            simulated.releaseSending(identifier);
    }

    BackgroundSending(const BackgroundSending&) = delete;
    BackgroundSending& operator=(const BackgroundSending&) = delete;

    /// Tells whether the sending has returned within this time (RQ-MID-012).
    bool endsWithin(std::chrono::milliseconds limit) const { return result.wait_for(limit) == std::future_status::ready; }

    /// Answer of the sending; the assertion that asks for it fails if it does not return (RQ-MID-012).
    bool answer()
    {
        REQUIRE(endsWithin(timeLimit));
        return result.get();
    }

private:
    SimulatedPorts& simulated;
    std::string identifier;
    std::future<bool> result;
};

/// Sending that nothing can release: its thread is left alone, so that a failed test does not wait for it (RQ-MID-012).
std::future<bool> startUnreleasableSending(std::shared_ptr<OutputPort> output)
{
    std::packaged_task<bool()> sending([output = std::move(output)] { return output->send(message); });
    auto result = sending.get_future();
    std::thread(std::move(sending)).detach();
    return result;
}

/// Answer of such a sending; the assertion that asks for it fails if it does not return (RQ-MID-012).
bool answer(std::future<bool> sending)
{
    REQUIRE(sending.wait_for(timeLimit) == std::future_status::ready);
    return sending.get();
}

/// Waits until an input delivers nothing more; false after the time limit (RQ-MID-012).
bool stopsReceiving(SimulatedPorts& ports, const std::string& identifier)
{
    const auto end = std::chrono::steady_clock::now() + timeLimit;
    while (ports.receive(identifier, message))
    {
        if (std::chrono::steady_clock::now() > end)
            return false;
        std::this_thread::yield();
    }
    return true;
}

} // namespace

SCENARIO("Simulated ports with the same name are told apart by their identifier", "[RQ-MID-001][RQ-MID-012][DEC-MID-001]")
{
    GIVEN("two inputs and two outputs with the same name")
    {
        SimulatedPorts ports;
        ports.addInput(firstPort);
        ports.addInput(secondPort);
        ports.addOutput(firstPort);
        ports.addOutput(secondPort);

        WHEN("the second output is opened")
        {
            const auto output = opened(ports.openOutput(secondPort.identifier));
            THEN("only the second one is open and sends")
            {
                CHECK(output->info() == secondPort);
                CHECK(ports.isOutputOpen(secondPort.identifier));
                CHECK_FALSE(ports.isOutputOpen(firstPort.identifier));
                CHECK(output->send(message));
                CHECK(ports.sent(secondPort.identifier) == Messages{message});
                CHECK(ports.sent(firstPort.identifier).empty());
            }
            THEN("the input with the same identifier stays closed")
            {
                CHECK_FALSE(ports.isInputOpen(secondPort.identifier));
            }
        }
        WHEN("the second input is opened")
        {
            Messages received;
            const auto input = opened(ports.openInput(
                secondPort.identifier, [&](std::span<const std::uint8_t> bytes) { received.emplace_back(bytes.begin(), bytes.end()); }));
            THEN("only the second one is open and receives")
            {
                CHECK(input->info() == secondPort);
                CHECK(ports.isInputOpen(secondPort.identifier));
                CHECK_FALSE(ports.isInputOpen(firstPort.identifier));
                CHECK_FALSE(ports.receive(firstPort.identifier, otherMessage));
                CHECK(ports.receive(secondPort.identifier, message));
                CHECK(received == Messages{message});
            }
            THEN("the output with the same identifier stays closed")
            {
                CHECK_FALSE(ports.isOutputOpen(secondPort.identifier));
            }
        }
    }
}

SCENARIO("The lists of simulated ports follow the additions and the removals", "[RQ-MID-001][RQ-MID-010][DEC-MID-001]")
{
    GIVEN("ports whose list is observed")
    {
        SimulatedPorts ports;
        int changes = 0;
        ports.onListChange([&] { ++changes; });

        WHEN("ports are added")
        {
            ports.addInput(firstPort);
            ports.addInput(secondPort);
            ports.addOutput(secondPort);
            THEN("each list holds its own ports in order and each change is notified")
            {
                CHECK(ports.inputs() == std::vector{firstPort, secondPort});
                CHECK(ports.outputs() == std::vector{secondPort});
                CHECK(changes == 3);
            }
            THEN("a removal concerns one list only and is notified")
            {
                ports.removeInput(secondPort.identifier);
                CHECK(ports.inputs() == std::vector{firstPort});
                CHECK(ports.outputs() == std::vector{secondPort});
                CHECK(changes == 4);
                ports.removeOutput(secondPort.identifier);
                CHECK(ports.outputs().empty());
                CHECK(changes == 5);
            }
        }
        WHEN("the listener is replaced, then removed")
        {
            int otherChanges = 0;
            ports.onListChange([&] { ++otherChanges; });
            ports.addInput(firstPort);
            ports.onListChange({});
            ports.addInput(secondPort);
            THEN("only the listener in place at each change is called")
            {
                CHECK(changes == 0);
                CHECK(otherChanges == 1);
            }
        }
        WHEN("the listener itself reads the list and opens the new port")
        {
            std::vector<PortInfo> seen;
            std::unique_ptr<OutputPort> output;
            ports.onListChange(
                [&]
                {
                    seen = ports.outputs();
                    output = opened(ports.openOutput(firstPort.identifier));
                });
            ports.addOutput(firstPort);
            THEN("it is not blocked and sees the new list")
            {
                CHECK(seen == std::vector{firstPort});
                CHECK(ports.isOutputOpen(firstPort.identifier));
            }
        }
    }
}

SCENARIO("A simulated port that cannot be opened gives a failure with its reason", "[RQ-MID-010][DEC-MID-001]")
{
    GIVEN("inputs and outputs")
    {
        SimulatedPorts ports;
        ports.addInput(firstPort);
        ports.addInput(secondPort);
        ports.addOutput(firstPort);
        ports.addOutput(secondPort);

        WHEN("ports refuse to open")
        {
            ports.refuseInput(firstPort.identifier, FailureReason::refused);
            ports.refuseOutput(secondPort.identifier, FailureReason::alreadyUsed);
            THEN("the opening gives the port with the chosen reason, and nothing is open")
            {
                CHECK(failure(ports.openInput(firstPort.identifier, ignore)) == PortFailure{firstPort, FailureReason::refused});
                CHECK(failure(ports.openOutput(secondPort.identifier)) == PortFailure{secondPort, FailureReason::alreadyUsed});
                CHECK_FALSE(ports.isInputOpen(firstPort.identifier));
                CHECK_FALSE(ports.isOutputOpen(secondPort.identifier));
            }
            THEN("the other ports, and those of the other direction, still open")
            {
                CHECK(opened(ports.openInput(secondPort.identifier, ignore))->info() == secondPort);
                CHECK(opened(ports.openOutput(firstPort.identifier))->info() == firstPort);
            }
        }
        WHEN("no port of the list has the identifier")
        {
            ports.removeInput(firstPort.identifier);
            ports.removeOutput(firstPort.identifier);
            THEN("the port is not found and has no name")
            {
                CHECK(failure(ports.openInput(unknownIdentifier, ignore)) == PortFailure{{unknownIdentifier, ""}, FailureReason::notFound});
                CHECK(failure(ports.openOutput(unknownIdentifier)) == PortFailure{{unknownIdentifier, ""}, FailureReason::notFound});
                CHECK(failure(ports.openInput(firstPort.identifier, ignore))
                      == PortFailure{{firstPort.identifier, ""}, FailureReason::notFound});
                CHECK(failure(ports.openOutput(firstPort.identifier)) == PortFailure{{firstPort.identifier, ""}, FailureReason::notFound});
            }
        }
        WHEN("the ports are already open")
        {
            auto input = opened(ports.openInput(firstPort.identifier, ignore));
            auto output = opened(ports.openOutput(firstPort.identifier));
            THEN("they are already used until they are closed")
            {
                CHECK(failure(ports.openInput(firstPort.identifier, ignore)) == PortFailure{firstPort, FailureReason::alreadyUsed});
                CHECK(failure(ports.openOutput(firstPort.identifier)) == PortFailure{firstPort, FailureReason::alreadyUsed});
                input.reset();
                output.reset();
                CHECK_FALSE(ports.isInputOpen(firstPort.identifier));
                CHECK_FALSE(ports.isOutputOpen(firstPort.identifier));
                CHECK_FALSE(failure(ports.openInput(firstPort.identifier, ignore)).has_value());
                CHECK_FALSE(failure(ports.openOutput(firstPort.identifier)).has_value());
            }
        }
    }
}

SCENARIO("A simulated input that closes waits for the delivery in progress", "[RQ-MID-001][RQ-MID-012][DEC-MID-001]")
{
    GIVEN("an input whose receiver is at work on another thread")
    {
        SimulatedPorts ports;
        ports.addInput(firstPort);
        std::promise<void> started;
        std::promise<void> release;
        std::atomic<int> deliveries = 0;
        std::atomic<int> endedDeliveries = 0;
        auto input = opened(ports.openInput(firstPort.identifier,
                                            [&, released = release.get_future().share()](std::span<const std::uint8_t>)
                                            {
                                                if (++deliveries > 1)
                                                    return; // Only the first delivery lasts
                                                started.set_value();
                                                released.wait_for(timeLimit);
                                                ++endedDeliveries;
                                            }));
        auto delivery = std::async(std::launch::async, [&] { return ports.receive(firstPort.identifier, message); });
        REQUIRE(started.get_future().wait_for(timeLimit) == std::future_status::ready);

        WHEN("the input is closed")
        {
            auto closing = std::async(std::launch::async,
                                      [&]
                                      {
                                          input.reset();
                                          return endedDeliveries.load();
                                      });
            const bool closingStarted = stopsReceiving(ports, firstPort.identifier);
            const int deliveriesBeforeClosing = deliveries;
            const bool closedTooEarly = closing.wait_for(shortWait) == std::future_status::ready;
            const bool openWhileClosing = ports.isInputOpen(firstPort.identifier);
            release.set_value();
            THEN("the closing returns after the delivery and no later message is delivered")
            {
                CHECK(closingStarted);
                CHECK_FALSE(closedTooEarly);
                CHECK(openWhileClosing);
                CHECK(closing.get() == 1);
                CHECK(delivery.get());
                CHECK_FALSE(ports.isInputOpen(firstPort.identifier));
                CHECK_FALSE(ports.receive(firstPort.identifier, message));
                CHECK(deliveries == deliveriesBeforeClosing);
            }
        }
        WHEN("the device is removed")
        {
            ports.removeInput(firstPort.identifier);
            const bool stillDelivering = delivery.wait_for(std::chrono::seconds{0}) == std::future_status::timeout;
            release.set_value();
            THEN("the removal does not wait, and the delivery ends normally")
            {
                CHECK(stillDelivering);
                CHECK(delivery.get());
                CHECK_FALSE(ports.receive(firstPort.identifier, message));
                CHECK(deliveries == 1);
            }
        }
    }
}

SCENARIO("A receiver uses the simulated ports during a delivery", "[RQ-MID-012][DEC-MID-006]")
{
    GIVEN("an input and an output")
    {
        SimulatedPorts ports;
        ports.addInput(firstPort);
        ports.addOutput(firstPort);
        const auto output = opened(ports.openOutput(firstPort.identifier));

        WHEN("the receiver sends what it receives and reads the list")
        {
            std::vector<PortInfo> seen;
            const auto input = opened(ports.openInput(firstPort.identifier,
                                                      [&](std::span<const std::uint8_t> bytes)
                                                      {
                                                          seen = ports.inputs();
                                                          CHECK(output->send(bytes));
                                                      }));
            THEN("it is not blocked")
            {
                CHECK(ports.receive(firstPort.identifier, message));
                CHECK(seen == std::vector{firstPort});
                CHECK(ports.sent(firstPort.identifier) == Messages{message});
            }
        }
        WHEN("the receiver throws")
        {
            auto input = opened(ports.openInput(firstPort.identifier,
                                                [](std::span<const std::uint8_t>) { throw std::runtime_error("receiver"); }));
            THEN("the caller gets the exception and the input can still be closed")
            {
                CHECK_THROWS_AS(ports.receive(firstPort.identifier, message), std::runtime_error);
                input.reset();
                CHECK_FALSE(ports.isInputOpen(firstPort.identifier));
            }
        }
    }
}

SCENARIO("A simulated port that disappears is disconnected", "[RQ-MID-010][DEC-MID-001]")
{
    GIVEN("an open input and an open output, whose list is observed")
    {
        SimulatedPorts ports;
        ports.addInput(firstPort);
        ports.addOutput(firstPort);
        int deliveries = 0;
        const Receiver count = [&](std::span<const std::uint8_t>) { ++deliveries; };
        auto input = opened(ports.openInput(firstPort.identifier, count));
        auto output = opened(ports.openOutput(firstPort.identifier));
        REQUIRE(output->send(message));
        int changes = 0;
        ports.onListChange([&] { ++changes; });

        WHEN("the output disappears")
        {
            ports.removeOutput(firstPort.identifier);
            THEN("the change is notified and the next sending reports a failure")
            {
                CHECK(changes == 1);
                CHECK(ports.outputs().empty());
                CHECK_FALSE(output->send(otherMessage));
                CHECK(ports.sent(firstPort.identifier) == Messages{message});
            }
            THEN("it stays open until the port is closed, but is no longer found")
            {
                CHECK(ports.isOutputOpen(firstPort.identifier));
                CHECK(failure(ports.openOutput(firstPort.identifier)) == PortFailure{{firstPort.identifier, ""}, FailureReason::notFound});
                output.reset();
                CHECK_FALSE(ports.isOutputOpen(firstPort.identifier));
            }
            THEN("it can come back, but is used only by a new opening, after the old port is closed")
            {
                ports.addOutput(firstPort);
                CHECK_FALSE(output->send(otherMessage));
                CHECK(failure(ports.openOutput(firstPort.identifier)) == PortFailure{firstPort, FailureReason::alreadyUsed});
                output.reset();
                CHECK(opened(ports.openOutput(firstPort.identifier))->send(otherMessage));
                CHECK(ports.sent(firstPort.identifier) == Messages{message, otherMessage});
            }
        }
        WHEN("the input disappears")
        {
            ports.removeInput(firstPort.identifier);
            THEN("the change is notified and nothing more is delivered")
            {
                CHECK(changes == 1);
                CHECK(ports.inputs().empty());
                CHECK_FALSE(ports.receive(firstPort.identifier, message));
                CHECK(deliveries == 0);
            }
            THEN("it can come back, but is used only by a new opening, after the old port is closed")
            {
                ports.addInput(firstPort);
                CHECK(ports.isInputOpen(firstPort.identifier));
                CHECK_FALSE(ports.receive(firstPort.identifier, message));
                CHECK(failure(ports.openInput(firstPort.identifier, count)) == PortFailure{firstPort, FailureReason::alreadyUsed});
                input.reset();
                CHECK_FALSE(ports.isInputOpen(firstPort.identifier));
                const auto reopened = opened(ports.openInput(firstPort.identifier, count));
                CHECK(ports.receive(firstPort.identifier, message));
                CHECK(deliveries == 1);
            }
        }
    }
}

SCENARIO("A simulated output keeps what it has sent", "[RQ-MID-012][DEC-MID-001]")
{
    GIVEN("an output that has sent two messages")
    {
        SimulatedPorts ports;
        ports.addOutput(firstPort);
        auto output = opened(ports.openOutput(firstPort.identifier));
        REQUIRE(output->send(message));
        REQUIRE(output->send(otherMessage));

        WHEN("it is closed, then opened again for a third one")
        {
            output.reset();
            const auto afterClosing = ports.sent(firstPort.identifier);
            REQUIRE(opened(ports.openOutput(firstPort.identifier))->send(message));
            THEN("all the messages are kept in order")
            {
                CHECK(afterClosing == Messages{message, otherMessage});
                CHECK(ports.sent(firstPort.identifier) == Messages{message, otherMessage, message});
            }
        }
        WHEN("its sending is made to fail")
        {
            ports.failSending(firstPort.identifier);
            THEN("the sending reports it, but the port stays open and in the list")
            {
                CHECK_FALSE(output->send(message));
                CHECK(ports.isOutputOpen(firstPort.identifier));
                CHECK(ports.outputs() == std::vector{firstPort});
                CHECK(ports.sent(firstPort.identifier) == Messages{message, otherMessage});
            }
        }
    }
}

SCENARIO("A blocked sending of a simulated output returns after its release", "[RQ-MID-011][RQ-MID-012][DEC-MID-001]")
{
    GIVEN("a blocked output on which another thread sends")
    {
        SimulatedPorts ports;
        ports.addOutput(firstPort);
        auto output = opened(ports.openOutput(firstPort.identifier));
        CHECK_FALSE(ports.waitUntilSendBlocked(firstPort.identifier, shortWait));
        ports.blockSending(firstPort.identifier);
        BackgroundSending sending(ports, *output);
        REQUIRE(ports.waitUntilSendBlocked(firstPort.identifier, timeLimit));

        WHEN("nothing releases it")
        {
            THEN("the sending does not return and nothing is sent")
            {
                CHECK_FALSE(sending.endsWithin(shortWait));
                CHECK_FALSE(ports.waitUntilSent(firstPort.identifier, 1, shortWait));
                CHECK(ports.sent(firstPort.identifier).empty());
            }
        }
        WHEN("it is released")
        {
            ports.releaseSending(firstPort.identifier);
            THEN("the message is sent, and the next one is not blocked")
            {
                CHECK(ports.waitUntilSent(firstPort.identifier, 1, timeLimit));
                REQUIRE(sending.answer()); // An output is used by one thread at a time
                CHECK_FALSE(ports.waitUntilSendBlocked(firstPort.identifier, shortWait));
                BackgroundSending next(ports, *output, otherMessage);
                CHECK(next.answer());
                CHECK(ports.sent(firstPort.identifier) == Messages{message, otherMessage});
            }
        }
        WHEN("it is released, then blocked again at once")
        {
            ports.releaseSending(firstPort.identifier);
            ports.blockSending(firstPort.identifier);
            THEN("the first sending returns and only the next one is blocked")
            {
                REQUIRE(sending.answer()); // An output is used by one thread at a time
                BackgroundSending next(ports, *output);
                CHECK(ports.waitUntilSendBlocked(firstPort.identifier, timeLimit));
                CHECK(ports.sent(firstPort.identifier) == Messages{message});
            }
        }
        WHEN("the device is removed, with a listener that waits for the end of the sending")
        {
            bool endedForListener = false;
            ports.onListChange([&] { endedForListener = sending.endsWithin(timeLimit); });
            ports.removeOutput(firstPort.identifier);
            ports.onListChange({});
            THEN("the sending reports a failure without a release")
            {
                CHECK(endedForListener);
                CHECK_FALSE(sending.answer());
                CHECK(ports.sent(firstPort.identifier).empty());
            }
            THEN("once the device is back and opened again, only a new sending is blocked")
            {
                REQUIRE_FALSE(sending.answer()); // The old port cannot be closed before
                ports.addOutput(firstPort);
                output.reset();
                const auto reopened = opened(ports.openOutput(firstPort.identifier));
                CHECK_FALSE(ports.waitUntilSendBlocked(firstPort.identifier, shortWait));
                BackgroundSending next(ports, *reopened);
                CHECK(ports.waitUntilSendBlocked(firstPort.identifier, timeLimit));
                CHECK(ports.sent(firstPort.identifier).empty());
            }
        }
    }
}

SCENARIO("Opened ports outlive the simulated ports", "[RQ-MID-012][DEC-MID-001]")
{
    GIVEN("an open input, an open output and an output with a blocked sending")
    {
        auto ports = std::make_unique<SimulatedPorts>();
        ports->addInput(firstPort);
        ports->addOutput(firstPort);
        ports->addOutput(secondPort);
        auto input = opened(ports->openInput(firstPort.identifier, ignore));
        auto output = opened(ports->openOutput(firstPort.identifier));
        const std::shared_ptr<OutputPort> blocked = opened(ports->openOutput(secondPort.identifier));
        ports->blockSending(secondPort.identifier);
        auto sending = startUnreleasableSending(blocked);
        const bool wasBlocked = ports->waitUntilSendBlocked(secondPort.identifier, timeLimit);

        WHEN("the simulated ports are destroyed first")
        {
            ports.reset();
            THEN("the blocked sending ends, the next ones fail, and the ports close")
            {
                CHECK(wasBlocked);
                CHECK_FALSE(answer(std::move(sending)));
                CHECK_FALSE(output->send(message));
                CHECK_FALSE(answer(startUnreleasableSending(blocked)));
                CHECK(input->info() == firstPort);
                input.reset();
                output.reset();
            }
        }
    }
}

SCENARIO("The simulated ports drop their listener when they are destroyed", "[RQ-MID-012][DEC-MID-001]")
{
    GIVEN("a listener that owns an open port")
    {
        auto ports = std::make_unique<SimulatedPorts>();
        ports->addOutput(firstPort);
        std::shared_ptr<OutputPort> output = opened(ports->openOutput(firstPort.identifier));
        const std::weak_ptr<OutputPort> observed = output;
        ports->onListChange([owned = std::move(output)] {});
        REQUIRE_FALSE(observed.expired());

        WHEN("the simulated ports are destroyed")
        {
            ports.reset();
            THEN("the port is destroyed too")
            {
                CHECK(observed.expired());
            }
        }
    }
    GIVEN("a blocked sending and a listener whose end waits for it")
    {
        auto ports = std::make_unique<SimulatedPorts>();
        ports->addOutput(firstPort);
        ports->blockSending(firstPort.identifier);
        auto sending = startUnreleasableSending(opened(ports->openOutput(firstPort.identifier)));
        const bool wasBlocked = ports->waitUntilSendBlocked(firstPort.identifier, timeLimit);
        bool endedForListener = false;
        const auto waitForSending = [&](void*) { endedForListener = sending.wait_for(timeLimit) == std::future_status::ready; };
        ports->onListChange([owned = std::shared_ptr<void>(nullptr, waitForSending)] {});

        WHEN("the simulated ports are destroyed")
        {
            ports.reset();
            THEN("the sending ends before the listener is dropped")
            {
                CHECK(wasBlocked);
                CHECK(endedForListener);
                CHECK_FALSE(answer(std::move(sending)));
            }
        }
    }
}

SCENARIO("A mistake in the use of the simulated ports is reported", "[RQ-MID-012][DEC-MID-001]")
{
    GIVEN("one input and one output")
    {
        SimulatedPorts ports;
        ports.addInput(firstPort);
        ports.addOutput(firstPort);
        WHEN("a port is added again while it is in the list")
        {
            THEN("the addition is refused")
            {
                CHECK_THROWS_AS(ports.addInput(firstPort), std::invalid_argument);
                CHECK_THROWS_AS(ports.addOutput(firstPort), std::invalid_argument);
            }
        }
        WHEN("a control names a port that was never added")
        {
            THEN("the control is refused")
            {
                CHECK_THROWS_AS(ports.removeInput(unknownIdentifier), std::invalid_argument);
                CHECK_THROWS_AS(ports.receive(unknownIdentifier, message), std::invalid_argument);
                CHECK_THROWS_AS(ports.sent(unknownIdentifier), std::invalid_argument);
                CHECK_THROWS_AS(ports.blockSending(unknownIdentifier), std::invalid_argument);
            }
        }
        WHEN("a port is removed twice")
        {
            ports.removeOutput(firstPort.identifier);
            THEN("the second removal is refused")
            {
                CHECK_THROWS_AS(ports.removeOutput(firstPort.identifier), std::invalid_argument);
            }
        }
    }
}
