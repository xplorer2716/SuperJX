// SPDX-License-Identifier: AGPL-3.0-or-later
#include "CoreBench.hpp"
#include "editor/EditorSession.hpp"
#include "editor/HostChanges.hpp"
#include "midi/SimulatedPorts.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <chrono>
#include <map>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

using namespace superjx;
using namespace superjx::editor;
using namespace superjx::tests;
using namespace std::chrono_literals;

namespace
{

const midi::PortInfo output{"out-1", "JX-10 OUT"};
constexpr auto timeLimit = 5s;

// SysEx numbers of the Patch (FACT-VEC-218, FACT-VEC-219, FACT-VEC-246)
constexpr ParameterId keyMode{Target::patch, 0x18};
constexpr ParameterId keyModeExtension{Target::patch, 0x33};
constexpr ParameterId bendRange{Target::patch, 0x17};
constexpr ParameterId bendRangeExtension{Target::patch, 0x34};

/// Host played by the test; its changes can be read by another thread (RQ-DAW-004).
class SimulatedHost final : public HostChanges
{
public:
    /// Changes something, once it is read (RQ-DAW-004).
    void changes(const HostChange& change)
    {
        const std::lock_guard lock(mutex);
        waiting.push_back(change);
    }

    // RQ-DAW-004
    std::vector<HostChange> take() override
    {
        const std::lock_guard lock(mutex);
        return std::exchange(waiting, {});
    }

    /// Tells whether nothing waits to be read (RQ-DAW-004).
    bool isRead()
    {
        const std::lock_guard lock(mutex);
        return waiting.empty();
    }

private:
    std::mutex mutex;
    std::vector<HostChange> waiting;
};

/// Core with a host and an open output (RQ-DAW-004).
struct HostBench
{
    SimulatedHost host;
    int requests = 0;
    midi::TimePoint now = start;
    SessionCore core{jx10::ParameterSet::vecoven3(), [this] { ++requests; }, &host};

    /// Opens the output (RQ-MID-001).
    HostBench() { core.startOutput(); }

    /// Sends all that waits, and gives the messages (RQ-MID-005).
    std::vector<midi::Bytes> sendAll()
    {
        std::vector<midi::Bytes> all;
        while (true)
        {
            now += step;
            const auto messages = core.next(now).messages;
            if (messages.empty())
                return all;
            core.sent(now, now, 1);
            all.insert(all.end(), messages.begin(), messages.end());
        }
    }
};

/// Observer that records the changes (RQ-DAW-004).
class Recorder final : public SessionObserver
{
public:
    // RQ-DAW-004
    void soundChanged(const SoundChange& change) override { changes.push_back(change); }

    // RQ-MID-010
    void portFailed(PortDirection, const midi::PortFailure&) override {}

    std::vector<SoundChange> changes;
};

} // namespace

