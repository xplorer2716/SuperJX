// SPDX-License-Identifier: AGPL-3.0-or-later
#include "SoundMessages.hpp"
#include "editor/EditorSession.hpp"
#include "midi/SimulatedPorts.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::tests;
using superjx::midi::FailureReason;
using superjx::midi::PortFailure;
using superjx::midi::PortInfo;

namespace
{

using Messages = std::vector<midi::Bytes>;

// Two ports with the same name, as with two identical interfaces
const PortInfo first{"id-1", "MIDI Interface"};
const PortInfo second{"id-2", "MIDI Interface"};

// Long enough never to be reached by a test that passes, so that a test that fails still ends
constexpr std::chrono::seconds timeLimit{10};
// Pause that no test waits for
constexpr std::chrono::minutes longDelay{5};
// Shows that something has not happened, or lets a wait begin
constexpr std::chrono::milliseconds shortWait{50};
// Enough for the sending thread to begin its pause after a message that has left, even on a busy machine
constexpr std::chrono::milliseconds pauseStart{200};

/// Failure of a port, with its side (RQ-MID-010).
struct Failure
{
    PortDirection direction = PortDirection::input;
    PortFailure failure;

    bool operator==(const Failure&) const = default;
};

/// Observer that records what it is told, and can react to it (RQ-MID-007, RQ-MID-010).
class Recorder final : public SessionObserver
{
public:
    // RQ-MID-007
    void soundChanged(const SoundChange& change) override
    {
        changes.push_back(change);
        threads.push_back(std::this_thread::get_id());
        react();
    }

    // RQ-MID-010
    void portFailed(PortDirection direction, const PortFailure& failure) override
    {
        failures.push_back({direction, failure});
        react();
    }

    std::vector<SoundChange> changes;
    std::vector<Failure> failures;
    std::vector<std::thread::id> threads;
    std::function<void()> reaction; ///< Called once, at the next notification.

private:
    // RQ-MID-012
    void react()
    {
        if (const auto current = std::exchange(reaction, {}))
            current();
    }
};

/// Requests of the session for a dispatch, made by any thread (DEC-MID-006).
class Requests
{
public:
    /// Notes a request (DEC-MID-006).
    void add()
    {
        const std::lock_guard lock(mutex);
        ++count;
        changed.notify_all();
    }

    /// Waits for the first request; false after the time limit (RQ-MID-012).
    bool waitForOne()
    {
        std::unique_lock lock(mutex);
        return changed.wait_for(lock, timeLimit, [this] { return count > 0; });
    }

    /// Number of requests (RQ-MID-012).
    int total()
    {
        const std::lock_guard lock(mutex);
        return count;
    }

private:
    std::mutex mutex;
    std::condition_variable changed;
    int count = 0;
};

/// Simulated ports that show when their list is listened to, and that lose an input and an output at once, as when a USB
/// interface is unplugged (RQ-MID-010, RQ-MID-012).
class ListenedPorts final : public midi::Ports
{
public:
    /// The simulated ports must live longer (RQ-MID-012).
    explicit ListenedPorts(midi::SimulatedPorts& ports) : simulated(ports) {}

    // RQ-MID-001
    std::vector<PortInfo> inputs() const override { return simulated.inputs(); }

    // RQ-MID-001
    std::vector<PortInfo> outputs() const override { return simulated.outputs(); }

    // RQ-MID-001
    std::variant<std::unique_ptr<midi::InputPort>, PortFailure> openInput(const std::string& identifier,
                                                                        midi::Receiver receiver) override
    {
        wasListenedAtOpening = isListened;
        return simulated.openInput(identifier, std::move(receiver));
    }

    // RQ-MID-001
    std::variant<std::unique_ptr<midi::OutputPort>, PortFailure> openOutput(const std::string& identifier) override
    {
        wasListenedAtOpening = isListened;
        return simulated.openOutput(identifier);
    }

    // RQ-MID-010
    void onListChange(std::function<void()> listener) override
    {
        ++listenerChanges;
        isListened = static_cast<bool>(listener);
        current = listener;
        simulated.onListChange(std::move(listener));
    }

    /// Removes an input and an output, then calls the listener once (RQ-MID-010).
    void unplug(const PortInfo& input, const PortInfo& output)
    {
        simulated.onListChange({});
        simulated.removeInput(input.identifier);
        simulated.removeOutput(output.identifier);
        simulated.onListChange(current);
        current();
    }

    int listenerChanges = 0;
    bool isListened = false;
    bool wasListenedAtOpening = false;

private:
    midi::SimulatedPorts& simulated;
    std::function<void()> current;
};

/// Session on simulated ports, whose message thread is the one of the test (RQ-MID-012).
struct Bench
{
    midi::SimulatedPorts ports;
    ListenedPorts systemPorts{ports};
    Recorder recorder;
    Requests requests;
    std::optional<EditorSession> session;

    /// Adds two inputs and two outputs, all closed (RQ-MID-012).
    Bench()
    {
        for (const auto& port : {first, second})
        {
            ports.addInput(port);
            ports.addOutput(port);
        }
        session.emplace(jx10::ParameterSet::vecoven3(), systemPorts, recorder, [this] { requests.add(); });
    }

