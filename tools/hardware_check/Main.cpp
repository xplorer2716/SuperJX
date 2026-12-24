// SPDX-License-Identifier: AGPL-3.0-or-later
#include "hardware_check/HardwareCheck.hpp"
#include "hardware_check/StreamTerminal.hpp"
#include "midi_juce/JucePorts.hpp"

#include <juce_audio_devices/juce_audio_devices.h>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#if JUCE_WINDOWS
    #define NOMINMAX
    #include <windows.h>
#endif

namespace
{

using namespace superjx;

/// Loop of the JUCE message thread, which is the main one (RQ-MID-010, DEC-MID-002, DEC-MID-006).
class JuceLoop final : public hardware_check::MessageLoop
{
public:
    // RQ-MID-007
    midi::TimePoint now() const override { return midi::Clock::now(); }

    // RQ-MID-010, DEC-MID-006: the changes of the list of devices come through this loop
    void run(midi::Duration duration) override
    {
        const auto time = std::chrono::duration_cast<std::chrono::milliseconds>(duration);
        juce::MessageManager::getInstance()->runDispatchLoopUntil(static_cast<int>(time.count()));
    }
};

/// Makes the console show the names of the ports, which are in UTF-8, until the end of the program (RQ-MID-001).
class Utf8Console final
{
public:
#if JUCE_WINDOWS
    // RQ-MID-001
    Utf8Console() : previous(GetConsoleOutputCP()) { SetConsoleOutputCP(CP_UTF8); }

    // RQ-MID-001: the console remains after the program
    ~Utf8Console() { SetConsoleOutputCP(previous); }

    Utf8Console(const Utf8Console&) = delete;
    Utf8Console& operator=(const Utf8Console&) = delete;

private:
    const UINT previous;
#endif
};

/// Runs the check on the devices of the system, with a report in the current folder; gives the exit code (RQ-MID-010).
int check()
{
    [[maybe_unused]] const Utf8Console console;
    const juce::ScopedJuceInitialiser_GUI gui;
    const auto date = juce::Time::getCurrentTime();
    const auto file = juce::File::getCurrentWorkingDirectory().getChildFile("superjx-hardware-check-"
                                                                          + date.formatted("%Y%m%d-%H%M%S") + ".txt");
    std::ofstream report(std::filesystem::path(file.getFullPathName().toWideCharPointer()), std::ios::binary);
    const auto path = file.getFullPathName().toStdString();
    if (!report)
    {
        std::cout << "The report cannot be written: " << path << std::endl;
        return EXIT_FAILURE;
    }
    std::cout << "Report: " << path << std::endl;

    midi_juce::JucePorts ports;
    hardware_check::StreamTerminal terminal(std::cin, std::cout);
    JuceLoop loop;
    hardware_check::HardwareCheck steps(jx10::ParameterSet::vecoven3(), ports, terminal, loop, report,
                                        date.formatted("%Y-%m-%d %H:%M:%S").toStdString());
    const auto ending = steps.run();
    std::cout << "Report: " << path << std::endl;
    return ending == hardware_check::Ending::portFailure ? EXIT_FAILURE : EXIT_SUCCESS;
}

} // namespace

// RQ-MID-001, RQ-MID-010: everything is closed when check() returns. A normal end would then wait for the thread that still
// reads the console, until the user presses Enter.
int main()
{
    const int code = check();
    std::cout.flush();
    std::_Exit(code);
}
