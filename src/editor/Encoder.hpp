// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/Change.hpp"
#include "jx10/ParameterSet.hpp"
#include "midi/Ports.hpp"

#include <optional>
#include <vector>

namespace superjx::editor
{

/// How the changes of the Tones are sent.
enum class Transport
{
    sysEx,
    nrpn
};

/// Why a value cannot be sent with the chosen transport.
enum class Unavailability
{
    unknownNumber, ///< The sound has no such value.
    patchByNrpn,   ///< NRPN reaches no Patch parameter and no Patch name.
    noNrpnNumber,  ///< A character of a Tone name or an undescribed byte.
    wholeByNrpn    ///< NRPN has no message for a whole Tone or Patch.
};

/// Writes the messages of one transport.
class Encoder
{
public:
    Encoder() = default;
    Encoder(const Encoder&) = delete;
    Encoder& operator=(const Encoder&) = delete;
    virtual ~Encoder() = default;

    /// Reason why this value of the sound cannot be sent, or nothing if it can.
    [[nodiscard]] virtual std::optional<Unavailability> unavailability(ParameterId parameter) const noexcept = 0;

    /// Messages that leave together for one change. The value must be one that this encoder can send, from 0 to 127, and the
    /// channel from 0 to 15.
    [[nodiscard]] virtual std::vector<midi::Bytes> encode(ParameterId parameter, int value, int channel) const = 0;

    /// Reason why a whole Tone or Patch cannot be sent, or nothing if it can.
    [[nodiscard]] virtual std::optional<Unavailability> wholeUnavailability() const noexcept = 0;

    /// Messages that give one value to both Tones at once; none if the transport has no such message for this number.
    [[nodiscard]] virtual std::vector<midi::Bytes> encodeForBothTones(int number, int value, int channel) const = 0;
};

/// One IPR message for each change; it can send every value, and whole sounds.
class SysExEncoder final : public Encoder
{
public:
    [[nodiscard]] std::optional<Unavailability> unavailability(ParameterId parameter) const noexcept override;
    [[nodiscard]] std::vector<midi::Bytes> encode(ParameterId parameter, int value, int channel) const override;
    [[nodiscard]] std::optional<Unavailability> wholeUnavailability() const noexcept override;
    [[nodiscard]] std::vector<midi::Bytes> encodeForBothTones(int number, int value, int channel) const override;

    /// APR message of a whole Tone or Patch, whose values are in the order of their numbers.
    [[nodiscard]] std::vector<midi::Bytes> encodeWhole(Target target, jx10::Bytes values, int channel) const;
};

/// Three controllers for each change; it can send the Tone parameters that have a control number.
class NrpnEncoder final : public Encoder
{
public:
    /// The descriptions must live longer than this object.
    explicit NrpnEncoder(const jx10::ParameterSet& descriptions) noexcept;

    [[nodiscard]] std::optional<Unavailability> unavailability(ParameterId parameter) const noexcept override;
    [[nodiscard]] std::vector<midi::Bytes> encode(ParameterId parameter, int value, int channel) const override;
    [[nodiscard]] std::optional<Unavailability> wholeUnavailability() const noexcept override;
    [[nodiscard]] std::vector<midi::Bytes> encodeForBothTones(int number, int value, int channel) const override;

private:
    [[nodiscard]] std::optional<int> controlNumber(ParameterId parameter) const noexcept;

    const jx10::ParameterSet& parameters;
};

} // namespace superjx::editor
