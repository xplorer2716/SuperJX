// SPDX-License-Identifier: AGPL-3.0-or-later
#include "hardware_check/RecordingPorts.hpp"

#include <utility>

namespace superjx::hardware_check
{

/// Output whose messages are noted (RQ-MID-001, DEC-MID-001).
class RecordingPorts::Output final : public midi::OutputPort
{
public:
    // RQ-MID-001
    Output(std::unique_ptr<midi::OutputPort> opened, Journal& messageJournal) noexcept
        : port(std::move(opened)), journal(messageJournal)
    {
    }

    // RQ-MID-001
    const midi::PortInfo& info() const noexcept override { return port->info(); }

    // RQ-MID-010
    bool send(std::span<const std::uint8_t> message) override
    {
        journal.sending(message);
        const bool hasLeft = port->send(message);
        journal.sendingEnded(message, hasLeft);
        return hasLeft;
    }

private:
    std::unique_ptr<midi::OutputPort> port;
    Journal& journal;
};

// RQ-MID-001, DEC-MID-001
RecordingPorts::RecordingPorts(midi::Ports& systemPorts, Journal& messageJournal) noexcept
    : ports(systemPorts), journal(messageJournal)
{
}

// RQ-MID-001
std::vector<midi::PortInfo> RecordingPorts::inputs() const
{
    return ports.inputs();
}

// RQ-MID-001
std::vector<midi::PortInfo> RecordingPorts::outputs() const
{
    return ports.outputs();
}

// RQ-MID-001, RQ-MID-007: noted by the thread of the port, so that the time is that of the reception
std::variant<std::unique_ptr<midi::InputPort>, midi::PortFailure> RecordingPorts::openInput(const std::string& identifier,
                                                                                         midi::Receiver receiver)
{
    return ports.openInput(identifier, [&noted = journal, give = std::move(receiver)](std::span<const std::uint8_t> bytes)
                           {
                               noted.received(bytes);
                               give(bytes);
                           });
}

// RQ-MID-001, RQ-MID-010
std::variant<std::unique_ptr<midi::OutputPort>, midi::PortFailure> RecordingPorts::openOutput(const std::string& identifier)
{
    auto result = ports.openOutput(identifier);
    if (auto* port = std::get_if<std::unique_ptr<midi::OutputPort>>(&result))
        return std::make_unique<Output>(std::move(*port), journal);
    return result;
}

// RQ-MID-010
void RecordingPorts::onListChange(std::function<void()> listener)
{
    ports.onListChange(std::move(listener));
}

} // namespace superjx::hardware_check