    /// Releases the outputs, so that a failed test does not wait forever (RQ-MID-012).
    ~Bench()
    {
        for (const auto& port : {first, second})
            ports.releaseSending(port.identifier);
    }

    Bench(const Bench&) = delete;
    Bench& operator=(const Bench&) = delete;

    /// Changes a value as the user does (RQ-TON-001).
    void userSets(ParameterId parameter, int value) { REQUIRE(session->change(parameter, value, Origin::user)); }

    /// Delivers a message by another thread, as a system does, and waits for its end (RQ-MID-007).
    bool receive(const PortInfo& port, const midi::Bytes& message)
    {
        return std::async(std::launch::async, [&] { return ports.receive(port.identifier, message); }).get();
    }

    /// Opens an output, sends one change, then leaves two others waiting for a very long time (RQ-MID-001).
    void leaveChangesWaiting(const PortInfo& port)
    {
        session->setDelay(longDelay);
        session->chooseOutput(port.identifier);
        userSets(cutoffA, 1);
        REQUIRE(ports.waitUntilSent(port.identifier, 1, timeLimit));
        userSets(cutoffA, 2);
        userSets(resonanceB, 3);
    }

    /// Opens an output and blocks the sending of a change (RQ-MID-011).
    void blockSending(const PortInfo& port)
    {
        ports.blockSending(port.identifier);
        session->chooseOutput(port.identifier);
        userSets(cutoffA, 1);
        REQUIRE(ports.waitUntilSendBlocked(port.identifier, timeLimit));
    }

    /// Messages that have left by an output (RQ-MID-012).
    Messages sent(const PortInfo& port) const { return ports.sent(port.identifier); }
};

} // namespace

SCENARIO("A session opens no port and sends nothing by itself", "[RQ-MID-001][RQ-MID-009]")
{
    GIVEN("a new session")
    {
        Bench bench;

        WHEN("50 values change, then an input and an output are chosen, then another value changes")
        {
            constexpr int changeCount = 50;
            for (int number = 0; number < changeCount; ++number)
                bench.userSets({Target::toneB, number}, number);
            const bool isAnyOpen = bench.ports.isInputOpen(first.identifier) || bench.ports.isOutputOpen(first.identifier);
            bench.session->chooseInput(first.identifier);
            bench.session->chooseOutput(second.identifier);
            bench.userSets(cutoffA, 64);
            REQUIRE(bench.ports.waitUntilSent(second.identifier, 1, timeLimit));
            THEN("the values are kept, each one was told once, and only the last change leaves")
            {
                CHECK_FALSE(isAnyOpen);
                CHECK(bench.session->input() == first);
                CHECK(bench.session->output() == second);
                for (int number = 0; number < changeCount; ++number)
                    CHECK(bench.session->value({Target::toneB, number}) == number);
                CHECK(bench.recorder.changes.size() == changeCount + 1);
                CHECK(bench.recorder.changes.back() == SoundChange{Target::toneA, Origin::user, {cutoffA.number}});
                CHECK(bench.sent(second) == Messages{ipr(cutoffA, 64)});
                CHECK(bench.recorder.failures.empty());
            }
        }
    }
}

SCENARIO("The list of ports is listened to from the first choice of a port", "[RQ-MID-010][DEC-MID-002]")
{
    GIVEN("a new session")
    {
        Bench bench;

        WHEN("values change, then the session is destroyed without a chosen port")
        {
            bench.userSets(cutoffA, 1);
            bench.session->dispatch();
            bench.session.reset();
            THEN("the system was never asked to tell the changes of the list")
            {
                CHECK(bench.systemPorts.listenerChanges == 0);
            }
        }
        WHEN("an input or an output is chosen first, then others")
        {
            const bool isInputFirst = GENERATE(true, false);
            if (isInputFirst)
                bench.session->chooseInput(first.identifier);
            else
                bench.session->chooseOutput(first.identifier);
            const bool wasListened = bench.systemPorts.wasListenedAtOpening;
            bench.session->chooseInput(second.identifier);
            bench.session->chooseOutput(second.identifier);
            const int listenerChanges = bench.systemPorts.listenerChanges;
            bench.session.reset();
            THEN("the list is listened to once, before the opening, and until the end of the session")
            {
                CHECK(wasListened);
                CHECK(listenerChanges == 1);
                CHECK_FALSE(bench.systemPorts.isListened);
            }
        }
    }
}

