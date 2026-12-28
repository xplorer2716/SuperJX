// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "hardware_check/HardwareCheck.hpp"
#include "hardware_check/Surroundings.hpp"
#include "midi/SimulatedPorts.hpp"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <deque>
#include <functional>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace superjx::tests
{

/// What the simulated user does when a line with this text is shown.
struct Step
{
    std::string text;
    std::optional<std::string> answer;
    std::function<void()> action; ///< Done by the message loop, later.
};

using Steps = std::vector<Step>;

/// User who follows a list of steps, in its order, then types nothing more.
class ScriptedTerminal final : public hardware_check::Terminal
{
public:
    /// The ports must live longer than this object.
    explicit ScriptedTerminal(const midi::SimulatedPorts& simulatedPorts);

    void show(const std::string& line) override;
    [[nodiscard]] std::optional<std::string> takeLine() override;
    [[nodiscard]] bool isClosed() const override;

    std::deque<Step> steps;
    std::vector<std::string> shown;
    std::vector<std::function<void()>> actions;
    bool isEnded = false; ///< Nothing more can be typed.
    std::size_t awaitedCount = 0; ///< Messages that will have left when the last announced value is sent.

private:
    const midi::SimulatedPorts& ports;
    std::size_t messagesPerValue = 0;
    std::deque<std::string> typed;
};

/// Message loop whose time is simulated. The sending thread of the session is a real one: the loop lets real time pass only
/// while an announced value has not left, or is not yet noted as such in the journal. It throws after a very long time, so that a check that waits for ever ends.
class SimulatedLoop final : public hardware_check::MessageLoop
{
public:
    SimulatedLoop(ScriptedTerminal& scriptedTerminal, const midi::SimulatedPorts& simulatedPorts);

    [[nodiscard]] midi::TimePoint now() const override;
    void run(midi::Duration duration) override;

private:
    [[nodiscard]] bool isSendingNoted() const;

    ScriptedTerminal& terminal;
    const midi::SimulatedPorts& ports;
    const std::thread::id messageThread = std::this_thread::get_id();
    mutable std::atomic<int> sendingThreadCalls = 0;
    std::atomic<midi::Duration::rep> elapsed = 0;
};

/// Check on two simulated ports of the same interface.
struct CheckBench
{
    static const midi::PortInfo port;

    midi::SimulatedPorts ports;
    ScriptedTerminal terminal{ports};
    SimulatedLoop loop{terminal, ports};
    std::ostringstream report;

    CheckBench();

    /// Runs the whole check with this user.
    [[nodiscard]] hardware_check::Ending run(const Steps& steps);

    /// Delivers a message as the JX-10 does.
    void receive(const midi::Bytes& message);

    [[nodiscard]] std::vector<midi::Bytes> sent() const;

    /// Lines of the report that hold this text.
    [[nodiscard]] std::vector<std::string> reported(const std::string& text) const;

    /// Tells whether a line that holds this text was shown.
    [[nodiscard]] bool wasShown(const std::string& text) const;
};

/// Steps one after the other.
[[nodiscard]] Steps join(const std::vector<Steps>& parts);

/// Choice of the first input, the first output, these channels and the check of the LPF cutoff.
[[nodiscard]] Steps choices(int control = 1, int upper = 2, int lower = 3);

/// Answers about one Tone: to the SysEx question, then to each NRPN question.
[[nodiscard]] Steps toneAnswers(const std::string& sysEx, const std::vector<std::string>& nrpn);

} // namespace superjx::tests
