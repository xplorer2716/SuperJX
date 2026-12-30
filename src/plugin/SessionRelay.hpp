// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/EditorSession.hpp"
#include "plugin/ControllerSettings.hpp"
#include "plugin/MidiSettings.hpp"

#include <juce_events/juce_events.h>

#include <array>
#include <atomic>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace superjx::plugin
{

/// What a side of the connection does.
enum class PortStatus
{
    notChosen,
    open,
    failed
};

/// State of one side of the connection, with the name of the port that is open or that failed, if it has one.
struct PortState
{
    PortStatus status = PortStatus::notChosen;
    midi::PortInfo port;

    bool operator==(const PortState&) const = default;
};

/// Why the sound of a project was not sent: the failure of its output, or, without any, the lack of SysEx.
struct UnsentSound
{
    std::optional<midi::PortFailure> failure;

    bool operator==(const UnsentSound&) const = default;
};

/// Told by a relay, on the message thread. It can call the relay and remove itself, but not destroy the relay.
class RelayListener
{
public:
    RelayListener() = default;
    RelayListener(const RelayListener&) = delete;
    RelayListener& operator=(const RelayListener&) = delete;
    virtual ~RelayListener() = default;

    /// The sound has changed; the new values are read in the session.
    virtual void soundChanged(const editor::SoundChange& change) = 0;

    /// A port, the channel or the transport has changed.
    virtual void connectionChanged() = 0;
};

/// Keeps the editing session while windows come and go: applies its messages on the message thread, remembers the state of the
/// ports, and tells the window, if there is one. Every function belongs to the message thread.
class SessionRelay final : private editor::SessionObserver
{
public:
    /// The descriptions, the ports and the host, if there is one, must live longer. No port is used before the first choice of
    /// one of them.
    SessionRelay(const jx10::ParameterSet& parameterSet, midi::Ports& systemPorts, editor::HostChanges* host = nullptr,
                 std::function<midi::TimePoint()> clock = midi::Clock::now, editor::HostPlaying* hostPlaying = nullptr);

    /// Replaces the listener; null for none.
    void setListener(RelayListener* newListener);

    /// Sound being edited. The connection is changed by the functions below only, so that the listener is told.
    [[nodiscard]] editor::EditorSession& session() noexcept;
    [[nodiscard]] const editor::EditorSession& session() const noexcept;

    [[nodiscard]] const jx10::ParameterSet& descriptions() const noexcept;

    /// Ports of the system now.
    [[nodiscard]] std::vector<midi::PortInfo> availablePorts(editor::PortDirection direction) const;
    [[nodiscard]] PortState portState(editor::PortDirection direction) const;

    /// Last failure of a side that is not open, with the name of the port, if there is one.
    [[nodiscard]] std::optional<midi::PortFailure> failure(editor::PortDirection direction) const;

    /// Tells whether a port is chosen for the other input: both cannot share it.
    [[nodiscard]] bool isUsedByOtherInput(editor::PortDirection direction, const std::string& identifier) const;

    /// False, without any change, if the other input uses this port.
    bool choosePort(editor::PortDirection direction, const std::string& identifier);
    void closePort(editor::PortDirection direction);
    void chooseTransport(editor::Transport transport);

    /// Pause after each message. The listener is not told, since no window shows it.
    void chooseDelay(midi::Duration delay);

    /// Tells whether a choice of a Patch or of a Tone that loses edits must be confirmed.
    [[nodiscard]] bool confirmsLoss() const noexcept;
    void chooseLossConfirmation(bool isOn);

    /// Channel from 1 to 16; another one is refused, with false.
    [[nodiscard]] bool chooseChannel(int channel);

    /// Settings that the user has chosen. A port that has failed or gone stays chosen. Any thread can ask for them.
    [[nodiscard]] MidiSettings settings() const;

    /// Restores settings, without sending a message to the synthesizer and without telling of a choice. A port is found by
    /// its identifier, else by its name if one port only has it; else its side has failed, under the saved name.
    void applySettings(const MidiSettings& saved);

    /// Lets the windows offer a controller input: the application calls it before its window opens, and a plugin never does.
    void offerController() noexcept;
    [[nodiscard]] bool offersController() const noexcept;

    /// Settings of the controller input that the user has chosen; those of the application only.
    [[nodiscard]] ControllerSettings controllerSettings() const;

    /// Restores the settings of the controller input as applySettings() does, which comes first. A port that the other input
    /// uses is a failure.
    void applyController(const ControllerSettings& saved);

    /// Takes the choices that the user has made together, except that of the confirmation, and tells one choice. A port that stays the same is not closed. False,
    /// without any change, if both inputs have the same port.
    [[nodiscard]] bool accept(const MidiSettings& midi, const ControllerSettings& controller);

    /// Text of the sound and of the settings, for the project of a host. Any thread can ask for it.
    [[nodiscard]] std::string projectText();

    /// Replaces the sound and the settings by those of a project, without telling of a choice, and sends the sound if the output
    /// of the project is open. False if the text has a fault: nothing changes then.
    bool loadProject(std::string_view text);

    /// Sends the whole sound. False without an open output, or with a transport that cannot carry it.
    bool sendSound();

    /// What prevented the sending of the sound of a project, until a whole sound is sent.
    [[nodiscard]] const std::optional<UnsentSound>& unsentSound() const noexcept;

    /// Tells whether a change or a sound was not sent because of NRPN, until SysEx is chosen or, after a while, a change is sent.
    [[nodiscard]] bool isSendingBlocked() const noexcept;

    /// Why the last project was refused; empty if it was not.
    [[nodiscard]] const std::string& projectFault() const noexcept;

    /// Replaces the function called after each choice of a setting; an empty one stops the calls.
    void onChoice(std::function<void()> function);

    /// Replaces the function called after each change of the sound, whether there is a window or not; an empty one stops the
    /// calls.
    void onSoundChange(std::function<void(const editor::SoundChange&)> function);

private:
    /// Joins the requests of the other threads into one call on the message thread; cancels it at its destruction.
    class Dispatcher final : private juce::AsyncUpdater
    {
    public:
        explicit Dispatcher(std::function<void()> action);
        ~Dispatcher() override;
        void request();

    private:
        void handleAsyncUpdate() override;

        const std::function<void()> dispatch;
    };

    /// Calls an action regularly on the message thread, until its destruction.
    class HostReader final : private juce::Timer
    {
    public:
        explicit HostReader(std::function<void()> action);

    private:
        void timerCallback() override;

        const std::function<void()> read;
    };

    void soundChanged(const editor::SoundChange& change) override;
    void portFailed(editor::PortDirection direction, const midi::PortFailure& failure) override;

    /// What the relay knows of one side of the connection.
    struct Side
    {
        std::optional<midi::PortInfo> chosen;
        std::optional<midi::PortFailure> failure;
    };

    [[nodiscard]] Side& sideOf(editor::PortDirection direction) noexcept;
    [[nodiscard]] const Side& sideOf(editor::PortDirection direction) const noexcept;
    [[nodiscard]] std::optional<midi::PortInfo> openPort(editor::PortDirection direction) const;
    void useTransport(editor::Transport transport);
    void useController(const ControllerSettings& settings);
    void noteSending(const editor::SoundChange& change);
    void tellConnection();
    void tellChoice();
    /// Whether both ports of the synthesizer are open.
    [[nodiscard]] bool isConnected() const;

    /// Loads the first Patch if a choice of the user has just opened both ports, and nothing is known nor edited.
    void loadFirstPatch(bool wasConnected);

    void open(editor::PortDirection direction, const std::string& identifier);
    void close(editor::PortDirection direction);
    void restore(editor::PortDirection direction, const std::optional<midi::PortInfo>& saved);
    void setChosenPort(editor::PortDirection direction, const std::optional<midi::PortInfo>& port);

    const jx10::ParameterSet& parameters;
    midi::Ports& ports;
    RelayListener* listener = nullptr;
    // The chosen ports are written by the message thread only, which needs the lock for this alone
    mutable std::mutex chosenMutex;
    std::array<Side, 3> sides;
    std::atomic<bool> isLossConfirmed{true}; ///< Read by any thread, with the settings.
    bool isControllerOffered = false;
    ControllerSettings controllerChoices; ///< Without the port, which is that of its side.
    std::string refusedProject;
    std::optional<UnsentSound> unsent;
    const std::function<midi::TimePoint()> now;
    std::optional<midi::TimePoint> blockedAt; ///< Last time that NRPN prevented a sending.
    std::function<void()> choiceMade;
    std::function<void(const editor::SoundChange&)> soundHasChanged;
    // The order of the members ends the session, hence its requests, before what receives them
    Dispatcher dispatcher;
    editor::EditorSession editingSession;
    std::optional<HostReader> hostReader; // Only with a host
};

} // namespace superjx::plugin
