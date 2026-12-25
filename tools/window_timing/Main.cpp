// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Measures the time between a change received from a simulated synthesizer and the end of its drawing in a real window
// (RQ-GUI-016, TASK-GUI-007). Usage: superjx_window_timing [seconds], 60 at first. The window must stay visible, on a screen
// that is on: when nobody looks at a virtual machine, even an empty window is drawn a few times per second only. The program
// tries one first, and then says that it cannot measure. Exit code: 0 met, 1 not met, 2 not measured.
#include "midi/SimulatedPorts.hpp"
#include "plugin/Processor.hpp"
#include "plugin/SessionRelay.hpp"
#include "plugin/ui/EditorWindow.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>

namespace
{

using namespace superjx;
using Clock = std::chrono::steady_clock;
using Milliseconds = std::chrono::duration<double, std::milli>;

constexpr std::chrono::milliseconds period{20}; ///< Delay of RQ-MID-005, that is 50 changes per second.
constexpr double limit = 100;                   ///< RQ-GUI-016, in milliseconds.
constexpr double median = 0.5;
constexpr double percentile = 0.95;
constexpr double lowestRate = 30; ///< Drawings per second of an empty window below which the computer is measured, not SuperJX.
constexpr int defaultSeconds = 60;
constexpr int notMeasured = 2;
constexpr int valueCount = 128;
constexpr auto measuredParameter = "tone.env1.attack"; // drawn by its slider, its envelope and the main display
const midi::PortInfo input{"in", "SIMULATED"};

/// Moments of the changes, by the thread that sends them, and times until they are drawn, by the message thread
/// (RQ-GUI-016).
class Journal
{
public:
    /// Notes a change just before it is received, hence before its notification: the times are a little too long.
    void sending()
    {
        const std::lock_guard lock(mutex);
        moments.push_back(Clock::now());
    }

    /// Notes that the changes up to the last one with this value are drawn.
    void drawn(int value)
    {
        const std::lock_guard lock(mutex);
        const auto now = Clock::now();
        std::size_t end = moments.size();
        while (end > times.size() && static_cast<int>((end - 1) % valueCount) != value)
            --end;
        for (std::size_t index = times.size(); index < end; ++index)
            times.push_back(Milliseconds(now - moments[index]).count());
    }

    /// Prints the result; true if the requirement is met.
    [[nodiscard]] bool report()
    {
        const std::lock_guard lock(mutex);
        std::cout << moments.size() << " changes, " << times.size() << " drawn\n";
        if (times.empty() || times.size() != moments.size())
            return false;
        std::ranges::sort(times);
        const auto at = [this](double share) { return times[static_cast<std::size_t>(share * static_cast<double>(times.size() - 1))]; };
        std::cout << "median " << at(median) << " ms, 95 % " << at(percentile) << " ms, longest " << times.back() << " ms\n";
        return at(percentile) <= limit;
    }

private:
    std::mutex mutex;
    std::vector<Clock::time_point> moments;
    std::vector<double> times;
};

/// Holds the window of the plugin, and is told of the end of each of its drawings (RQ-GUI-016).
class Probe final : public juce::Component
{
public:
    Probe(plugin::ui::EditorWindow& window, const plugin::SessionRelay& sessionRelay, editor::ParameterId measured,
          Journal& timeJournal)
        : relay(sessionRelay), parameter(measured), journal(timeJournal)
    {
        addAndMakeVisible(window);
        setSize(window.getWidth(), window.getHeight());
    }

    /// Called by JUCE once everything below is drawn (RQ-GUI-016).
    void paintOverChildren(juce::Graphics&) override
    {
        if (const auto value = relay.session().value(parameter))
            journal.drawn(*value);
    }

private:
    const plugin::SessionRelay& relay;
    const editor::ParameterId parameter;
    Journal& journal;
};

/// Window without any content, drawn again as often as the system accepts it: what the computer can do at best at this
/// moment, whatever SuperJX draws (RQ-GUI-016).
class Reference final : public juce::Component
{
public:
    Reference() { setSize(side, side); }