SCENARIO("The settings of the session apply to the next messages", "[RQ-MID-001][RQ-MID-002][RQ-MID-004][RQ-MID-005]")
{
    GIVEN("a new session")
    {
        const Bench bench;
        THEN("SysEx and channel 1 are chosen")
        {
            CHECK(bench.session->transport() == Transport::sysEx);
            CHECK(bench.session->channel() == lowestChannel);
        }
    }
    GIVEN("a session with an open output")
    {
        Bench bench;
        bench.session->chooseOutput(first.identifier);

        WHEN("NRPN and channel 2 are chosen, then \"LPF Cutoff\" and \"Portamento time\" change")
        {
            (void)bench.session->chooseTransport(Transport::nrpn);
            const bool isAccepted = bench.session->chooseChannel(2);
            const bool isUnknownAccepted = bench.session->chooseChannel(17);
            bench.userSets(portamentoTime, 64);
            bench.userSets(cutoffA, 64);
            const Messages expected{{0xB1, 99, 0}, {0xB1, 98, 23}, {0xB1, 6, 64}};
            REQUIRE(bench.ports.waitUntilSent(first.identifier, expected.size(), timeLimit));
            THEN("only the first one is sent, by NRPN on this channel, and the other is unavailable with the reason")
            {
                CHECK(bench.session->transport() == Transport::nrpn);
                CHECK(bench.session->channel() == 2);
                CHECK(isAccepted);
                CHECK_FALSE(isUnknownAccepted);
                CHECK(bench.sent(first) == expected);
                CHECK(bench.session->unavailability(portamentoTime) == Unavailability::patchByNrpn);
                CHECK(bench.session->unavailability(cutoffA) == std::nullopt);
                CHECK(bench.session->value(portamentoTime) == 64);
            }
        }
    }
    GIVEN("a change that waits for a very long time")
    {
        Bench bench;
        bench.leaveChangesWaiting(first);

        WHEN("the delay becomes short during the pause")
        {
            // Nothing shows that the thread has begun to wait: a sleep that is too short could only hide a missed wake-up
            std::this_thread::sleep_for(pauseStart);
            bench.session->setDelay(midi::defaultDelay);
            THEN("what waits leaves without another change")
            {
                CHECK(bench.ports.waitUntilSent(first.identifier, 3, timeLimit));
                CHECK(bench.sent(first) == Messages{ipr(cutoffA, 1), ipr(cutoffA, 2), ipr(resonanceB, 3)});
            }
        }
    }
}

SCENARIO("A change leaves when the sending thread was idle", "[RQ-MID-006][RQ-MID-011][DEC-MID-003]")
{
    GIVEN("an open output with nothing to send")
    {
        Bench bench;
        bench.session->chooseOutput(first.identifier);
        // Nothing shows that the thread has begun to wait: a sleep that is too short could only hide a missed wake-up
        std::this_thread::sleep_for(pauseStart);

        WHEN("a value changes")
        {
            bench.userSets(cutoffA, 64);
            THEN("it leaves without another change")
            {
                CHECK(bench.ports.waitUntilSent(first.identifier, 1, timeLimit));
                CHECK(bench.sent(first) == Messages{ipr(cutoffA, 64)});
            }
        }
    }
}

SCENARIO("The commands of the Tones are sent and told", "[RQ-TON-002][RQ-TON-003][RQ-TON-004][RQ-MID-011]")
{
    GIVEN("an open output with nothing to send")
    {
        Bench bench;
        bench.session->chooseOutput(first.identifier);
        // As above: a sleep that is too short could only hide a missed wake-up
        std::this_thread::sleep_for(pauseStart);

        WHEN("Tone A is copied")
        {
            const bool isCopied = bench.session->copyTone(Target::toneA);
            THEN("one message leaves without another change, and one change is told")
            {
                CHECK(isCopied);
                CHECK(bench.ports.waitUntilSent(first.identifier, 1, timeLimit));
                CHECK(bench.recorder.changes.size() == 1);
                CHECK(bench.recorder.changes.front().target == Target::toneB);
                CHECK(bench.session->wholeUnavailability() == std::nullopt);
            }
        }
        WHEN("the link is on and a value changes")
        {
            bench.session->setLink(true);
            bench.userSets(resonanceA, 80);
            THEN("two messages leave and each Tone is told")
            {
                CHECK(bench.session->isLinked());
                CHECK(bench.ports.waitUntilSent(first.identifier, 2, timeLimit));
                CHECK(bench.sent(first) == Messages{ipr(resonanceA, 80), ipr(resonanceB, 80)});
                CHECK(bench.recorder.changes.size() == 2);
            }
        }
        WHEN("a Tone is named, then refused commands are given")
        {
            const bool isNamed = bench.session->setName(Target::toneA, "PAD");
            const bool isLongNameAccepted = bench.session->setName(Target::toneA, "ELEVEN CHAR");
            const bool isPatchCopied = bench.session->copyTone(Target::patch);
            THEN("the name leaves, and only it is told")
            {
                constexpr std::size_t nameLength = 10;
                CHECK(isNamed);
                CHECK_FALSE(isLongNameAccepted);
                CHECK_FALSE(isPatchCopied);
                CHECK(bench.ports.waitUntilSent(first.identifier, nameLength, timeLimit));
                CHECK(bench.recorder.changes.size() == 1);
            }
        }
    }
}