SCENARIO("A change of the host is sent and told", "[RQ-DAW-004][RQ-DAW-002][DEC-DAW-005]")
{
    GIVEN("an open output, with the A+B link on or off")
    {
        HostBench bench;
        bench.core.setLink(GENERATE(false, true));

        WHEN("the host changes a parameter of Tone A")
        {
            bench.host.changes(HostValue{resonanceA, 80});
            const auto messages = bench.sendAll();
            THEN("only its message is sent, and a dispatch tells it once")
            {
                CHECK(messages == std::vector<midi::Bytes>{ipr(resonanceA, 80)});
                CHECK(bench.core.value(resonanceA) == 80);
                CHECK(bench.core.value(resonanceB) == startingResonance);
                CHECK(bench.requests == 1);
                CHECK(bench.core.startDispatch() == 0);
                CHECK(bench.core.takeHostChanges()
                      == std::vector<SoundChange>{{Target::toneA, Origin::host, {resonanceA.number}}});
                CHECK(bench.core.takeHostChanges().empty());
            }
        }
        WHEN("several changes come before the dispatch")
        {
            for (const int value : {10, 20})
            {
                bench.host.changes(HostValue{resonanceA, value});
                bench.host.changes(HostValue{cutoffA, value});
                bench.host.changes(HostValue{resonanceB, value});
                (void)bench.sendAll();
            }
            THEN("each target is told once, with each number once")
            {
                CHECK(bench.requests == 1);
                CHECK(bench.core.takeHostChanges()
                      == std::vector<SoundChange>{{Target::toneA, Origin::host, {resonanceA.number, cutoffA.number}},
                                                  {Target::toneB, Origin::host, {resonanceB.number}}});
            }
        }
        WHEN("the host chooses the key mode T-Voice")
        {
            bench.host.changes(KeyMode::tVoice);
            THEN("both of its numbers are sent")
            {
                CHECK(bench.sendAll() == std::vector<midi::Bytes>{ipr(keyMode, 0), ipr(keyModeExtension, 2)});
            }
        }
        WHEN("the host chooses a bend range")
        {
            bench.host.changes(BendRange{7});
            const auto seven = bench.sendAll();
            bench.host.changes(BendRange{12});
            const auto twelve = bench.sendAll();
            THEN("its numbers are sent, without the first one for 12 semitones, as when the user chooses it")
            {
                CHECK(seven == std::vector<midi::Bytes>{ipr(bendRange, 0x60), ipr(bendRangeExtension, 0)});
                CHECK(twelve == std::vector<midi::Bytes>{ipr(bendRangeExtension, 1)});
            }
        }
    }
}

SCENARIO("The changes of the host are read at each delay", "[RQ-DAW-004][RQ-DAW-014][DEC-DAW-012]")
{
    GIVEN("an open output and nothing to send")
    {
        HostBench bench;
        bench.core.setDelay(50ms);
        THEN("the next question comes after one delay")
        {
            const auto answer = bench.core.next(bench.now);
            CHECK(answer.messages.empty());
            CHECK(answer.askAgainAt == bench.now + 50ms);
        }
        THEN("it comes earlier if a change waits for a shorter time")
        {
            bench.host.changes(HostValue{resonanceA, 80});
            bench.host.changes(HostValue{cutoffA, 80});
            REQUIRE_FALSE(bench.core.next(bench.now).messages.empty());
            bench.core.sent(bench.now, bench.now, 0);
            CHECK(bench.core.next(bench.now + 30ms).askAgainAt == bench.now + 50ms);
        }
    }
}

SCENARIO("Automated parameters are sent in turn", "[RQ-DAW-015][RQ-MID-005][RQ-MID-006]")
{
    GIVEN("parameters that the host changes at each callback during 10 s of a simulated clock")
    {
        struct Expected
        {
            int parameterCount = 0;
            midi::Duration longestWait{};
        };
        const auto expected = GENERATE(Expected{1, 70ms}, Expected{10, 280ms});
        constexpr int firstNumber = 0x20;
        constexpr auto callbackPeriod = 1333us; // 64 samples at 48 kHz
        constexpr int valueCount = 128;
        HostBench bench;
        std::map<int, midi::TimePoint> lastSent;
        std::map<int, midi::Bytes> lastMessage;
        for (int each = 0; each < expected.parameterCount; ++each)
            lastSent[firstNumber + each] = start;
        midi::Duration longestWait{};
        auto question = start;
        int value = 0;
        const auto sendUntil = [&](midi::TimePoint end)
        {
            while (question <= end)
            {
                const auto answer = bench.core.next(question);
                if (answer.messages.empty())
                {
                    question = std::max(*answer.askAgainAt, question + 1us);
                    continue;
                }
                REQUIRE(answer.messages.size() == 1);
                const auto& message = answer.messages.front();
                constexpr std::size_t numberPlace = 7;
                const int number = message.at(numberPlace);
                longestWait = std::max(longestWait, question - lastSent.at(number));
                lastSent[number] = question;
                lastMessage[number] = message;
                bench.core.sent(question, question, message.size());
            }
        };
        WHEN("the messages are sent")
        {
            for (auto now = start; now < start + 10s; now += callbackPeriod)
            {
                value = (value + 1) % valueCount;
                for (int each = 0; each < expected.parameterCount; ++each)
                    bench.host.changes(HostValue{{Target::toneA, firstNumber + each}, value});
                sendUntil(now);
            }
            sendUntil(start + 11s);
            THEN("none waits longer than the limit, and the last value of each one is sent")
            {
                CAPTURE(expected.parameterCount);
                CHECK(longestWait <= expected.longestWait);
                for (int each = 0; each < expected.parameterCount; ++each)
                    CHECK(lastMessage[firstNumber + each] == ipr({Target::toneA, firstNumber + each}, value));
            }
        }
    }
}

