// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi/Ports.hpp"

#include <chrono>
#include <cstddef>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace superjx::midi
{

/// Ports without devices, controlled by a test. The controls can be called while other threads send or deliver.
/// Inputs and outputs have separate identifiers. A control throws std::invalid_argument if its port was never added.
/// A port is open from its opening to the destruction of its object, even if its device disappears in between: it is then
/// disconnected for good, and the device can be opened again only after this destruction.
/// A removed port can be added again: what it sent and the way it is refused, fails or blocks are kept.
class SimulatedPorts final : public Ports
{
public:
    SimulatedPorts();

    /// Disconnects the ports still open, which stay safe to use and to close, ends their blocked sendings and drops the
    /// listener.
    ~SimulatedPorts() override;

    [[nodiscard]] std::vector<PortInfo> inputs() const override;
    [[nodiscard]] std::vector<PortInfo> outputs() const override;

    /// Fails with alreadyUsed if the list has the port and it is still open, even disconnected.
    [[nodiscard]] std::variant<std::unique_ptr<InputPort>, PortFailure> openInput(const std::string& identifier,
                                                                                Receiver receiver) override;
    /// Fails with alreadyUsed if the list has the port and it is still open, even disconnected.
    [[nodiscard]] std::variant<std::unique_ptr<OutputPort>, PortFailure> openOutput(const std::string& identifier) override;

    void onListChange(std::function<void()> listener) override;

    /// Adds a port at the end of the list, or puts a removed one back in its place, then calls the listener.
    /// Throws std::invalid_argument if the list already holds this identifier.
    void addInput(const PortInfo& port);
    void addOutput(const PortInfo& port);

    /// Removes a port from the list, disconnects it and ends its blocked sending, then calls the listener. It does not wait
    /// for a delivery in progress. Throws std::invalid_argument if the list does not hold this identifier.
    void removeInput(const std::string& identifier);
    void removeOutput(const std::string& identifier);

    /// Makes the next openings of a port fail for this reason.
    void refuseInput(const std::string& identifier, FailureReason reason);
    void refuseOutput(const std::string& identifier, FailureReason reason);

    /// Tell whether the port is open, which stays true after a removal until the object of the port is destroyed.
    [[nodiscard]] bool isInputOpen(const std::string& identifier) const;
    [[nodiscard]] bool isOutputOpen(const std::string& identifier) const;

    /// Calls the receiver of an input on the calling thread; false if the input is not open or is disconnected.
    [[nodiscard]] bool receive(const std::string& identifier, std::span<const std::uint8_t> message);

    /// Messages that an output has sent since it was first added, in order.
    [[nodiscard]] std::vector<Bytes> sent(const std::string& identifier) const;

    /// Waits until an output has sent this number of messages since it was first added; false after the time limit.
    [[nodiscard]] bool waitUntilSent(const std::string& identifier, std::size_t count, std::chrono::milliseconds limit) const;

    /// Makes the next sendings of an output wait for its release. A message that waits is not yet sent.
    void blockSending(const std::string& identifier);

    /// Lets the blocked sending of an output end, even if the output is blocked again at once.
    void releaseSending(const std::string& identifier);

    /// Waits until a sending of this output is blocked; false after the time limit.
    [[nodiscard]] bool waitUntilSendBlocked(const std::string& identifier, std::chrono::milliseconds limit) const;

    /// Makes the next sendings of an output fail, although it stays open and in the list.
    void failSending(const std::string& identifier);

private:
    class Input;
    class Output;
    struct State;

    std::shared_ptr<State> shared; // Shared with the open ports, which may live longer
};

} // namespace superjx::midi