SCENARIO("The commands of the Patch are sent and told", "[RQ-PAT-002][RQ-PAT-003][RQ-PAT-004][RQ-MID-011]")
{
    GIVEN("an open output with nothing to send")
    {
        Bench bench;
        bench.session->chooseOutput(first.identifier);
        // As above: a sleep that is too short could only hide a missed wake-up
        std::this_thread::sleep_for(pauseStart);

        WHEN("the whole Patch is sent")
        {
            const bool isSent = bench.session->sendPatch();
            THEN("its message leaves without another change, and nothing is told")
            {
                CHECK(isSent);
                CHECK(bench.ports.waitUntilSent(first.identifier, 1, timeLimit));
                CHECK(bench.recorder.changes.empty());
            }
        }
        WHEN("the whole Patch is sent after the reception of one with 51 data bytes")
        {
            bench.session->chooseInput(first.identifier);
            REQUIRE(bench.receive(first, documentedPatchApr(5)));
            bench.session->dispatch();
            const auto toldBefore = bench.recorder.changes.size();
            const bool isSent = bench.session->sendPatch();
            THEN("its message leaves, and the values that were missing are told")
            {
                CHECK(isSent);
                CHECK(bench.ports.waitUntilSent(first.identifier, 1, timeLimit));
                CHECK(toldBefore == 1);
                CHECK(bench.recorder.changes.size() == 2);
            }
        }
        WHEN("a key mode, a bend range and a refused one are chosen")
        {
            bench.session->chooseKeyMode(KeyMode::split);
            const bool isAccepted = bench.session->chooseBendRange(12);
            const bool isUnknownAccepted = bench.session->chooseBendRange(5);
            THEN("three messages leave, and the two choices are told")
            {
                CHECK(isAccepted);
                CHECK_FALSE(isUnknownAccepted);
                CHECK(bench.ports.waitUntilSent(first.identifier, 3, timeLimit));
                CHECK(bench.recorder.changes.size() == 2);
            }
        }
    }
    GIVEN("no output")
    {
        Bench bench;
        THEN("the whole Patch cannot be sent")
        {
            CHECK_FALSE(bench.session->sendPatch());
        }
    }
}

SCENARIO("Another output receives only the next changes", "[RQ-MID-001][RQ-MID-009][DEC-MID-003]")
{
    GIVEN("changes that wait for an output")
    {
        Bench bench;
        bench.leaveChangesWaiting(first);

        WHEN("another output is chosen, then a value changes")
        {
            bench.session->chooseOutput(second.identifier);
            bench.session->setDelay(midi::defaultDelay);
            bench.userSets(resonanceA, 4);
            REQUIRE(bench.ports.waitUntilSent(second.identifier, 1, timeLimit));
            THEN("the first one is closed, what waited leaves by neither, and the values are kept")
            {
                CHECK_FALSE(bench.ports.isOutputOpen(first.identifier));
                CHECK(bench.session->output() == second);
                CHECK(bench.sent(first) == Messages{ipr(cutoffA, 1)});
                CHECK(bench.sent(second) == Messages{ipr(resonanceA, 4)});
                CHECK(bench.session->value(cutoffA) == 2);
                CHECK(bench.session->value(resonanceB) == 3);
                CHECK(bench.recorder.failures.empty());
            }
        }
        WHEN("the output is closed, then chosen again, then a value changes")
        {
            bench.session->closeOutput();
            const auto closed = bench.session->output();
            const bool isOpen = bench.ports.isOutputOpen(first.identifier);
            bench.session->chooseOutput(first.identifier);
            bench.session->setDelay(midi::defaultDelay);
            bench.userSets(resonanceA, 4);
            REQUIRE(bench.ports.waitUntilSent(first.identifier, 2, timeLimit));
            THEN("what waited does not leave")
            {
                CHECK(closed == std::nullopt);
                CHECK_FALSE(isOpen);
                CHECK(bench.sent(first) == Messages{ipr(cutoffA, 1), ipr(resonanceA, 4)});
            }
        }
        WHEN("the same output is chosen again while it is open")
        {
            bench.session->chooseOutput(first.identifier);
            THEN("it is open and no failure is told")
            {
                CHECK(bench.session->output() == first);
                CHECK(bench.ports.isOutputOpen(first.identifier));
                CHECK(bench.recorder.failures.empty());
            }
        }
    }
    GIVEN("a sending that is blocked")
    {
        Bench bench;
        bench.session->setDelay(longDelay);
        bench.blockSending(first);
        bench.userSets(resonanceA, 2);

        WHEN("another output is chosen before the end of the sending")
        {
            const auto release = std::async(std::launch::async,
                                            [&]
                                            {
                                                std::this_thread::sleep_for(shortWait);
                                                bench.ports.releaseSending(first.identifier);
                                            });
            bench.session->chooseOutput(second.identifier);
            THEN("the current message ends, the other one does not leave, and the second output is open")
            {
                CHECK(bench.sent(first) == Messages{ipr(cutoffA, 1)});
                CHECK_FALSE(bench.ports.isOutputOpen(first.identifier));
                CHECK(bench.ports.isOutputOpen(second.identifier));
            }
        }
    }
}

