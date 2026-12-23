// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/Change.hpp"
#include "editor/Encoder.hpp"
#include "jx10/ParameterSet.hpp"
#include "midi/Ports.hpp"
#include "midi/SendQueue.hpp"
#include "midi/SendingThread.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <optional>
#include <span>
#include <variant>
#include <vector>

namespace superjx::editor
{

/// Control channels, as the JX-10 numbers them.
inline constexpr int lowestChannel = 1;
inline constexpr int highestChannel = 16;

/// Received messages that can wait for the message thread. A MIDI cable gives at most 312 useful messages per second (10 bytes
/// at 31250 baud): this is more than 13 seconds without the message thread, for less than 1 MB. Beyond, the oldest message is
/// lost, since the last value of a parameter is the one that counts, and the whole sound becomes unconfirmed.
inline constexpr std::size_t maximumInboxSize = 4096;

/// Values of the sound being edited, with what waits to be sent and to be applied, under one lock. It has no port, no thread
/// and no clock: the time is an argument. The state changes on the message thread only; what the other threads bring waits
/// until this thread asks for it.
class SessionCore final : public midi::MessageSource
{
public:
    /// Holds the starting sound at first, which is unconfirmed and never sent by itself. The descriptions must live longer than this object. The function given asks for a
    /// dispatch on the message thread: any thread can call it, without a lock; it must neither wait for the message thread
    /// nor throw. It is not called again before the dispatch has started.
    SessionCore(const jx10::ParameterSet& descriptions, std::function<void()> dispatchRequest);

    // Called by the message thread

    /// Keeps a value and queues it if its origin, the transport and the output allow it. Refuses, with false, a number that
    /// the sound does not have, a value above 127, and the origin of the synthesizer, whose values come by an input.
    [[nodiscard]] bool change(ParameterId parameter, int value, Origin origin);

    /// Current value, or nothing if it is unknown.
    [[nodiscard]] std::optional<int> value(ParameterId parameter) const;

    /// Last program number received for this target, counted from 0.
    [[nodiscard]] std::optional<int> program(Target target) const;

    /// Tells whether the values may differ from those of the synthesizer, until its whole Tone or Patch is received: at
    /// first, after a program change of this target or of the Patch, or after the loss of a message.
    [[nodiscard]] bool isUnconfirmed(Target target) const;

    /// Reason why a value cannot be sent with the chosen transport, or nothing if it can.
    [[nodiscard]] std::optional<Unavailability> unavailability(ParameterId parameter) const;

    void setDelay(midi::Duration delay);
    void chooseTransport(Transport transport);

    /// Channel from 1 to 16; another one is refused, with false.
    [[nodiscard]] bool chooseChannel(int number);

    /// Accepts the changes to send from now on. The sending thread of the previous output must have ended.
    void startOutput();

    /// Drops what waits to be sent, and accepts nothing more until the next start.
    void stopOutput();

    /// Makes the messages received until now ignored, and gives the number of the next opening of an input.
    std::uint64_t changeInput();

    /// Allows a new request, and gives the number of messages to apply. A dispatch applies no more, so that it ends even if
    /// messages arrive without interruption.
    [[nodiscard]] std::size_t startDispatch();

    /// Takes the failure of the current output, if there is one.
    [[nodiscard]] std::optional<midi::PortFailure> takeFailure();

    /// Applies the oldest received message, and gives what to tell: nothing if it changes nothing or if there is none, and
    /// one change for each target otherwise. A loss of messages is told before.
    [[nodiscard]] std::vector<SoundChange> applyNext();

    // Called by the thread of an input

    /// Keeps a message received by the input with this opening number, until it is applied.
    void receive(std::uint64_t opening, std::span<const std::uint8_t> bytes);

    // Called by the sending thread

    [[nodiscard]] midi::NextMessages next(midi::TimePoint now) override;
    void sent(midi::TimePoint start, midi::TimePoint returned, std::size_t byteCount) override;
    void failed(const midi::PortFailure& failure) override;

private:
    /// Order of the receptions, of the changes and of the sendings, which a clock could not tell apart.
    using Moment = std::uint64_t;

    struct Cell
    {
        std::optional<int> value;
        Moment changedOrSentAt = 0; ///< Last change made on this side, or end of its sending if it is later.
    };

    struct Sound
    {
        std::vector<Cell> cells; ///< One for each SysEx number.
        std::optional<int> program;
        bool isUnconfirmed = true;
    };

    /// Messages about the sound being edited; a bulk dump is about the memory of the synthesizer.
    using SoundEdit = std::variant<jx10::ParameterMessage, jx10::ProgramMessage, jx10::SoundMessage>;

    struct ReceivedMessage
    {
        std::uint64_t opening = 0;
        Moment receivedAt = 0;
        SoundEdit content;
    };

    struct OutputFailure
    {
        std::uint64_t opening = 0;
        midi::PortFailure failure;
    };

    void keepReceived(std::uint64_t opening, SoundEdit message);

    /// Asks for a dispatch, after the release of the lock, unless one is already on its way.
    void askDispatch(std::unique_lock<std::mutex> lock);

    // Called with the lock held
    [[nodiscard]] Sound& soundOf(Target target) noexcept;
    [[nodiscard]] const Sound& soundOf(Target target) const noexcept;
    [[nodiscard]] bool holds(ParameterId parameter) const noexcept;
    [[nodiscard]] Cell& cellOf(ParameterId parameter) noexcept;
    [[nodiscard]] const Encoder& chosenEncoder() const noexcept;
    void write(ParameterId parameter, int newValue) noexcept;
    [[nodiscard]] std::vector<SoundChange> doubtWholeSound();
    [[nodiscard]] bool isNewerHere(ParameterId parameter, Moment receivedAt) noexcept;
    [[nodiscard]] bool assignReceived(ParameterId parameter, std::optional<int> newValue, Moment receivedAt);
    [[nodiscard]] std::vector<SoundChange> apply(const jx10::ParameterMessage& message, Moment receivedAt);
    [[nodiscard]] std::vector<SoundChange> apply(const jx10::SoundMessage& message, Moment receivedAt);
    [[nodiscard]] std::vector<SoundChange> apply(const jx10::ProgramMessage& message, Moment receivedAt);

    const std::function<void()> requestDispatch;
    const SysExEncoder sysExEncoder;
    const NrpnEncoder nrpnEncoder;

    mutable std::mutex mutex; // Protects all that follows
    std::array<Sound, targetCount> sounds;
    midi::SendQueue queue;
    std::optional<ParameterId> beingSent;
    Transport chosenTransport = Transport::sysEx;
    int channel = 0; // From 0 to 15, as in the messages
    bool isOutputOpen = false;
    std::uint64_t outputOpening = 0;
    std::uint64_t inputOpening = 0;
    Moment lastMoment = 0;
    std::deque<ReceivedMessage> inbox;
    bool isMessageLost = false;
    std::optional<OutputFailure> outputFailure;
    bool isDispatchRequested = false;
};

} // namespace superjx::editor
