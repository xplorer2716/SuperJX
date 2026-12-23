// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace superjx::midi
{

using Bytes = std::vector<std::uint8_t>;

/// One MIDI port of the system: two ports can have the same name, never the same identifier.
struct PortInfo
{
    std::string identifier;
    std::string name;

    bool operator==(const PortInfo&) const = default;
};

/// Why a port cannot be used.
enum class FailureReason
{
    notFound,
    refused,
    alreadyUsed,
    disconnected
};

/// Port that cannot be used; its name is empty if no port has this identifier.
struct PortFailure
{
    PortInfo port;
    FailureReason reason = FailureReason::notFound;

    bool operator==(const PortFailure&) const = default;
};

/// Called for each complete message received, by a thread that belongs to the port.
using Receiver = std::function<void(std::span<const std::uint8_t>)>;

/// Open input. Its destruction closes it: it waits for the end of a delivery, and nothing is delivered afterwards.
/// It must not be destroyed by its own receiver.
class InputPort
{
public:
    InputPort() = default;
    InputPort(const InputPort&) = delete;
    InputPort& operator=(const InputPort&) = delete;
    virtual ~InputPort() = default;

    [[nodiscard]] virtual const PortInfo& info() const noexcept = 0;
};

/// Open output, used by one thread at a time. Its destruction closes it.
class OutputPort
{
public:
    OutputPort() = default;
    OutputPort(const OutputPort&) = delete;
    OutputPort& operator=(const OutputPort&) = delete;
    virtual ~OutputPort() = default;

    [[nodiscard]] virtual const PortInfo& info() const noexcept = 0;

    /// Sends one complete message; false if the port can no longer be used, or if the caller gives anything else than one
    /// complete message, which is a fault of the program. May block. True does not prove that the message left: some
    /// systems do not report it. A disappearance is known from the list of ports.
    [[nodiscard]] virtual bool send(std::span<const std::uint8_t> message) = 0;
};

/// Ports of the system, used from one thread.
class Ports
{
public:
    Ports() = default;
    Ports(const Ports&) = delete;
    Ports& operator=(const Ports&) = delete;
    virtual ~Ports() = default;

    [[nodiscard]] virtual std::vector<PortInfo> inputs() const = 0;
    [[nodiscard]] virtual std::vector<PortInfo> outputs() const = 0;

    [[nodiscard]] virtual std::variant<std::unique_ptr<InputPort>, PortFailure> openInput(const std::string& identifier,
                                                                                        Receiver receiver) = 0;
    /// Fails with alreadyUsed if the list has this output and this process still holds a port for it, even a disconnected
    /// one. Some systems refuse a second opening of an input too.
    [[nodiscard]] virtual std::variant<std::unique_ptr<OutputPort>, PortFailure> openOutput(const std::string& identifier) = 0;

    /// Replaces the function called when a port appears or disappears, on the thread that uses this object; an empty one
    /// stops the calls.
    virtual void onListChange(std::function<void()> listener) = 0;
};

} // namespace superjx::midi