SCENARIO("A received message waits for the message thread", "[RQ-MID-007][RQ-MID-008][DEC-MID-006]")
{
    GIVEN("a session with an open input and an open output")
    {
        Bench bench;
        bench.session->chooseInput(first.identifier);
        bench.session->chooseOutput(first.identifier);

        WHEN("another thread delivers a value of Tone B")
        {
            REQUIRE(bench.receive(first, ipr(resonanceB, 80)));
            const auto valueBefore = bench.session->value(resonanceB);
            const auto changesBefore = bench.recorder.changes;
            const auto requestsBefore = bench.requests.total();
            bench.session->dispatch();
            THEN("a dispatch is requested, and nothing changes nor is told before it")
            {
                CHECK(requestsBefore == 1);
                CHECK(valueBefore == startingResonance);
                CHECK(changesBefore.empty());
            }
            THEN("the dispatch changes the value and tells it once, on the message thread")
            {
                CHECK(bench.session->value(resonanceB) == 80);
                CHECK(bench.session->value(resonanceA) == startingResonance);
                CHECK(bench.recorder.changes == std::vector{SoundChange{Target::toneB, Origin::synth, {resonanceB.number}}});
                CHECK(bench.recorder.threads == std::vector{std::this_thread::get_id()});
            }
            THEN("the value is not sent back")
            {
                bench.userSets(cutoffA, 1);
                REQUIRE(bench.ports.waitUntilSent(first.identifier, 1, timeLimit));
                CHECK(bench.sent(first) == Messages{ipr(cutoffA, 1)});
            }
        }
        WHEN("a program change for Tone A is delivered")
        {
            REQUIRE(bench.receive(first, apr(Target::toneA, 1)));
            REQUIRE(bench.receive(first, apr(Target::toneB, 1)));
            REQUIRE(bench.receive(first, pgr(Target::toneA, 12)));
            bench.session->dispatch();
            THEN("the number is known and the values of this Tone only are unconfirmed")
            {
                CHECK(bench.session->program(Target::toneA) == 12);
                CHECK(bench.session->isUnconfirmed(Target::toneA));
                CHECK_FALSE(bench.session->isUnconfirmed(Target::toneB));
            }
        }
    }
}

SCENARIO("A dispatch applies the messages that waited at its start, in their order", "[RQ-MID-007][DEC-MID-006]")
{
    GIVEN("two values of one parameter received")
    {
        Bench bench;
        bench.session->chooseInput(first.identifier);
        REQUIRE(bench.receive(first, ipr(cutoffA, 1)));
        REQUIRE(bench.receive(first, ipr(cutoffA, 2)));

        WHEN("a third one arrives when the observer is told of the first one")
        {
            bench.recorder.reaction = [&] { REQUIRE(bench.receive(first, ipr(cutoffA, 3))); };
            bench.session->dispatch();
            const auto valueAfterOne = bench.session->value(cutoffA);
            const auto requests = bench.requests.total();
            bench.session->dispatch();
            THEN("the dispatch ends without it, and another dispatch is requested for it")
            {
                CHECK(valueAfterOne == 2);
                CHECK(requests == 2);
                CHECK(bench.session->value(cutoffA) == 3);
                CHECK(bench.recorder.changes.size() == 3);
            }
        }
        WHEN("the observer dispatches again when it is told of the first one")
        {
            bench.recorder.reaction = [&] { bench.session->dispatch(); };
            bench.session->dispatch();
            THEN("each message is applied once, and the last value is kept")
            {
                CHECK(bench.recorder.changes.size() == 2);
                CHECK(bench.session->value(cutoffA) == 2);
            }
        }
    }
}

SCENARIO("Another input replaces the first one", "[RQ-MID-001][DEC-MID-006]")
{
    GIVEN("a message received by an input and not yet applied")
    {
        Bench bench;
        bench.session->chooseInput(first.identifier);
        REQUIRE(bench.receive(first, ipr(cutoffA, 80)));

        WHEN("another input is chosen and receives a message")
        {
            bench.session->chooseInput(second.identifier);
            const bool isFirstDelivered = bench.receive(first, ipr(cutoffA, 81));
            REQUIRE(bench.receive(second, ipr(resonanceA, 82)));
            bench.session->dispatch();
            THEN("the first one is closed and only the message of the second one is applied")
            {
                CHECK_FALSE(isFirstDelivered);
                CHECK(bench.session->input() == second);
                CHECK(bench.recorder.changes == std::vector{SoundChange{Target::toneA, Origin::synth, {resonanceA.number}}});
            }
        }
        WHEN("the input is closed")
        {
            bench.session->closeInput();
            bench.session->dispatch();
            THEN("the message is not applied")
            {
                CHECK(bench.session->input() == std::nullopt);
                CHECK_FALSE(bench.ports.isInputOpen(first.identifier));
                CHECK(bench.recorder.changes.empty());
            }
        }
        WHEN("the observer closes the input when it is told of the first of two messages")
        {
            REQUIRE(bench.receive(first, ipr(resonanceA, 82)));
            bench.recorder.reaction = [&] { bench.session->closeInput(); };
            bench.session->dispatch();
            THEN("the second one is not applied")
            {
                CHECK(bench.recorder.changes.size() == 1);
                CHECK(bench.session->value(resonanceA) == startingResonance);
            }
        }
    }
}

