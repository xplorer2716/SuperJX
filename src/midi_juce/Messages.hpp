// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <cstdint>
#include <optional>
#include <span>

namespace superjx::midi_juce
{

/// JUCE message made of these bytes; nothing if they are not exactly one complete message.
[[nodiscard]] std::optional<juce::MidiMessage> toJuceMessage(std::span<const std::uint8_t> bytes);

/// Bytes of a message, valid as long as the message is not changed.
[[nodiscard]] std::span<const std::uint8_t> bytesOf(const juce::MidiMessage& message);
std::span<const std::uint8_t> bytesOf(juce::MidiMessage&&) = delete;

} // namespace superjx::midi_juce
