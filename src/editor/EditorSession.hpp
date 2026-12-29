// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/SessionCore.hpp"
#include "midi/Ports.hpp"
#include "midi/SendingThread.hpp"

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace superjx::editor
{

/// Side of a port.
enum class PortDirection
{
    input,     ///< From the synthesizer.
    output,    ///< To the synthesizer.
    controller ///< From a keyboard, a controller or a DAW, whose messages play the synthesizer.
};

/// Told of what happens in a session, on the message thread and without any lock. It can call the session, to change a value
/// or choose a port for example, but not destroy it.
class SessionObserver
{
public:
    SessionObserver() = default;
    SessionObserver(const SessionObserver&) = delete;
    SessionObserver& operator=(const SessionObserver&) = delete;
    virtual ~SessionObserver() = default;

    /// Called once for each target of an accepted change, and for each target that a received message changes or leaves
    /// unconfirmed.
    virtual void soundChanged(const SoundChange& change) = 0;

    /// A port cannot be opened or has gone. The session goes on without it.
    virtual void portFailed(PortDirection direction, const midi::PortFailure& failure) = 0;
};

/// Sound being edited, kept equal to the one of the synthesizer through the chosen ports. It is the starting sound, and no
/// port is open, at first.
/// Every function belongs to the message thread.
class EditorSession
{
public:
    /// The descriptions, the ports and the observer must live longer than this object. The ports are not used before the
    /// first choice of one of them; this object is then the only listener of their list.
    ///
    /// The function given asks the owner to call dispatch() later, on the message thread. Any thread can call it, until the
    /// destructor returns; it must neither wait for the message thread, nor call dispatch() itself, nor throw. The owner must
    /// cancel a request still pending when it destroys the session: dispatch() must not be called on a destroyed session.
    ///
    /// The host, if there is one, must live longer too. Its changes and what it plays are read by another thread while an output is open.
    EditorSession(const jx10::ParameterSet& descriptions, midi::Ports& systemPorts, SessionObserver& sessionObserver,
                  std::function<void()> dispatchRequest, HostChanges* hostChanges = nullptr, HostPlaying* hostPlaying = nullptr);
    EditorSession(const EditorSession&) = delete;
    EditorSession& operator=(const EditorSession&) = delete;

    /// Closes the ports, after the message being sent at most. Nothing is applied nor told afterwards.
    ~EditorSession();

    /// Applies what the other threads have brought. It is called after each request.
    void dispatch();

    /// Applies and tells what the host has changed. The owner calls it regularly if there is a host; it does nothing while an
    /// output is open, since the changes are then read and sent without the message thread, and told by dispatch().
    void readHostChanges();

    /// Keeps a value, tells it, and sends it if its origin, the transport and the output allow it. While the link is on, a
    /// parameter of a Tone that the user changes takes the same value in the other one. Refuses, with false, a
    /// number that the sound does not have, a value above 127, and the origin of the synthesizer, whose values come by the
    /// input only.
    [[nodiscard]] bool change(ParameterId parameter, int value, Origin origin);

    /// Turns the A+B link on or off; no value changes.
    void setLink(bool isOn);
    [[nodiscard]] bool isLinked() const;

    /// Gives all the values and the name of a Tone to the other one, tells it, and sends it whole if the transport and the
    /// output allow it. Refuses, with false, a target that is not a Tone.
    [[nodiscard]] bool copyTone(Target source);

    /// Names a Tone or the Patch, completed with spaces, tells it, and sends it as change() does. Refuses, with false, a
    /// name that the JX-10 cannot have: too long, or with a character that is not from 20H to 7EH.
    [[nodiscard]] bool setName(Target target, std::string_view name);

    /// Sets both parameters that hold the key mode of the Patch, tells it, and sends them as change() does.
    void chooseKeyMode(KeyMode mode);

    /// Sets the parameters that hold the bend range of the Patch, tells it, and sends them as change() does. Refuses, with
    /// false, a range other than 2, 3, 4, 7 or 12 semitones.
    [[nodiscard]] bool chooseBendRange(int semitones);

    /// Replaces the whole sound by that of a project, forgets what waits to be sent, and tells it. It sends nothing. The sizes
    /// must be those of the sound, and only a value that a whole Patch can lack can be unknown.
    void replaceSound(const SoundValues& values);

    /// Whole sound, with what the host has changed until now. Any thread can ask for it.
    [[nodiscard]] SoundValues sound();

    /// Sends the whole Patch. Its unknown values, which an old file does not have, become 0, which is told. False if the
    /// transport or the lack of an output prevents it.
    [[nodiscard]] bool sendPatch();

    /// Sends the whole sound in place of all that waits: the Patch, Tone A, then Tone B. Its unknown values become 0, which is
    /// told. False if the transport or the lack of an output prevents it.
    [[nodiscard]] bool sendSound();

    /// Makes the synthesizer load a Patch, which it then sends, and tells that the whole sound is unconfirmed. Refuses, with false, a
    /// number that is not from 0 to 63, or without an open output.
    [[nodiscard]] bool choosePatch(int number);

    /// Makes the synthesizer load a Tone, which it then sends, and tells it. Refuses, with false, a target that is not a Tone, a
    /// number that is not from 0 to 99, or if the transport or the lack of an output prevents it.
    [[nodiscard]] bool chooseTone(Target tone, int number);

    /// Tells whether this choice of a Patch or of a Tone would lose a change made since the loading, on any side, that of the host
    /// included even if it waits to be read.
    [[nodiscard]] bool wouldLoseEdits(Target chosen);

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

    /// Sets the pause after each message.
    void setDelay(midi::Duration delay);
    [[nodiscard]] midi::Duration delay() const;

    /// Applies to the changes that wait too. Those that it cannot carry are kept but no longer sent: true if there are some.
    bool chooseTransport(Transport newTransport);
    [[nodiscard]] Transport transport() const;

    /// Channel from 1 to 16; another one is refused, with false. Applies to the changes that wait too.
    [[nodiscard]] bool chooseChannel(int number);
    [[nodiscard]] int channel() const;

    /// Closes the current port, even if it is the same one, then opens this one; a failure is told to the observer. For an
    /// output, what waits is dropped, and the message being sent is waited for.
    void chooseInput(const std::string& identifier);
    void chooseOutput(const std::string& identifier);

    /// Opens the input of a controller in the same way. What it plays is sent without the message thread.
    void chooseController(const std::string& identifier);

    void closeInput();
    void closeOutput();
    void closeController();

    /// Channel from 1 to 16 of what the controller plays, or nothing to follow the control channel; another one is refused, with
    /// false.
    [[nodiscard]] bool choosePlayingChannel(std::optional<int> number);
    [[nodiscard]] std::optional<int> playingChannel() const;

    /// Chooses whether "all notes off" is sent before what would lose the end of a held note.
    void setNoteRelease(bool isOn);
    [[nodiscard]] bool releasesNotes() const;

    /// Replaces the controllers that change the sound, each one from 0 to 119, instead of being played.
    void assignControllers(std::vector<ControllerAssignment> assignments);

    /// Keeps the controllers away from a parameter that the user is moving, until nothing is given.
    void holdParameter(std::optional<ParameterId> parameter);

    /// Open port, or nothing.
    [[nodiscard]] std::optional<midi::PortInfo> input() const;
    [[nodiscard]] std::optional<midi::PortInfo> output() const;
    [[nodiscard]] std::optional<midi::PortInfo> controller() const;

    /// Messages that passed through a side since the start, without the active sensing ones; it starts again at 0 after a very
    /// long time.
    [[nodiscard]] std::uint32_t messageCount(PortDirection direction) const noexcept;

private:
    bool sendAndTell(const std::vector<SoundChange>& changes);
    void listenToPorts();
    void closeMissingPorts();
    void wakeSending();

    midi::Ports& ports;
    SessionObserver& observer;
    bool isListening = false;
    std::atomic<std::uint32_t> inputMessages{0};
    std::atomic<std::uint32_t> controllerMessages{0};
    // The order of the members closes the input, the sending thread with its output, then the state
    SessionCore core;
    std::optional<midi::PortInfo> outputInfo;
    std::optional<midi::SendingThread> sending;
    std::unique_ptr<midi::InputPort> openedInput;
    std::unique_ptr<midi::InputPort> openedController;
};

} // namespace superjx::editor
