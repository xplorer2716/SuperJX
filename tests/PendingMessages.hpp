// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace superjx::tests
{

/// Lets the message thread, which must be the caller, do all that was asked before. It is called once for each start of JUCE,
/// which refuses the messages sent afterwards on some systems.
void runPendingMessages();

} // namespace superjx::tests
