// SPDX-License-Identifier: AGPL-3.0-or-later
// On macOS, keeps JUCE started from the first test to the last one, as a program does (RQ-STA-016, DEC-STA-003). Not on the other
// systems: there, `runPendingMessages()` ends the loop of JUCE, which only a new start opens again.
#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

#if JUCE_MAC

namespace
{

/// JUCE makes the menu bar of macOS once for each process: without this, the second section of a scenario, which starts JUCE again,
/// finds none and stops the program (RQ-STA-016, DEC-STA-003).
class JuceLifetime final : public Catch::EventListenerBase
{
public:
    using Catch::EventListenerBase::EventListenerBase;

    void testRunStarting(const Catch::TestRunInfo&) override
    {
        running = std::make_unique<juce::ScopedJuceInitialiser_GUI>();
    }

    void testRunEnded(const Catch::TestRunStats&) override
    {
        running.reset();
    }

private:
    std::unique_ptr<juce::ScopedJuceInitialiser_GUI> running;
};

} // namespace

CATCH_REGISTER_LISTENER(JuceLifetime)

#endif
