// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/HostPlaying.hpp"

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace superjx::plugin
{

/// Line of the messages played by the host, from the audio thread to the sending thread, without a lock.
class HostNotes final : public editor::HostPlaying
{
public:
    /// Messages that can wait; the next ones are lost.
    static constexpr int capacity = 2048;

    /// Adds the messages of an audio block that can be played, in their order. Only the audio thread calls it; it
    /// neither waits nor allocates.
    void add(const juce::MidiBuffer& block) noexcept;

    [[nodiscard]] bool isCalled() const noexcept override;
    [[nodiscard]] editor::HostPlayed take() override;
    void forget() noexcept override;

private:
    struct Entry
    {
        std::array<std::uint8_t, 3> bytes{};
        std::uint8_t size = 0;
    };

    juce::AbstractFifo places{capacity + 1};
    std::array<Entry, capacity + 1> entries;
    std::atomic<bool> hasCalled{false};
    std::atomic<bool> hasLost{false};
};

} // namespace superjx::plugin
