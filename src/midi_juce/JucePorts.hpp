// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi/Ports.hpp"

namespace superjx::midi_juce
{

/// MIDI devices of the system, used from the JUCE message thread. Only the sending, the creation, which starts nothing,
/// and the destruction before any port was opened or any listener set, can happen on another thread.
/// Its ports can outlive it. The listener must not run a message loop, such as the one of a modal window.
/// JUCE compares the lists of devices from time to time on the message thread: a device that leaves and comes back in
/// between is not reported, although its open ports are dead. They must be closed, in all the plugins of the process, then
/// opened again.
class JucePorts final : public midi::Ports
{
public:
    JucePorts();
    ~JucePorts() override;

    [[nodiscard]] std::vector<midi::PortInfo> inputs() const override;
    [[nodiscard]] std::vector<midi::PortInfo> outputs() const override;
    [[nodiscard]] std::variant<std::unique_ptr<midi::InputPort>, midi::PortFailure> openInput(const std::string& identifier,
                                                                                            midi::Receiver receiver) override;
    [[nodiscard]] std::variant<std::unique_ptr<midi::OutputPort>, midi::PortFailure> openOutput(
        const std::string& identifier) override;
    void onListChange(std::function<void()> listener) override;

private:
    struct SystemList;
    class Input;
    class Output;

    std::shared_ptr<SystemList> list;
};

} // namespace superjx::midi_juce