    /// Mean number of drawings per second since the first one.
    [[nodiscard]] double rate() const
    {
        const auto elapsed = std::chrono::duration<double>(lastDrawing - firstDrawing).count();
        return elapsed > 0 ? drawings / elapsed : 0;
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll();
        lastDrawing = Clock::now();
        if (++drawings == 0)
            firstDrawing = lastDrawing;
    }

private:
    static constexpr int side = 200;
    int drawings = -1; // the first one only starts the count
    Clock::time_point firstDrawing;
    Clock::time_point lastDrawing;
    const juce::VBlankAttachment refresh{this, [this](double) { repaint(); }};
};

/// Shows a component as a window of the system, or hides it (RQ-GUI-016).
void showWindow(juce::Component& component, bool isShown)
{
    if (isShown)
        component.addToDesktop(juce::ComponentPeer::windowHasTitleBar | juce::ComponentPeer::windowAppearsOnTaskbar);
    else
        component.removeFromDesktop();
    component.setVisible(isShown);
}

/// Lets the reference run, then sends the changes one after the other and stops the message loop (RQ-GUI-016).
void sendChanges(Reference& reference, Probe& probe, midi::SimulatedPorts& ports, int number, std::size_t count, Journal& journal)
{
    constexpr std::chrono::milliseconds pauseAround{500}; // first drawing of the window, and last change
    constexpr std::chrono::seconds referenceTime{2};
    std::this_thread::sleep_for(referenceTime);
    juce::MessageManager::callAsync(
        [&reference, &probe]
        {
            showWindow(reference, false);
            showWindow(probe, true);
        });
    std::this_thread::sleep_for(pauseAround);
    auto next = Clock::now();
    for (std::size_t index = 0; index < count; ++index, next += period)
    {
        std::this_thread::sleep_until(next);
        const jx10::ParameterMessage change{editor::addressOf(editor::Target::toneB, 0),
                                            {{number, static_cast<int>(index % valueCount)}}};
        journal.sending();
        static_cast<void>(ports.receive(input.identifier, jx10::encode(change)));
    }
    std::this_thread::sleep_for(pauseAround);
    juce::MessageManager::getInstance()->stopDispatchLoop();
}

} // namespace

int main(int argumentCount, char** arguments)
{
    const int seconds = argumentCount > 1 ? std::atoi(arguments[1]) : defaultSeconds;
    const auto count = static_cast<std::size_t>(std::chrono::seconds(std::max(1, seconds)) / period);
    const juce::ScopedJuceInitialiser_GUI gui;
    const auto& descriptions = jx10::ParameterSet::vecoven3();
    const int number = descriptions.find(measuredParameter)->sysexNumber;

    midi::SimulatedPorts ports;
    ports.addInput(input);
    plugin::SessionRelay relay(descriptions, ports);
    relay.choosePort(editor::PortDirection::input, input.identifier);
    plugin::Processor processor;
    plugin::ui::EditorWindow window(processor, relay);
    Journal journal;
    Probe probe(window, relay, {editor::Target::toneB, number}, journal);
    probe.setTopLeftPosition(0, 0);
    Reference reference;
    showWindow(reference, true);

    std::thread sender([&] { sendChanges(reference, probe, ports, number, count, journal); });
    juce::MessageManager::getInstance()->runDispatchLoop();
    sender.join();

    const int last = static_cast<int>((count - 1) % valueCount);
    const auto shown = window.content().mainDisplay().line(1);
    std::cout << "last value sent " << last << ", second line: " << shown << '\n';
    std::cout << "empty window: " << reference.rate() << " drawings per second\n";
    const bool isMet = journal.report() && relay.session().value({editor::Target::toneB, number}) == last;
    if (reference.rate() < lowestRate)
    {
        std::cout << "RQ-GUI-016 cannot be measured on this screen now\n";
        return notMeasured;
    }
    std::cout << (isMet ? "RQ-GUI-016 is met\n" : "RQ-GUI-016 is NOT met\n");
    return isMet ? EXIT_SUCCESS : EXIT_FAILURE;
}
