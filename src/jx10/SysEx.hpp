// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "jx10/ParameterSet.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace superjx::jx10
{

using Bytes = std::vector<std::uint8_t>;

/// Tone A or Tone B; a Patch always uses upper.
enum class Group
{
    upper = 1,
    lower = 2
};

/// Where a message goes: channel from 0 to 15, level and group.
struct Address
{
    int channel = 0;
    Level level = Level::tone;
    Group group = Group::upper;

    bool operator==(const Address&) const = default;
};

/// New raw value of the parameter with this SysEx number.
struct ParameterChange
{
    int number = 0;
    int value = 0;

    bool operator==(const ParameterChange&) const = default;
};

/// Changes of parameters (IPR message).
struct ParameterMessage
{
    Address address;
    std::vector<ParameterChange> changes;

    bool operator==(const ParameterMessage&) const = default;
};

/// Choice of a Tone or of a Patch, counted from 0 (PGR message).
struct ProgramMessage
{
    Address address;
    int number = 0;

    bool operator==(const ProgramMessage&) const = default;
};

/// All the bytes of a Tone or of a Patch, each at the place of its SysEx number (APR message).
struct SoundMessage
{
    Address address;
    Bytes data;

    /// Raw value of a SysEx number, or nothing if the message does not hold it.
    [[nodiscard]] std::optional<int> valueOf(int number) const noexcept;

    bool operator==(const SoundMessage&) const = default;
};

/// Number of bytes of a whole Tone or Patch in the message that the JX-10 sends.
[[nodiscard]] std::size_t soundSize(Level level) noexcept;

/// Number of bytes of a whole Patch that the manuals give, accepted too: 33H and 34H are missing.
inline constexpr std::size_t documentedPatchSize = 51;

/// Memory that holds a Tone of a bulk dump.
enum class Memory
{
    internal = 1,
    cartridge = 2
};

/// One Tone of a bulk dump, counted from 0 (BLD message).
struct BulkToneMessage
{
    int channel = 0;
    Memory memory = Memory::internal;
    int number = 0;
    Bytes data;

    bool operator==(const BulkToneMessage&) const = default;
};

/// Why a message is refused.
enum class Refusal
{
    format,
    length,
    value
};

using Message = std::variant<ParameterMessage, ProgramMessage, SoundMessage, BulkToneMessage>;

/// Bytes to send; throws std::out_of_range for a number or a size that does not fit.
[[nodiscard]] Bytes encode(const Message& message);

/// Content of one message, or the first reason to refuse it.
[[nodiscard]] std::variant<Message, Refusal> decode(std::span<const std::uint8_t> bytes);

/// Complete SysEx messages of a file or stream, without the bytes around them.
[[nodiscard]] std::vector<Bytes> splitMessages(std::span<const std::uint8_t> stream);

} // namespace superjx::jx10
