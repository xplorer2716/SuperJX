// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"

#include <string>

namespace superjx::plugin::ui
{

/// Line of the connection state for the input: its port or its failure, and the control channel. It fills the display.
[[nodiscard]] std::string inputLine(const PortState& state, int channel);

/// Line of the connection state for the output: its port or its failure. It fills the display.
[[nodiscard]] std::string outputLine(const PortState& state);

} // namespace superjx::plugin::ui
