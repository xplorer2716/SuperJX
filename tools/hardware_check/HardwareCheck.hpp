// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "editor/EditorSession.hpp"
#include "hardware_check/Journal.hpp"
#include "hardware_check/RecordingPorts.hpp"
#include "hardware_check/Surroundings.hpp"
#include "jx10/ParameterSet.hpp"
#include "jx10/SysEx.hpp"

#include <atomic>
#include <cstddef>
#include <functional>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace superjx::hardware_check
{

/// How the check ended.
enum class Ending
{
    complete,
    stoppedByUser,
    portFailure
};

/// Channels set in the MIDI menu of the JX-10, from 1 to 16.
struct Channels
{
    int control = 0;
    int upper = 0;
    int lower = 0;
};

/// One way to send a value by NRPN, since no document gives the right one.
struct NrpnVariant
{
    int channel = 0;
    int valueController = 0;

    bool operator==(const NrpnVariant&) const = default;
};

/// Ways to try, in their order: the one of the editing session first, and each of them once.
[[nodiscard]] std::vector<NrpnVariant> nrpnVariants(const Channels& channels);

/// Questions and messages of the check on a real JX-10. It changes the LPF cutoff, one value for each change,
/// then sends whole Patches, each part if the user agrees.
/// Every function belongs to the message thread, which it never blocks while it waits.
class HardwareCheck final : private editor::SessionObserver
{
public:
    /// Everything must live longer than this object. The report is written as the check goes on, so that an interrupted
    /// program leaves it too.
    HardwareCheck(const jx10::ParameterSet& parameterDescriptions, midi::Ports& systemPorts, Terminal& userTerminal,
                  MessageLoop& messageLoop, std::ostream& reportStream, const std::string& date);

    /// Runs the check once, until its end, a port failure or the wish of the user; the summary is written in every case.
    [[nodiscard]] Ending run();

private:
    struct Stop;

    struct ToneResult
    {
        editor::Target target = editor::Target::toneA;
        std::optional<bool> isSysExHeard;
        std::vector<NrpnVariant> triedVariants;
        std::optional<NrpnVariant> heardVariant;
    };

    /// What the JX-10 showed after the sending of a whole Patch.
    struct PatchResult
    {
        std::size_t dataSize = 0;
        bool isNameShown = false;
        int keyModeAnswer = 0;
        int benderRange = 0;
    };

    using SendValue = std::function<void(int value)>;
    using SendMessage = std::function<void(const midi::Bytes& message)>;

    void soundChanged(const editor::SoundChange& change) override;
    void portFailed(editor::PortDirection direction, const midi::PortFailure& failure) override;

    // Steps
    void introduce();
    void openPorts();
    void chooseChannels();
    void checkTone(editor::Target target);
    void checkNrpn(ToneResult& result);
    [[nodiscard]] bool tryVariant(ToneResult& result, const NrpnVariant& variant, const SendValue& send);
    void checkPatches();
    [[nodiscard]] bool receivePatch();
    [[nodiscard]] PatchResult checkPatch(const SendMessage& send, const jx10::SoundMessage& patch);
    void checkProgramNumber(const SendMessage& send, const jx10::ProgramMessage& program, const std::string& patchName);
    void listen();
    void conclude(Ending ending);

    // Sending
    [[nodiscard]] bool isHeard(const std::string& way, const SendValue& send);
    void withOutput(const std::function<void(const SendMessage&)>& work);
    void sendBySession(editor::ParameterId parameter, int value, std::size_t messageCount);
    [[nodiscard]] std::vector<midi::Bytes> nrpnMessages(editor::Target target, const NrpnVariant& variant, int value) const;

    // Dialogue
    [[nodiscard]] std::string ask(const std::string& question);
    [[nodiscard]] bool askYesOrNo(const std::string& question);
    [[nodiscard]] int askNumber(const std::string& question, int lowest, int highest);
    [[nodiscard]] std::optional<midi::PortInfo> askPort(const std::string& kind, const std::vector<midi::PortInfo>& list,
                                                       bool canBeNone);

    // Waiting
    void stopIfFailed() const;
    void letWork();
    [[nodiscard]] bool waitUntil(const std::function<bool()>& isDone, midi::Duration limit);
    [[nodiscard]] std::optional<std::string> waitForLine(std::optional<midi::TimePoint> end);

    // Report
    void say(const std::string& text);
    void write(midi::TimePoint time, const std::string& text);
    void writeMessages();
    void keepPatch(const midi::Bytes& bytes);

    const jx10::ParameterSet& descriptions;
    const jx10::Parameter& cutoff;
    Terminal& terminal;
    MessageLoop& loop;
    std::ostream& report;
    const midi::TimePoint start;
    Journal journal;
    RecordingPorts ports;
    std::atomic<bool> isDispatchRequested = false;
    std::optional<std::string> failureText;
    bool isListening = false;
    std::optional<midi::PortInfo> input;
    std::optional<midi::PortInfo> output;
    std::optional<Channels> channels;
    std::vector<ToneResult> results;
    std::optional<jx10::SoundMessage> receivedPatch;
    std::optional<jx10::ProgramMessage> receivedProgram;
    std::vector<PatchResult> patchResults;
    std::optional<bool> isProgramFollowed;
    std::size_t receivedCount = 0;
    std::size_t possibleRepetitionCount = 0;
    editor::EditorSession session; // Last member: it uses the others until its end
};

} // namespace superjx::hardware_check