SCENARIO("An observer can use the session during its notification", "[RQ-MID-007][RQ-MID-010][DEC-MID-006]")
{
    GIVEN("a session with an open input and an open output")
    {
        Bench bench;
        bench.session->chooseInput(first.identifier);
        bench.session->chooseOutput(first.identifier);

        WHEN("the observer changes a value when it is told of a received one")
        {
            bench.recorder.reaction = [&] { bench.userSets(cutoffA, 64); };
            REQUIRE(bench.receive(first, ipr(resonanceB, 80)));
            bench.session->dispatch();
            THEN("the change is accepted, told and sent")
            {
                CHECK(bench.session->value(cutoffA) == 64);
                CHECK(bench.recorder.changes.size() == 2);
                CHECK(bench.ports.waitUntilSent(first.identifier, 1, timeLimit));
                CHECK(bench.sent(first) == Messages{ipr(cutoffA, 64)});
            }
        }
        WHEN("the observer changes a value when it is told of another change of the user")
        {
            bench.recorder.reaction = [&] { bench.userSets(resonanceB, 65); };
            bench.userSets(cutoffA, 64);
            THEN("both changes are sent")
            {
                CHECK(bench.ports.waitUntilSent(first.identifier, 2, timeLimit));
                CHECK(bench.sent(first) == Messages{ipr(cutoffA, 64), ipr(resonanceB, 65)});
            }
        }
        WHEN("the observer chooses another output when it is told that the first one has gone")
        {
            bench.recorder.reaction = [&] { bench.session->chooseOutput(second.identifier); };
            bench.ports.removeOutput(first.identifier);
            bench.userSets(cutoffA, 64);
            THEN("the next change leaves by the new one")
            {
                CHECK(bench.recorder.failures.size() == 1);
                CHECK(bench.session->output() == second);
                CHECK(bench.ports.waitUntilSent(second.identifier, 1, timeLimit));
            }
        }
    }
}

SCENARIO("A port that cannot be opened is reported with its name", "[RQ-MID-010][RQ-MID-001]")
{
    GIVEN("a session with open ports and a known value")
    {
        Bench bench;
        bench.session->chooseInput(first.identifier);
        bench.session->chooseOutput(first.identifier);
        bench.userSets(cutoffA, 64);

        WHEN("an output and an input that refuse to open are chosen")
        {
            bench.ports.refuseOutput(second.identifier, FailureReason::refused);
            bench.ports.refuseInput(second.identifier, FailureReason::refused);
            bench.session->chooseOutput(second.identifier);
            bench.session->chooseInput(second.identifier);
            bench.userSets(resonanceB, 65);
            THEN("each failure is told once, no port is open, and the values are kept and can change")
            {
                CHECK(bench.recorder.failures
                      == std::vector{Failure{PortDirection::output, {second, FailureReason::refused}},
                                     Failure{PortDirection::input, {second, FailureReason::refused}}});
                CHECK(bench.session->output() == std::nullopt);
                CHECK(bench.session->input() == std::nullopt);
                CHECK_FALSE(bench.ports.isOutputOpen(first.identifier));
                CHECK_FALSE(bench.ports.isInputOpen(first.identifier));
                CHECK(bench.session->value(cutoffA) == 64);
                CHECK(bench.session->value(resonanceB) == 65);
            }
        }
        WHEN("an output used by another session of the process is chosen")
        {
            const auto other = bench.ports.openOutput(second.identifier);
            REQUIRE(std::holds_alternative<std::unique_ptr<midi::OutputPort>>(other));
            bench.session->chooseOutput(second.identifier);
            THEN("the failure gives this reason")
            {
                CHECK(bench.recorder.failures
                      == std::vector{Failure{PortDirection::output, {second, FailureReason::alreadyUsed}}});
            }
        }
    }
}

