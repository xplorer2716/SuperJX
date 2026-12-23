// SPDX-License-Identifier: AGPL-3.0-or-later
#include "hardware_check/StreamTerminal.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <sstream>
#include <streambuf>
#include <string>
#include <thread>

using superjx::hardware_check::StreamTerminal;
using namespace std::chrono_literals;

namespace
{

// Long enough never to be reached by a test that passes
constexpr std::chrono::seconds timeLimit{10};

/// Waits for the end of the input; false after the time limit (RQ-MID-012).
bool waitForEnd(const StreamTerminal& terminal)
{
    const auto end = std::chrono::steady_clock::now() + timeLimit;
    while (!terminal.isClosed() && std::chrono::steady_clock::now() < end)
        std::this_thread::sleep_for(1ms);
    return terminal.isClosed();
}

/// Keyboard on which nobody types until its end (RQ-MID-012).
class SilentKeyboard final : public std::streambuf
{
public:
    /// Ends the input (RQ-MID-012).
    void end()
    {
        const std::lock_guard lock(mutex);
        isEnded = true;
        changed.notify_all();
    }

protected:
    // RQ-MID-012
    int_type underflow() override
    {
        std::unique_lock lock(mutex);
        changed.wait(lock, [this] { return isEnded; });
        return traits_type::eof();
    }

private:
    std::mutex mutex;
    std::condition_variable changed;
    bool isEnded = false;
};

} // namespace

SCENARIO("The lines typed are given in their order", "[RQ-MID-012]")
{
    GIVEN("an input of two lines, one of which has the end of Windows")
    {
        std::istringstream input("first\r\n\n");
        std::ostringstream output;
        StreamTerminal terminal(input, output);

        WHEN("the input is at its end")
        {
            REQUIRE(waitForEnd(terminal));
            THEN("both lines can still be taken, then nothing")
            {
                CHECK(terminal.takeLine() == "first");
                CHECK(terminal.takeLine() == "");
                CHECK(terminal.takeLine() == std::nullopt);
            }
        }
        WHEN("a line is shown")
        {
            terminal.show("text");
            THEN("it is written with its end")
            {
                CHECK(output.str() == "text\n");
            }
            REQUIRE(waitForEnd(terminal));
        }
    }
}

SCENARIO("A user who types nothing blocks nobody", "[RQ-MID-012][DEC-MID-006]")
{
    GIVEN("a terminal whose input gives nothing")
    {
        SilentKeyboard keyboard;
        std::istream input(&keyboard);
        std::ostringstream output;
        StreamTerminal terminal(input, output);

        WHEN("a line is asked for")
        {
            const auto line = terminal.takeLine();
            const bool wasClosed = terminal.isClosed();
            keyboard.end();
            THEN("the answer comes at once, and the terminal is closed only at the end of the input")
            {
                CHECK(line == std::nullopt);
                CHECK_FALSE(wasClosed);
                CHECK(waitForEnd(terminal));
            }
            REQUIRE(waitForEnd(terminal));
        }
    }
}
