// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/Change.hpp"
#include "editor/Encoder.hpp"
#include "editor/HostChanges.hpp"
#include "editor/HostPlaying.hpp"
#include "editor/NrpnReader.hpp"
#include "editor/SoundChoices.hpp"
#include "jx10/ParameterSet.hpp"
#include "midi/Ports.hpp"
#include "midi/SendQueue.hpp"
#include "midi/SendingThread.hpp"

#include <array>
#include <atomic>
#include <bitset>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <optional>
#include <span>
#include <string_view>
#include <variant>
#include <vector>

namespace superjx::editor
{

/// Control channels, as the JX-10 numbers them.
inline constexpr int lowestChannel = 1;
inline constexpr int highestChannel = 16;

/// Last numbers, counted from 0, of the internal Patches and of the Tones of the JX-10.
inline constexpr int highestPatchNumber = 63;
inline constexpr int highestToneNumber = 99;

/// Received messages that can wait for the message thread. A MIDI cable gives at most 312 useful messages per second (10 bytes
/// at 31250 baud): this is more than 13 seconds without the message thread, for less than 1 MB. Beyond, the oldest message is
/// lost, since the last value of a parameter is the one that counts, and the whole sound becomes unconfirmed.
inline constexpr std::size_t maximumInboxSize = 4096;

/// Entries of played messages that can wait for the sending thread. Beyond, the output blocks: they are all lost, and "all
/// notes off" replaces them.
inline constexpr std::size_t maximumPlayedCount = 4096;

/// Time left to the JX-10 for its whole answer to a Patch chosen in the window. It takes 160 ms, and up to 360 ms after choices in
/// quick succession.
inline constexpr std::chrono::milliseconds longestAnswer{500};

/// Values of the sound being edited, with what waits to be sent and to be applied, under one lock. It has no port, no thread
/// and no clock: the time is an argument. The state changes on the message thread only; what the other threads bring waits
/// until this thread asks for it.
class SessionCore final : public midi::MessageSource
{
public:
    /// Holds the starting sound at first, which is unconfirmed and never sent by itself. The descriptions must live longer than this object. The function given asks for a
    /// dispatch on the message thread: any thread can call it, without a lock; it must neither wait for the message thread
    /// nor throw. It is not called again before the dispatch has started. The host, if there is one, must live longer too.
    SessionCore(const jx10::ParameterSet& descriptions, std::function<void()> dispatchRequest, HostChanges* hostChanges = nullptr,
                HostPlaying* hostPlaying = nullptr);

    // Called by the message thread

    /// Keeps a value and queues it if its origin, the transport and the output allow it. Gives what to tell, one change for
    /// each target: both Tones for a parameter that the user changes while the link is on. Refuses, with nothing to tell, a
    /// number that the sound does not have, a value above 127, and the origin of the synthesizer, whose values come by an
    /// input.
    [[nodiscard]] std::vector<SoundChange> change(ParameterId parameter, int value, Origin origin);

    /// Turns the A+B link on or off; no value changes.
    void setLink(bool isOn);
    [[nodiscard]] bool isLinked() const;

    /// Gives all the values and the name of a Tone to the other one, and queues it whole if the transport and the output
    /// allow it. Gives what to tell: nothing for a target that is not a Tone.
    [[nodiscard]] std::vector<SoundChange> copyTone(Target source);

    /// Names a Tone or the Patch, completed with spaces, and queues its characters as change() does. Gives what to tell:
    /// nothing if the JX-10 cannot have this name, which is then refused.
    [[nodiscard]] std::vector<SoundChange> setName(Target target, std::string_view name);

    /// Sets both parameters that hold the key mode of the Patch, and queues them as change() does. Gives what to tell.
    [[nodiscard]] std::vector<SoundChange> chooseKeyMode(KeyMode mode);

    /// Sets the parameters that hold the bend range of the Patch, and queues them as change() does. Gives what to tell:
    /// nothing if the JX-10 does not have this range, which is then refused.
    [[nodiscard]] std::vector<SoundChange> chooseBendRange(int semitones);

    /// Applies what the host has changed, each change alone, and queues it as change() does. The sending thread does the same
    /// before each message; takeHostChanges() gives what to tell.
    void readHost();

    /// Takes what to tell of the changes of the host applied until now: at most one change for each target.
    [[nodiscard]] std::vector<SoundChange> takeHostChanges();