SCENARIO("A port that disappears is reported once", "[RQ-MID-010][DEC-MID-002]")
{
    GIVEN("a session with open ports, whose output is blocked in a sending")
    {
        Bench bench;
        bench.session->chooseInput(first.identifier);
        bench.blockSending(first);
        bench.userSets(resonanceB, 65);

        WHEN("the output disappears")
        {
            bench.ports.removeOutput(first.identifier);
            bench.session->dispatch();
            bench.ports.removeOutput(second.identifier);
            THEN("it is closed, told once with its name, and the values and the input are kept")
            {
                CHECK(bench.recorder.failures
                      == std::vector{Failure{PortDirection::output, {first, FailureReason::disconnected}}});
                CHECK_FALSE(bench.ports.isOutputOpen(first.identifier));
                CHECK(bench.session->output() == std::nullopt);
                CHECK(bench.session->input() == first);
                CHECK(bench.session->value(resonanceB) == 65);
            }
            AND_WHEN("it comes back and is chosen again")
            {
                bench.ports.releaseSending(first.identifier);
                bench.ports.addOutput(first);
                const auto outputBefore = bench.session->output();
                bench.session->chooseOutput(first.identifier);
                bench.userSets(resonanceA, 4);
                THEN("it is used for the next changes only")
                {
                    CHECK(outputBefore == std::nullopt);
                    CHECK(bench.ports.waitUntilSent(first.identifier, 1, timeLimit));
                    CHECK(bench.sent(first) == Messages{ipr(resonanceA, 4)});
                }
            }
        }
        WHEN("the input and the output disappear at once, as with a USB interface")
        {
            std::vector<std::optional<PortInfo>> openAtFirstReport;
            bench.recorder.reaction = [&]
            {
                openAtFirstReport = {bench.session->input(), bench.session->output()};
                bench.session->chooseInput(second.identifier);
                bench.session->chooseOutput(second.identifier);
            };
            bench.systemPorts.unplug(first, first);
            bench.session->dispatch();
            THEN("both are closed before the first report, each one is told once, and the ports chosen then stay open")
            {
                CHECK(openAtFirstReport == std::vector<std::optional<PortInfo>>{std::nullopt, std::nullopt});
                CHECK(bench.recorder.failures
                      == std::vector{Failure{PortDirection::input, {first, FailureReason::disconnected}},
                                     Failure{PortDirection::output, {first, FailureReason::disconnected}}});
                CHECK_FALSE(bench.ports.isInputOpen(first.identifier));
                CHECK_FALSE(bench.ports.isOutputOpen(first.identifier));
                CHECK(bench.session->input() == second);
                CHECK(bench.session->output() == second);
            }
        }
        WHEN("the input disappears")
        {
            bench.ports.removeInput(first.identifier);
            bench.ports.removeInput(second.identifier);
            THEN("it is closed and told once with its name, and the output is kept")
            {
                CHECK(bench.recorder.failures
                      == std::vector{Failure{PortDirection::input, {first, FailureReason::disconnected}}});
                CHECK_FALSE(bench.ports.isInputOpen(first.identifier));
                CHECK(bench.session->input() == std::nullopt);
                CHECK(bench.session->output() == first);
            }
        }
    }
}

SCENARIO("A failed sending is reported by the message thread", "[RQ-MID-010][RQ-MID-001][DEC-MID-006]")
{
    GIVEN("an output that fails during a sending, although it stays in the list")
    {
        Bench bench;
        bench.ports.failSending(first.identifier);
        bench.session->chooseOutput(first.identifier);
        bench.userSets(cutoffA, 64);
        REQUIRE(bench.requests.waitForOne());
        const auto failuresBefore = bench.recorder.failures;

        WHEN("the message thread dispatches, then the port disappears too")
        {
            bench.session->dispatch();
            bench.session->dispatch();
            bench.ports.removeOutput(first.identifier);
            THEN("the failure is told once, not before the dispatch, and the output is closed")
            {
                CHECK(failuresBefore.empty());
                CHECK(bench.recorder.failures
                      == std::vector{Failure{PortDirection::output, {first, FailureReason::disconnected}}});
                CHECK_FALSE(bench.ports.isOutputOpen(first.identifier));
                CHECK(bench.session->output() == std::nullopt);
                CHECK(bench.session->value(cutoffA) == 64);
            }
        }
        WHEN("the observer chooses another output when it is told of the failure")
        {
            bench.recorder.reaction = [&] { bench.session->chooseOutput(second.identifier); };
            bench.session->dispatch();
            bench.userSets(resonanceA, 4);
            THEN("this output stays open and receives the next change")
            {
                CHECK(bench.session->output() == second);
                CHECK(bench.ports.waitUntilSent(second.identifier, 1, timeLimit));
                CHECK(bench.sent(second) == Messages{ipr(resonanceA, 4)});
            }
        }
        WHEN("another output is chosen before the dispatch")
        {
            bench.session->chooseOutput(second.identifier);
            bench.session->dispatch();
            THEN("the old failure is dropped and the new output stays open")
            {
                CHECK(bench.recorder.failures.empty());
                CHECK(bench.session->output() == second);
                CHECK(bench.ports.isOutputOpen(second.identifier));
            }
        }
    }
}

SCENARIO("A change that loses its output is not replaced by an older received value", "[RQ-MID-001][RQ-MID-007][DEC-MID-007]")
{
    GIVEN("a value received, then a newer one of the user that waits")
    {
        Bench bench;
        bench.session->chooseInput(second.identifier);
        bench.leaveChangesWaiting(first);
        REQUIRE(bench.receive(second, ipr(resonanceA, 90)));
        bench.userSets(resonanceA, 60);

        WHEN("the output is closed, changed or unplugged before the received value is applied")
        {
            const std::vector<std::function<void()>> losses{[&] { bench.session->closeOutput(); },
                                                            [&] { bench.session->chooseOutput(second.identifier); },
                                                            [&] { bench.ports.removeOutput(first.identifier); }};
            const auto index = GENERATE(as<std::size_t>{}, 0, 1, 2);
            losses.at(index)();
            bench.session->dispatch();
            THEN("the value of the user is kept, and only a value received later replaces it")
            {
                CHECK(bench.session->value(resonanceA) == 60);
                REQUIRE(bench.receive(second, ipr(resonanceA, 91)));
                bench.session->dispatch();
                CHECK(bench.session->value(resonanceA) == 91);
            }
        }
    }
}

