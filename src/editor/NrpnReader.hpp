// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/Change.hpp"
#include "jx10/ParameterSet.hpp"

#include <array>
#include <optional>
#include <variant>
#include <vector>

namespace superjx::editor
{

/// Controller of a MIDI message, without its channel.
struct ControllerValue
{
    int number = 0;
    int value = 0;

    bool operator==(const ControllerValue&) const = default;
};

/// Change of a Tone parameter made by an NRPN message.
struct NrpnChange
{
    std::optional<Target> tone; ///< Nothing for both Tones.
    int number = 0;             ///< SysEx number of the parameter.
    int value = 0;

    bool operator==(const NrpnChange&) const = default;
};

/// What a controller makes with those before it: nothing yet, a change, or a value of another number, with this number, that
/// have no meaning for the sound and go together.
using NrpnReading = std::variant<std::monostate, NrpnChange, std::vector<ControllerValue>>;

/// Reads the NRPN changes of a port, one controller at a time.
class NrpnReader
{
public:
    /// The descriptions must live longer.
    explicit NrpnReader(const jx10::ParameterSet& descriptions) noexcept;

    /// Tells whether a controller is a part of a number or one of its values.
    [[nodiscard]] static bool reads(int controller) noexcept;

    /// Reads one of these controllers, on a channel from 0 to 15.
    [[nodiscard]] NrpnReading read(int channel, ControllerValue controller);

    /// Forgets the numbers received, for another port.
    void restart() noexcept;

private:
    /// Last number received on a channel; a half that never came is missing.
    struct Number
    {
        bool isRegistered = false; ///< RPN, and not NRPN.
        std::optional<int> high;
        std::optional<int> low;
    };

    [[nodiscard]] const jx10::Parameter* describedBy(const Number& number) const noexcept;

    static constexpr std::size_t channelCount = 16;

    const jx10::ParameterSet& parameters;
    std::array<Number, channelCount> numbers{};
};

} // namespace superjx::editor