SCENARIO("The session holds the changes of the host with or without an output", "[RQ-DAW-004][DEC-DAW-005][DEC-DAW-012]")
{
    GIVEN("a session with a host")
    {
        midi::SimulatedPorts ports;
        ports.addOutput(output);
        SimulatedHost host;
        Recorder recorder;
        EditorSession session{jx10::ParameterSet::vecoven3(), ports, recorder, [] {}, &host};
        const std::vector<SoundChange> told{{Target::toneB, Origin::host, {resonanceB.number}}};

        WHEN("the host changes a value while no output is open")
        {
            host.changes(HostValue{resonanceB, 80});
            session.readHostChanges();
            THEN("the message thread reads and tells it")
            {
                CHECK(session.value(resonanceB) == 80);
                CHECK(recorder.changes == told);
            }
        }
        WHEN("the host changes a value while an output is open")
        {
            session.chooseOutput(output.identifier);
            host.changes(HostValue{resonanceB, 80});
            const bool isSent = ports.waitUntilSent(output.identifier, 1, timeLimit);
            session.dispatch();
            THEN("the sending thread sends it without being woken, and the dispatch tells it")
            {
                REQUIRE(isSent);
                CHECK(ports.sent(output.identifier) == std::vector<midi::Bytes>{ipr(resonanceB, 80)});
                CHECK(recorder.changes == told);
            }
        }
        WHEN("the host has changed a value that is not read yet, while an output is blocked")
        {
            ports.blockSending(output.identifier);
            session.chooseOutput(output.identifier);
            host.changes(HostValue{resonanceB, 80});
            REQUIRE(ports.waitUntilSendBlocked(output.identifier, timeLimit));
            host.changes(HostValue{cutoffA, 81});
            THEN("the choice of a Tone A would lose it (RQ-SYC-005)")
            {
                CHECK(session.wouldLoseEdits(Target::toneA));
            }
            ports.releaseSending(output.identifier);
        }
        WHEN("the message thread reads while an output is blocked")
        {
            ports.blockSending(output.identifier);
            session.chooseOutput(output.identifier);
            host.changes(HostValue{resonanceB, 80});
            REQUIRE(ports.waitUntilSendBlocked(output.identifier, timeLimit));
            host.changes(HostValue{resonanceB, 81});
            session.readHostChanges();
            const bool isRead = host.isRead();
            ports.releaseSending(output.identifier);
            THEN("the change is left to the sending thread")
            {
                CHECK_FALSE(isRead);
                CHECK(ports.waitUntilSent(output.identifier, 2, timeLimit));
                CHECK(ports.sent(output.identifier) == std::vector<midi::Bytes>{ipr(resonanceB, 80), ipr(resonanceB, 81)});
            }
        }
    }
}

SCENARIO("A Patch chosen drops the changes of the host that are not read yet", "[RQ-SYC-002][RQ-SYC-005]")
{
    GIVEN("a change of the host for a Tone")
    {
        HostBench bench;
        bench.host.changes(HostValue{resonanceB, 80});
        WHEN("a Patch is chosen")
        {
            REQUIRE_FALSE(bench.core.choosePatch(2).empty());
            THEN("its program change leaves alone")
            {
                CHECK(bench.sendAll() == std::vector<midi::Bytes>{{0xC0, 2}});
            }
        }
        WHEN("this Tone is chosen")
        {
            REQUIRE_FALSE(bench.core.chooseTone(Target::toneB, 17).empty());
            THEN("its number leaves alone")
            {
                CHECK(bench.sendAll() == std::vector<midi::Bytes>{ipr({Target::patch, 0x26}, 17)});
            }
        }
    }
}