SCENARIO("A session ends while messages arrive without interruption", "[RQ-MID-001][RQ-MID-007][DEC-MID-006]")
{
    GIVEN("an open input that another thread fills without a pause")
    {
        Bench bench;
        bench.session->chooseInput(first.identifier);
        std::atomic<bool> isStopping = false;
        std::atomic<bool> isRefused = false;
        auto flood = std::async(std::launch::async,
                                [&]
                                {
                                    const auto message = ipr(cutoffA, 1);
                                    while (!isStopping)
                                        if (!bench.ports.receive(first.identifier, message))
                                        {
                                            isRefused = true;
                                            isRefused.notify_all();
                                        }
                                });
        const bool isRequested = bench.requests.waitForOne();

        WHEN("messages are dispatched, then the session is destroyed")
        {
            bench.session->dispatch();
            const bool isApplied = !bench.recorder.changes.empty();
            auto isDestroyed = std::async(std::launch::async, [&] { bench.session.reset(); });
            const bool hasEnded = isDestroyed.wait_for(timeLimit) == std::future_status::ready;
            const auto changesAtEnd = bench.recorder.changes.size();
            const auto requestsAtEnd = bench.requests.total();
            // The other thread has tried again after the end of the session
            isRefused = false;
            isRefused.wait(false);
            isStopping = true;
            flood.get();
            THEN("both end, the input is closed, and nothing is requested nor applied afterwards")
            {
                CHECK(isRequested);
                CHECK(isApplied);
                CHECK(hasEnded);
                CHECK_FALSE(bench.ports.isInputOpen(first.identifier));
                CHECK(bench.recorder.changes.size() == changesAtEnd);
                CHECK(bench.requests.total() == requestsAtEnd);
            }
        }
    }
    GIVEN("changes that wait for an output")
    {
        Bench bench;
        bench.leaveChangesWaiting(first);

        WHEN("the session is destroyed, then the list of ports changes")
        {
            bench.session.reset();
            bench.ports.removeOutput(first.identifier);
            THEN("the output is closed, nothing more leaves and nothing is told")
            {
                CHECK_FALSE(bench.ports.isOutputOpen(first.identifier));
                CHECK(bench.sent(first) == Messages{ipr(cutoffA, 1)});
                CHECK(bench.recorder.failures.empty());
            }
        }
    }
}

SCENARIO("A change in the session does not wait for a blocked sending", "[RQ-MID-011][DEC-MID-003]")
{
    GIVEN("a session whose output is blocked in a sending")
    {
        Bench bench;
        bench.blockSending(first);

        WHEN("1000 changes are made")
        {
            constexpr int changeCount = 1000;
            constexpr int minimumFastCount = 990; // 99 %
            constexpr std::chrono::milliseconds fastDuration{1};
            const auto parameterOf = [](int index) { return ParameterId{Target::toneB, index % static_cast<int>(toneSize)}; };
            // On another thread, so that the test ends even if a change is blocked
            auto changes = std::async(std::launch::async,
                                      [&]
                                      {
                                          std::vector<midi::Duration> durations;
                                          for (int index = 0; index < changeCount; ++index)
                                          {
                                              const auto start = midi::Clock::now();
                                              const bool isAccepted =
                                                  bench.session->change(parameterOf(index), index % 100, Origin::user);
                                              if (isAccepted)
                                                  durations.push_back(midi::Clock::now() - start);
                                          }
                                          return durations;
                                      });
            const bool haveReturned = changes.wait_for(timeLimit) == std::future_status::ready;
            const bool isNothingSent = bench.sent(first).empty();
            bench.ports.releaseSending(first.identifier);
            const auto durations = changes.get();
            const auto fastCount = std::ranges::count_if(durations, [&](auto duration) { return duration < fastDuration; });
            THEN("all are accepted while the sending is still blocked, 99 % of them in less than 1 ms")
            {
                CHECK(haveReturned);
                CHECK(isNothingSent);
                CHECK(durations.size() == changeCount);
                INFO("slowest change, in microseconds: "
                     << std::chrono::duration_cast<std::chrono::microseconds>(std::ranges::max(durations)).count());
                CHECK(fastCount >= minimumFastCount);
            }
        }
    }
}

SCENARIO("The delay in use can be read", "[RQ-STA-016][RQ-MID-005][DEC-STA-002]")
{
    GIVEN("a new session")
    {
        Bench bench;
        THEN("its delay is that of a JX-10")
        {
            CHECK(bench.session->delay() == midi::defaultDelay);
        }
        WHEN("another delay is set")
        {
            bench.session->setDelay(longDelay);
            THEN("it is the one read")
            {
                CHECK(bench.session->delay() == midi::Duration{longDelay});
            }
        }
    }
}

