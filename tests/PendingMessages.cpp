// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PendingMessages.hpp"

#include <juce_events/juce_events.h>

#if JUCE_MAC
#include <CoreFoundation/CoreFoundation.h>
#endif

namespace superjx::tests
{

// RQ-MID-012, RQ-CIN-002, DEC-MID-006: on macOS, the loop of JUCE returns without a message if its stop was asked before, so that
// the loop of the system, which gives JUCE its messages, is run directly
void runPendingMessages()
{
#if JUCE_MAC
    constexpr CFTimeInterval noWait = 0;
    constexpr Boolean oneSource = true;
    while (CFRunLoopRunInMode(kCFRunLoopDefaultMode, noWait, oneSource) == kCFRunLoopRunHandledSource)
    {
    }
#else
    auto* const manager = juce::MessageManager::getInstance();
    manager->stopDispatchLoop();
    manager->runDispatchLoop();
#endif
}

} // namespace superjx::tests