    /// Replaces the whole sound by that of a project, forgets what waits to be sent and what the host has changed until now,
    /// and gives what to tell. The sizes must be those of the sound, and only a value that a whole Patch can lack can be
    /// unknown. It sends nothing.
    [[nodiscard]] std::vector<SoundChange> replaceSound(const SoundValues& values);

    /// Whole sound, with what the host has changed until now. Any thread can ask for it.
    [[nodiscard]] SoundValues sound();

    /// Queues the whole Patch. Its unknown values, which an old file does not have, become 0: gives what to tell. Nothing at
    /// all if the transport or the lack of an output prevents it.
    [[nodiscard]] std::optional<std::vector<SoundChange>> sendPatch();

    /// Queues the whole sound in place of all that waits: the Patch, Tone A, then Tone B. Its unknown values become 0: gives
    /// what to tell. Nothing at all if the transport or the lack of an output prevents it.
    [[nodiscard]] std::optional<std::vector<SoundChange>> sendSound();

    /// Makes the synthesizer load a Patch, forgets what waits to be sent, and gives what to tell: the whole sound is unconfirmed
    /// until it arrives. Refuses, with nothing to tell, a number that is not from 0 to 63, or without an open output.
    [[nodiscard]] std::vector<SoundChange> choosePatch(int number);

    /// Makes the synthesizer load a Tone, by its number in the Patch, forgets what waits to be sent for this Tone, and gives
    /// what to tell. Refuses, with nothing to tell, a target that is not a Tone, a number that is not from 0 to 99, or if the
    /// transport or the lack of an output prevents it.
    [[nodiscard]] std::vector<SoundChange> chooseTone(Target tone, int number);

    /// Tells whether this choice of a Patch or of a Tone would lose a change made since the loading, on any side. The Patch comes
    /// with both Tones.
    [[nodiscard]] bool wouldLoseEdits(Target chosen) const;

    /// Current value, or nothing if it is unknown.
    [[nodiscard]] std::optional<int> value(ParameterId parameter) const;

    /// Number of the place loaded last for this target, counted from 0, or nothing if it is not known.
    [[nodiscard]] std::optional<int> program(Target target) const;

    /// Tells whether the values may differ from those of the synthesizer, until its whole Tone or Patch is received: at
    /// first, after a program change of this target or of the Patch, or after the loss of a message.
    [[nodiscard]] bool isUnconfirmed(Target target) const;

    /// Reason why a value cannot be sent with the chosen transport, or nothing if it can.
    [[nodiscard]] std::optional<Unavailability> unavailability(ParameterId parameter) const;

    /// Reason why a whole Tone or Patch cannot be sent with the chosen transport, or nothing if it can.
    [[nodiscard]] std::optional<Unavailability> wholeUnavailability() const;

    void setDelay(midi::Duration delay);
    [[nodiscard]] midi::Duration currentDelay() const;
    /// Drops what waits and cannot leave with this transport; true if there was something.
    bool chooseTransport(Transport transport);
    [[nodiscard]] Transport currentTransport() const;

    /// Channel from 1 to 16; another one is refused, with false.
    [[nodiscard]] bool chooseChannel(int number);
    [[nodiscard]] int currentChannel() const;

    /// Channel from 1 to 16 of what the controller plays, or nothing to follow the control channel; another one is refused, with
    /// false. The held notes are released on the earlier one.
    [[nodiscard]] bool choosePlayingChannel(std::optional<int> number);
    [[nodiscard]] std::optional<int> playingChannel() const;

    /// Chooses whether "all notes off" is sent before what would lose the end of a held note.
    void setNoteRelease(bool isOn);
    [[nodiscard]] bool releasesNotes() const;

    /// Replaces the controllers that change the sound, each one from 0 to 119, instead of being played.
    void assignControllers(std::vector<ControllerAssignment> newAssignments);

    /// Keeps the controllers away from a parameter that the user is moving, until nothing is given.
    void holdParameter(std::optional<ParameterId> parameter);

    /// Accepts the messages to send from now on. The sending thread of the previous output must have ended. The function given
    /// wakes the new one: it is called by any thread, with the lock held, until stopOutput() returns.
    void startOutput(std::function<void()> wakeSending = {});

    /// Drops the changes that wait, releases the held notes, then waits until what was played has left, for this time at most.
    /// Nothing more is accepted.
    void finishOutput(midi::Duration limit);

