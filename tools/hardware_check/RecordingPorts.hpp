// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "hardware_check/Journal.hpp"
#include "midi/Ports.hpp"

namespace superjx::hardware_check
{

/// Ports that note in a journal every message that goes through them, whoever sends it.
class RecordingPorts final : public midi::Ports
{
public:
    /// Both must live longer than this object and the ports that it opens.
    RecordingPorts(midi::Ports& systemPorts, Journal& messageJournal) noexcept;

    [[nodiscard]] std::vector<midi::PortInfo> inputs() const override;
    [[nodiscard]] std::vector<midi::PortInfo> outputs() const override;
    [[nodiscard]] std::variant<std::unique_ptr<midi::InputPort>, midi::PortFailure> openInput(const std::string& identifier,
                                                                                            midi::Receiver receiver) override;
    [[nodiscard]] std::variant<std::unique_ptr<midi::OutputPort>, midi::PortFailure> openOutput(
        const std::string& identifier) override;
    void onListChange(std::function<void()> listener) override;

private:
    class Output;

    midi::Ports& ports;
    Journal& journal;
};

} // namespace superjx::hardware_check
