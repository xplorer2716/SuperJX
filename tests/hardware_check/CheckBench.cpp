// SPDX-License-Identifier: AGPL-3.0-or-later
#include "CheckBench.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace superjx::tests
{

namespace
{

// Real time given to the sending thread at each turn of the loop
constexpr std::chrono::milliseconds realTurn{1};
constexpr std::chrono::hours longestCheck{1};

// The three controllers of an NRPN change
constexpr std::size_t nrpnMessageCount = 3;

/// Tells whether a line holds a text (RQ-MID-012).
bool holds(const std::string& line, const std::string& text)
{
    return line.find(text) != std::string::npos;
}

} // namespace

// RQ-MID-012
const midi::PortInfo CheckBench::port{"id-1", "MIDI Interface"};

// RQ-MID-012
ScriptedTerminal::ScriptedTerminal(const midi::SimulatedPorts& simulatedPorts) : ports(simulatedPorts) {}

// RQ-MID-012
void ScriptedTerminal::show(const std::string& line)
{
    shown.push_back(line);
    if (holds(line, "by SysEx on"))
        messagesPerValue = 1;
    else if (holds(line, "by NRPN with"))
        messagesPerValue = nrpnMessageCount;
    else if (holds(line, "LPF Cutoff = "))
        awaitedCount = ports.sent(CheckBench::port.identifier).size() + messagesPerValue;
    if (steps.empty() || !holds(line, steps.front().text))
        return;
    const auto step = std::move(steps.front());
    steps.pop_front();
    if (step.answer)
        typed.push_back(*step.answer);
    if (step.action)
        actions.push_back(step.action);
}

// RQ-MID-012
std::optional<std::string> ScriptedTerminal::takeLine()
{
    if (typed.empty())
        return std::nullopt;
    auto line = std::move(typed.front());
    typed.pop_front();
    return line;
}

// RQ-MID-012
bool ScriptedTerminal::isClosed() const
{
    return isEnded && steps.empty();
}

// RQ-MID-012
SimulatedLoop::SimulatedLoop(ScriptedTerminal& scriptedTerminal, const midi::SimulatedPorts& simulatedPorts)
    : terminal(scriptedTerminal), ports(simulatedPorts)
{
}

// RQ-MID-012
midi::TimePoint SimulatedLoop::now() const
{
    if (std::this_thread::get_id() != messageThread)
        ++sendingThreadCalls;
    return midi::TimePoint(midi::Duration(elapsed.load()));
}

// RQ-MID-012: for each message that leaves, the journal asks the time before the sending and after its return
bool SimulatedLoop::isSendingNoted() const
{
    constexpr int callsPerMessage = 2;
    return sendingThreadCalls % callsPerMessage == 0;
}

// RQ-MID-012: once the output has the message, its sending returns soon, so that this wait ends
void SimulatedLoop::run(midi::Duration duration)
{
    if (ports.waitUntilSent(CheckBench::port.identifier, terminal.awaitedCount, realTurn))
        while (!isSendingNoted())
            std::this_thread::yield();
    elapsed += duration.count();
    if (now().time_since_epoch() > longestCheck)
        throw std::runtime_error("the check waits for something that the test does not give");
    for (const auto& action : std::exchange(terminal.actions, {}))
        action();
}

// RQ-MID-012
CheckBench::CheckBench()
{
    ports.addInput(port);
    ports.addOutput(port);
}

// RQ-MID-012: the output is released before the end of the check, which waits for the message being sent
hardware_check::Ending CheckBench::run(const Steps& steps)
{
    terminal.steps.assign(steps.begin(), steps.end());
    hardware_check::HardwareCheck check(jx10::ParameterSet::vecoven3(), ports, terminal, loop, report, "2026-12-23 12:00:00");
    const auto ending = check.run();
    ports.releaseSending(port.identifier);
    return ending;
}

// RQ-MID-007, RQ-MID-012
void CheckBench::receive(const midi::Bytes& message)
{
    REQUIRE(ports.receive(port.identifier, message));
}

// RQ-MID-012
std::vector<midi::Bytes> CheckBench::sent() const
{
    return ports.sent(port.identifier);
}

// RQ-MID-012
std::vector<std::string> CheckBench::reported(const std::string& text) const
{
    std::vector<std::string> found;
    std::istringstream lines(report.str());
    for (std::string line; std::getline(lines, line);)
        if (holds(line, text))
            found.push_back(line);
    return found;
}

// RQ-MID-012
bool CheckBench::wasShown(const std::string& text) const
{
    return std::ranges::any_of(terminal.shown, [&](const std::string& line) { return holds(line, text); });
}

// RQ-MID-012
Steps join(const std::vector<Steps>& parts)
{
    Steps all;
    for (const auto& part : parts)
        all.insert(all.end(), part.begin(), part.end());
    return all;
}

// RQ-MID-001, RQ-MID-012
Steps choices(int control, int upper, int lower)
{
    return {{"Number of the MIDI input", "1", {}},
            {"Number of the MIDI output", "1", {}},
            {"CONTROL CHANNEL", std::to_string(control), {}},
            {"UPPER CHANNEL", std::to_string(upper), {}},
            {"LOWER CHANNEL", std::to_string(lower), {}},
            {"Check the LPF cutoff", "y", {}}};
}

// RQ-MID-002, RQ-MID-003, RQ-MID-012
Steps toneAnswers(const std::string& sysEx, const std::vector<std::string>& nrpn)
{
    Steps steps{{"Press Enter when", "", {}}, {"Did the sound", sysEx, {}}};
    for (const auto& answer : nrpn)
        steps.push_back({"Did the sound", answer, {}});
    return steps;
}

} // namespace superjx::tests