    /// Drops what waits to be sent, and accepts nothing more until the next start.
    void stopOutput();

    /// Accepts the messages of a controller, and gives the number of this opening.
    std::uint64_t startController();

    /// Releases the held notes, and makes the messages received until now ignored.
    void stopController();

    /// Ends an opening that has failed: no note can be held.
    void abandonController();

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

    // Called by the thread of the controller input

    /// Messages that have left since the start, without the active sensing ones. Any thread can ask for it.
    [[nodiscard]] std::uint32_t sentCount() const noexcept;

    /// Queues a played message, before every change of the sound, or keeps what a message changes until it is applied.
    void receiveController(std::uint64_t opening, std::span<const std::uint8_t> bytes);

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
        bool isEdited = false; ///< Something may have changed since the loading.
    };

    /// Change received by NRPN, on a channel from 0 to 15.
    struct NrpnMessage
    {
        int channel = 0;
        NrpnChange change;
    };

    /// Choice of a Patch by the controller, whose number was sent.
    struct PatchSelection
    {
        int number = 0;
    };

    /// Answer expected from the JX-10 to a program change.
    struct AwaitedAnswer
    {
        int number = 0;
        bool canAskAgain = false;               ///< The Patch was chosen in the window, and asked once only.
        bool hasBegun = false;                  ///< The number of this Patch has come back.
        std::optional<midi::TimePoint> limit{}; ///< Unknown until the program change has left.
    };

    /// Messages about the sound being edited; a bulk dump is about the memory of the synthesizer.
    using SoundEdit = std::variant<jx10::ParameterMessage, jx10::ProgramMessage, jx10::SoundMessage, NrpnMessage>;

    /// Messages of the controller that wait for the message thread.
    using ControllerEdit =
        std::variant<jx10::ParameterMessage, jx10::SoundMessage, NrpnMessage, PatchSelection, ControllerValue>;


    struct ReceivedMessage
    {
        std::uint64_t opening = 0; ///< Of the input that received it.
        Moment receivedAt = 0;
        std::variant<SoundEdit, ControllerEdit> content;
    };

    struct OutputFailure
    {
        std::uint64_t opening = 0;
        midi::PortFailure failure;
    };

    void keepReceived(std::uint64_t opening, SoundEdit message);
    void receiveNumber(std::uint64_t opening, int channelReceived, ControllerValue controller);

    /// Asks for a dispatch, after the release of the lock, unless one is already on its way.
    void askDispatch(std::unique_lock<std::mutex> lock);

    // Called with the lock held
    void keep(std::uint64_t opening, std::variant<SoundEdit, ControllerEdit> content);
    [[nodiscard]] int usedPlayingChannel() const noexcept;
    void play(std::vector<midi::Bytes> together);
    void releaseNotes();

