// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi_juce/Reservation.hpp"

#include <algorithm>
#include <mutex>
#include <set>
#include <utility>

namespace superjx::midi_juce
{

namespace
{

/// Outputs in use in the process (RQ-MID-010, DEC-MID-002).
struct UsedOutputs
{
    std::mutex mutex;
    std::set<std::string> identifiers;
};

/// The only list of the process (RQ-MID-010).
UsedOutputs& usedOutputs()
{
    static UsedOutputs used;
    return used;
}

} // namespace

// RQ-MID-010, DEC-MID-002: JUCE would let two sessions share an output, each with its own delay.
std::unique_ptr<Reservation> Reservation::take(const std::string& identifier)
{
    auto& used = usedOutputs();
    const std::scoped_lock lock(used.mutex);
    if (!used.identifiers.insert(identifier).second)
        return nullptr;
    return std::unique_ptr<Reservation>(new Reservation(identifier));
}

// RQ-MID-010
Reservation::Reservation(const std::string& output)
    : identifier(output)
{
}

// RQ-MID-010
Reservation::~Reservation()
{
    auto& used = usedOutputs();
    const std::scoped_lock lock(used.mutex);
    used.identifiers.erase(identifier);
}

// RQ-MID-001, RQ-MID-010
std::variant<midi::PortInfo, midi::PortFailure> findPort(const std::vector<midi::PortInfo>& ports, const std::string& identifier)
{
    const auto found = std::ranges::find(ports, identifier, &midi::PortInfo::identifier);
    if (found == ports.end())
        return midi::PortFailure{{identifier, {}}, midi::FailureReason::notFound};
    return *found;
}

// RQ-MID-010, DEC-MID-002
std::variant<ReservedOutput, midi::PortFailure> reserveOutput(const std::vector<midi::PortInfo>& outputs,
                                                              const std::string& identifier)
{
    const auto found = findPort(outputs, identifier);
    if (const auto* failure = std::get_if<midi::PortFailure>(&found))
        return *failure;
    const auto& info = std::get<midi::PortInfo>(found);
    auto reservation = Reservation::take(identifier);
    if (reservation == nullptr)
        return midi::PortFailure{info, midi::FailureReason::alreadyUsed};
    return ReservedOutput{info, std::move(reservation)};
}

} // namespace superjx::midi_juce
