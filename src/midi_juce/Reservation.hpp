// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi/Ports.hpp"

#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace superjx::midi_juce
{

/// Exclusive use of an output in this process, until its destruction. Can be taken and released by any thread.
class Reservation final
{
public:
    /// Nothing if the output is already reserved.
    [[nodiscard]] static std::unique_ptr<Reservation> take(const std::string& identifier);

    Reservation(const Reservation&) = delete;
    Reservation& operator=(const Reservation&) = delete;
    ~Reservation();

private:
    explicit Reservation(const std::string& output);

    std::string identifier;
};

/// Output of the list that is reserved but not open yet.
struct ReservedOutput
{
    midi::PortInfo info;
    std::unique_ptr<Reservation> reservation;
};

/// Port of the list with this identifier.
[[nodiscard]] std::variant<midi::PortInfo, midi::PortFailure> findPort(const std::vector<midi::PortInfo>& ports,
                                                                      const std::string& identifier);

/// Output of the list with this identifier, reserved for the caller.
[[nodiscard]] std::variant<ReservedOutput, midi::PortFailure> reserveOutput(const std::vector<midi::PortInfo>& outputs,
                                                                           const std::string& identifier);

} // namespace superjx::midi_juce