    /// Moves what the host has played into the played line. Gives when to read it again, or nothing without a host that plays.
    [[nodiscard]] std::optional<midi::TimePoint> playHost(midi::TimePoint now);
    void followHostNote(const midi::Bytes& message);
    void endHostNotes();
    void selectPatch(int number);
    [[nodiscard]] std::vector<SoundChange> forgetEarlierPatch(std::optional<int> number, Moment loadedAt);
    void judgeEdits(Target target, Moment loadedAt) noexcept;
    [[nodiscard]] bool isAssigned(int controller) const noexcept;
    [[nodiscard]] bool isHeld(const SoundChoice& choice) const noexcept;
    [[nodiscard]] std::vector<SoundChange> write(ParameterId parameter, int value, Origin origin);
    void applyHost();
    void judgeAnswer(midi::TimePoint now);
    [[nodiscard]] bool isAnswerCut(const AwaitedAnswer& answer) const noexcept;
    [[nodiscard]] midi::NextMessages nextQueued(midi::TimePoint now);
    [[nodiscard]] Sound& soundOf(Target target) noexcept;
    [[nodiscard]] const Sound& soundOf(Target target) const noexcept;
    [[nodiscard]] bool holds(ParameterId parameter) const noexcept;
    [[nodiscard]] Cell& cellOf(ParameterId parameter) noexcept;
    [[nodiscard]] const Encoder& chosenEncoder() const noexcept;
    void write(ParameterId parameter, int newValue) noexcept;
    [[nodiscard]] bool isShared(ParameterId parameter, Origin origin) const noexcept;
    [[nodiscard]] bool isWaiting(ParameterId parameter) const noexcept;
    void queueChange(ParameterId parameter);
    [[nodiscard]] SoundChange writeAndQueue(Target target, const std::vector<jx10::ParameterChange>& values, Origin origin);
    [[nodiscard]] std::vector<jx10::ParameterChange> valuesOf(KeyMode mode) const;
    [[nodiscard]] std::vector<jx10::ParameterChange> valuesOf(BendRange range) const;
    [[nodiscard]] int patchNumber(std::string_view identifier) const;
    void queueWhole(Target target);
    [[nodiscard]] std::vector<SoundChange> completePatch(Origin origin);
    [[nodiscard]] std::vector<midi::Bytes> takeWhole(Target target);
    [[nodiscard]] std::vector<midi::Bytes> takeForBothTones(ParameterId parameter);
    [[nodiscard]] std::vector<SoundChange> doubtWholeSound();
    [[nodiscard]] bool isNewerHere(ParameterId parameter, Moment receivedAt) noexcept;
    [[nodiscard]] bool assignReceived(ParameterId parameter, std::optional<int> newValue, Moment receivedAt);
    [[nodiscard]] std::vector<SoundChange> apply(const jx10::ParameterMessage& message, Moment receivedAt);
    [[nodiscard]] std::vector<SoundChange> apply(const jx10::SoundMessage& message, Moment receivedAt);
    [[nodiscard]] std::vector<SoundChange> apply(const jx10::ProgramMessage& message, Moment receivedAt);
    [[nodiscard]] std::vector<SoundChange> apply(const NrpnMessage& message, Moment receivedAt);
    // Changes of the controller, which are sent
    [[nodiscard]] std::vector<SoundChange> take(const jx10::ParameterMessage& message);
    [[nodiscard]] std::vector<SoundChange> take(const jx10::SoundMessage& message);
    [[nodiscard]] std::vector<SoundChange> take(const NrpnMessage& message);
    [[nodiscard]] std::vector<SoundChange> take(const PatchSelection& selection);
    [[nodiscard]] std::vector<SoundChange> take(const ControllerValue& assigned);

    const jx10::ParameterSet& parameters;
    const std::function<void()> requestDispatch;
    HostChanges* const host;
    HostPlaying* const hostPlayer;
    const SysExEncoder sysExEncoder;
    const NrpnEncoder nrpnEncoder;

    std::atomic<std::uint32_t> sentMessages{0};

    mutable std::mutex mutex; // Protects all that follows
    std::array<Sound, targetCount> sounds;
    midi::SendQueue queue;
    std::vector<ParameterId> beingSent; // Several for a whole sound, or for a value given to both Tones
    Transport chosenTransport = Transport::sysEx;
    bool isLinkOn = false;
    int channel = 0; // From 0 to 15, as in the messages
    std::optional<int> chosenPlayingChannel; // From 0 to 15
    bool isReleaseOn = false;
    bool isOutputOpen = false;
    std::function<void()> wake;
    std::deque<std::vector<midi::Bytes>> played; // Messages that leave together, before the queue
    bool isPlayedLeaving = false;
    std::bitset<128> notesOfHost; ///< Notes that the host holds, as the JX-10 has them.
    bool isPedalOfHostDown = false;
    bool isLeavingCounted = false; ///< What is being sent is not an active sensing message.
    bool acceptsPlayed = false;
    std::condition_variable playedHasLeft;
    std::uint64_t outputOpening = 0;
    std::uint64_t inputOpening = 0;
    NrpnReader inputNumbers;
    bool isControllerOpen = false;
    std::uint64_t controllerOpening = 0;
    NrpnReader controllerNumbers;
    std::vector<ControllerAssignment> assignments;
    std::optional<ParameterId> heldParameter;
    std::optional<AwaitedAnswer> awaitedAnswer; ///< Until its limit.
    Moment patchSelectedAt = 0; ///< Last program change sent, of the window or of the controller.
    Moment lastMoment = 0;
    std::deque<ReceivedMessage> inbox;
    bool isMessageLost = false;
    std::optional<OutputFailure> outputFailure;
    bool isDispatchRequested = false;
    std::vector<SoundChange> untoldHostChanges; // One for each target at most
};

/// Tells whether a message only says that the port is alive, which many keyboards send several times per second.
[[nodiscard]] bool isActiveSensing(std::span<const std::uint8_t> message) noexcept;

} // namespace superjx::editor
