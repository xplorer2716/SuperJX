// SPDX-License-Identifier: AGPL-3.0-or-later
#include "hardware_check/StreamTerminal.hpp"

#include <deque>
#include <mutex>
#include <thread>
#include <utility>

namespace superjx::hardware_check
{

/// Lines read by the thread and not yet taken (DEC-MID-006).
struct StreamTerminal::Lines
{
    std::mutex mutex; // Protects all that follows
    std::deque<std::string> waiting;
    bool isClosed = false;
};

// RQ-MID-010, DEC-MID-006: the reading of a console cannot be interrupted, so that the thread is left alone at the end
StreamTerminal::StreamTerminal(std::istream& input, std::ostream& output) : screen(output), lines(std::make_shared<Lines>())
{
    std::thread([&input, shared = lines]
                {
                    // cppcheck-suppress accessMoved ; wrong: getline empties the line before it writes (RQ-BLD-007)
                    for (std::string line; std::getline(input, line);)
                    {
                        if (line.ends_with('\r'))
                            line.pop_back();
                        const std::lock_guard lock(shared->mutex);
                        shared->waiting.push_back(std::move(line));
                    }
                    const std::lock_guard lock(shared->mutex);
                    shared->isClosed = true;
                })
        .detach();
}

// RQ-MID-010
void StreamTerminal::show(const std::string& line)
{
    screen << line << std::endl;
}

// DEC-MID-006
std::optional<std::string> StreamTerminal::takeLine()
{
    const std::lock_guard lock(lines->mutex);
    if (lines->waiting.empty())
        return std::nullopt;
    auto line = std::move(lines->waiting.front());
    lines->waiting.pop_front();
    return line;
}

// RQ-MID-010
bool StreamTerminal::isClosed() const
{
    const std::lock_guard lock(lines->mutex);
    return lines->isClosed;
}

} // namespace superjx::hardware_check
