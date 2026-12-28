// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "hardware_check/Surroundings.hpp"

#include <istream>
#include <memory>
#include <ostream>

namespace superjx::hardware_check
{

/// Terminal on two streams, such as those of the console. A thread of its own waits for the lines.
class StreamTerminal final : public Terminal
{
public:
    /// The reading cannot be stopped: the input must live until its end is reached, or until the end of the program.
    StreamTerminal(std::istream& input, std::ostream& output);

    void show(const std::string& line) override;
    [[nodiscard]] std::optional<std::string> takeLine() override;
    [[nodiscard]] bool isClosed() const override;

private:
    struct Lines;

    std::ostream& screen;
    std::shared_ptr<Lines> lines; // Shared with the thread, which can live longer
};

} // namespace superjx::hardware_check
