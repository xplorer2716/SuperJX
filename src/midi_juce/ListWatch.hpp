// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi/Ports.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace superjx::midi_juce
{

/// Tells the open ports that their device has left the list. Used from one thread.
class ListWatch final
{
public:
    enum class Direction
    {
        input,
        output
    };

    /// The port is followed as long as this is held.
    using Following = std::shared_ptr<const std::function<void()>>;

    /// Follows an open port: the function is called once, when its device leaves the list. It must not open a port.
    [[nodiscard]] Following follow(Direction direction, const std::string& identifier, std::function<void()> onLoss);

    /// Replaces the function called after each change of the list; an empty one stops the calls.
    void setListener(std::function<void()> function);

    /// Compares the ports that are followed with the new lists, then calls the listener, which can destroy this object.
    void listChanged(const std::vector<midi::PortInfo>& inputs, const std::vector<midi::PortInfo>& outputs);

private:
    struct Followed
    {
        Direction direction;
        std::string identifier;
        std::weak_ptr<const std::function<void()>> onLoss;
    };

    std::vector<Followed> followed;
    std::function<void()> listener;
};

} // namespace superjx::midi_juce
