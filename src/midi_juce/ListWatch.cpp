// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi_juce/ListWatch.hpp"

#include <algorithm>
#include <utility>

namespace superjx::midi_juce
{

// RQ-MID-010, DEC-MID-002
ListWatch::Following ListWatch::follow(Direction direction, const std::string& identifier, std::function<void()> onLoss)
{
    auto following = std::make_shared<const std::function<void()>>(std::move(onLoss));
    std::erase_if(followed, [](const Followed& entry) { return entry.onLoss.expired(); });
    followed.push_back({direction, identifier, following});
    return following;
}

// RQ-MID-010
void ListWatch::setListener(std::function<void()> function)
{
    listener = std::move(function);
}

// RQ-MID-010, DEC-MID-002: the ports are told first, so that the listener finds them lost and can open them again.
void ListWatch::listChanged(const std::vector<midi::PortInfo>& inputs, const std::vector<midi::PortInfo>& outputs)
{
    std::erase_if(followed, [&](const Followed& entry) {
        const auto& ports = entry.direction == Direction::input ? inputs : outputs;
        if (std::ranges::find(ports, entry.identifier, &midi::PortInfo::identifier) != ports.end())
            return false;
        if (const auto onLoss = entry.onLoss.lock())
            (*onLoss)();
        return true;
    });

    // A copy, since the listener can replace itself or destroy this object
    if (const auto call = listener)
        call();
}

} // namespace superjx::midi_juce
