// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi/SendingThread.hpp"
#include "midi/SimulatedPorts.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

using namespace superjx::midi;

namespace
{

using Messages = std::vector<Bytes>;

const PortInfo port{"id-1", "MIDI Interface"};

// Targets of the keys of these tests: a change leaves as one message or as three controllers
constexpr int sysExTarget = 0;
constexpr int nrpnTarget = 1;
constexpr Key nrpnKey{nrpnTarget, 64};

constexpr std::size_t sysExByteCount = 4;
constexpr std::size_t nrpnByteCount = 9;

// Long enough never to be reached by a test that passes, so that a test that fails still ends
constexpr std::chrono::seconds timeLimit{10};
// Shows that something has not happened
constexpr std::chrono::milliseconds shortWait{50};
// Enough for a stop that has been announced to begin, even on a busy machine
constexpr std::chrono::milliseconds stopWait{200};
// Pause that no test waits for
constexpr std::chrono::minutes longDelay{5};

/// Key of a change that leaves as one message (RQ-MID-012).
constexpr Key sysExKey(int item)
{
    return {sysExTarget, item};
}

/// Messages of a change, different for each key (RQ-MID-005, RQ-MID-012).
Messages messagesOf(Key key)
{
    constexpr int dataValueCount = 128;
    const auto high = static_cast<std::uint8_t>(key.item / dataValueCount);
    const auto low = static_cast<std::uint8_t>(key.item % dataValueCount);
    if (key.target == nrpnTarget)
        return {{0xB0, 0x63, 0x00}, {0xB0, 0x62, 0x17}, {0xB0, 0x06, low}};
    return {{0xF0, high, low, 0xF7}};
}

/// Output that fails after a number of messages (RQ-MID-010, RQ-MID-012).
class ShortLivedOutput final : public OutputPort
{
public:
    /// The messages that leave go into the list, which must live longer (RQ-MID-012).
    ShortLivedOutput(std::size_t messageCount, Messages& sentMessages) : limit(messageCount), messages(sentMessages) {}

    // RQ-MID-010
    const PortInfo& info() const noexcept override { return port; }

    // RQ-MID-010
    bool send(std::span<const std::uint8_t> message) override
    {
        if (messages.size() == limit)
            return false;
        messages.emplace_back(message.begin(), message.end());
        return true;
    }

private:
    std::size_t limit;
    Messages& messages;
};

/// What the thread tells after an answer has left (RQ-MID-005).
struct Sending
{
    TimePoint start;
    TimePoint returned;
    std::size_t byteCount = 0;
};

/// Source with one lock for its questions and its changes, as in the editing session (RQ-MID-012, DEC-MID-006).
class QueuedSource final : public MessageSource
{
public:
    /// Sets the pause after each message; without it, the cable time does not count either (RQ-MID-005).
    void setDelay(Duration delay)
    {
        const std::lock_guard lock(mutex);
        queue.setDelay(delay);
        isPaced = true;
    }

    /// Asks for the sending of a key, without waking the thread (RQ-MID-011).
    void change(Key key)
    {
        const std::lock_guard lock(mutex);
        queue.add(key);
    }

    /// Makes the next answers empty, with a time already past (RQ-MID-012).
    void answerPastTime(int count)
    {
        const std::lock_guard lock(mutex);
        pastAnswers = count;
    }

    /// Keeps the thread in its next question, once the answer is chosen (RQ-MID-012).
    void holdNextQuestion()
    {
        const std::lock_guard lock(mutex);
        isHoldAsked = true;
    }

    /// Ends the held question; false if it ended by itself, after the time limit (RQ-MID-012).
    bool releaseQuestion()
    {
        const std::lock_guard lock(mutex);
        const bool wasHeld = std::exchange(isHeld, false);
        changed.notify_all();
        return wasHeld;
    }

    /// Waits until a question is held; false after the time limit (RQ-MID-012).
    bool waitUntilHeld()
    {
        std::unique_lock lock(mutex);
        return changed.wait_for(lock, timeLimit, [this] { return isHeld; });
    }

    /// Waits until the thread has nothing to do; false after the time limit (RQ-MID-012).
    bool waitUntilIdle()
    {
        std::unique_lock lock(mutex);
        return changed.wait_for(lock, timeLimit, [this] { return isIdle; });
    }

    /// Waits for a number of questions; false after the limit (RQ-MID-012).
    bool waitUntilAsked(int count, std::chrono::milliseconds limit)
    {
        std::unique_lock lock(mutex);
        return changed.wait_for(lock, limit, [&] { return questions >= count; });
    }

    /// Waits for a number of complete answers sent; false after the time limit (RQ-MID-012).
    bool waitUntilTold(std::size_t count)
    {
        std::unique_lock lock(mutex);
        return changed.wait_for(lock, timeLimit, [&] { return sendings.size() >= count; });
    }

    /// Waits for a number of failures; false after the limit (RQ-MID-010).
    bool waitUntilFailed(std::size_t count, std::chrono::milliseconds limit)
    {
        std::unique_lock lock(mutex);
        return changed.wait_for(lock, limit, [&] { return failures.size() >= count; });
    }

    /// Number of questions asked by the thread (RQ-MID-012).
    int questionCount()
    {
        const std::lock_guard lock(mutex);
        return questions;
    }

    /// Complete answers sent, in order (RQ-MID-005).
    std::vector<Sending> toldSendings()
    {
        const std::lock_guard lock(mutex);
        return sendings;
    }

    /// Failures reported, in order (RQ-MID-010).
    std::vector<PortFailure> toldFailures()
    {
        const std::lock_guard lock(mutex);
        return failures;
    }

    // First waiting key, or the time of the next one (RQ-MID-005, DEC-MID-003)
    NextMessages next(TimePoint now) override
    {
        std::unique_lock lock(mutex);
        ++questions;
        const auto answer = chooseAnswer(now);
        isIdle = answer.messages.empty() && !answer.askAgainAt;
        if (std::exchange(isHoldAsked, false))
        {
            isHeld = true;
            changed.notify_all();
            changed.wait_for(lock, timeLimit, [this] { return !isHeld; });
            isHeld = false;
        }
        changed.notify_all();
        return answer;
    }

    // Starts the pause (RQ-MID-005)
    void sent(TimePoint start, TimePoint returned, std::size_t byteCount) override
    {
        const std::lock_guard lock(mutex);
        if (isPaced)
            queue.messageSent(start, returned, byteCount);
        sendings.push_back({start, returned, byteCount});
        changed.notify_all();
    }

    // Keeps the failure (RQ-MID-010)
    void failed(const PortFailure& failure) override
    {
        const std::lock_guard lock(mutex);
        failures.push_back(failure);
        changed.notify_all();
    }

private:
    // Called with the lock held (RQ-MID-005)
    NextMessages chooseAnswer(TimePoint now)
    {
        if (pastAnswers > 0)
        {
            --pastAnswers;
            return {{}, TimePoint{}};
        }
        if (const auto key = queue.take(now))
            return {messagesOf(*key), std::nullopt};
        return {{}, queue.nextTime()};
    }

    std::mutex mutex;
    std::condition_variable changed;
    SendQueue queue;
    bool isPaced = false;
    int pastAnswers = 0;
    int questions = 0;
    bool isIdle = false;
    bool isHoldAsked = false;
    bool isHeld = false;
    std::vector<Sending> sendings;
    std::vector<PortFailure> failures;
};

/// Sending thread with its source and a simulated output (RQ-MID-012).
struct Bench
{
    SimulatedPorts ports;
    QueuedSource source;
    std::optional<SendingThread> thread;

    /// Adds the output, still closed (RQ-MID-012).
    Bench() { ports.addOutput(port); }

    /// Releases the output, so that a failed test does not wait forever (RQ-MID-012).
    ~Bench() { ports.releaseSending(port.identifier); }

    Bench(const Bench&) = delete;
    Bench& operator=(const Bench&) = delete;

    /// Opens the output and starts the thread (RQ-MID-009).
    void start()
    {
        auto opening = ports.openOutput(port.identifier);
        REQUIRE(std::holds_alternative<std::unique_ptr<OutputPort>>(opening));
        thread.emplace(std::get<std::unique_ptr<OutputPort>>(std::move(opening)), source);
    }

    /// Changes a value as the editing session will (RQ-MID-011). During a blocked sending, a test changes the source only:
    /// a wake-up that waited for the sending would keep the test from releasing it.
    void request(Key key)
    {
        source.change(key);
        thread->wake();
    }

    /// Starts the thread and waits until the sending of this key is blocked (RQ-MID-011).
    void startBlocked(Key key)
    {
        ports.blockSending(port.identifier);
        source.change(key);
        start();
        REQUIRE(ports.waitUntilSendBlocked(port.identifier, timeLimit));
    }

    /// Stops the thread during a blocked sending, and tells whether the stop waited for it (RQ-MID-001).
    /// The first sending is released once the stop has begun, then the others slowly, one by one.
    bool stopDuringSending()
    {
        bool hasWaited = false;
        std::promise<void> stopping;
        const auto stop = std::async(std::launch::async,
                                     [&]
                                     {
                                         stopping.set_value();
                                         thread.reset();
                                     });
        stopping.get_future().wait();
        std::this_thread::sleep_for(stopWait);
        while (stop.wait_for(shortWait) != std::future_status::ready)
        {
            hasWaited = true;
            ports.releaseSending(port.identifier);
            ports.blockSending(port.identifier);
        }
        return hasWaited;
    }

    /// Messages that have left (RQ-MID-012).
    Messages sent() const { return ports.sent(port.identifier); }
};

} // namespace

SCENARIO("The sending thread misses no wake-up", "[RQ-MID-009][RQ-MID-011][RQ-MID-012][DEC-MID-003]")
{
    GIVEN("a thread with nothing to send")
    {
        Bench bench;

        WHEN("a change is requested 1000 times, each time as soon as the thread has nothing to do")
        {
            constexpr int changeCount = 1000;
            bench.start();
            Messages expected;
            for (int item = 0; item < changeCount; ++item)
            {
                REQUIRE(bench.source.waitUntilIdle());
                bench.request(sysExKey(item));
                expected.push_back(messagesOf(sysExKey(item)).front());
                REQUIRE(bench.source.waitUntilTold(expected.size()));
            }
            THEN("each message leaves, in order")
            {
                CHECK(bench.sent() == expected);
            }
        }
        WHEN("a change is requested between the answer to a question and the wait that follows")
        {
            bench.source.holdNextQuestion();
            bench.start();
            REQUIRE(bench.source.waitUntilHeld());
            bench.request(sysExKey(1));
            const bool wasHeld = bench.source.releaseQuestion();
            THEN("the wake-up does not wait for the question, and the message leaves")
            {
                CHECK(wasHeld);
                CHECK(bench.source.waitUntilTold(1));
                CHECK(bench.sent() == messagesOf(sysExKey(1)));
            }
        }
    }
}

SCENARIO("The sending thread asks nothing while nothing changes", "[RQ-MID-005][RQ-MID-012][DEC-MID-003]")
{
    GIVEN("a thread with nothing to send")
    {
        Bench bench;

        WHEN("nothing changes, then the thread is woken for nothing")
        {
            bench.start();
            REQUIRE(bench.source.waitUntilIdle());
            const bool askedAlone = bench.source.waitUntilAsked(2, shortWait);
            bench.thread->wake();
            const bool askedOnce = bench.source.waitUntilAsked(2, timeLimit);
            const bool askedAgain = bench.source.waitUntilAsked(3, shortWait);
            THEN("it asks one question at its start and one after the wake-up")
            {
                CHECK_FALSE(askedAlone);
                CHECK(askedOnce);
                CHECK_FALSE(askedAgain);
                CHECK(bench.sent().empty());
            }
        }
        WHEN("the time of the next question is already past")
        {
            constexpr int pastAnswerCount = 3;
            bench.source.answerPastTime(pastAnswerCount);
            bench.source.change(sysExKey(1));
            bench.start();
            THEN("the thread asks again at once, until it gets the message")
            {
                CHECK(bench.source.waitUntilTold(1));
                CHECK(bench.sent() == messagesOf(sysExKey(1)));
                CHECK(bench.source.waitUntilAsked(pastAnswerCount + 1, timeLimit));
            }
        }
    }
}

SCENARIO("The sending thread respects the pause of the queue", "[RQ-MID-005][DEC-MID-003]")
{
    GIVEN("changes that wait, with a delay of 20 ms")
    {
        constexpr int changeCount = 4;
        // Two questions for each message are enough; a thread that does not sleep would ask thousands of them
        constexpr int maximumQuestionCount = 10 * changeCount;
        Bench bench;
        bench.source.setDelay(defaultDelay);
        Messages expected;
        for (int item = 0; item < changeCount; ++item)
        {
            bench.source.change(sysExKey(item));
            expected.push_back(messagesOf(sysExKey(item)).front());
        }

        WHEN("the thread sends them without being woken")
        {
            bench.start();
            REQUIRE(bench.source.waitUntilTold(expected.size()));
            const auto sendings = bench.source.toldSendings();
            THEN("each one starts at least one delay after the end of the previous one")
            {
                CHECK(bench.sent() == expected);
                for (std::size_t index = 1; index < sendings.size(); ++index)
                    CHECK(sendings[index].start - sendings[index - 1].returned >= defaultDelay);
            }
            THEN("the thread sleeps during the pauses")
            {
                CHECK(bench.source.questionCount() <= maximumQuestionCount);
            }
        }
    }
}

SCENARIO("A long pause of the sending thread can be interrupted", "[RQ-MID-001][RQ-MID-005][DEC-MID-003]")
{
    GIVEN("a thread that waits for the end of a long pause, with a change that waits")
    {
        Bench bench;
        bench.source.setDelay(longDelay);
        bench.source.change(sysExKey(0));
        bench.source.change(sysExKey(1));
        bench.start();
        // The second question gives the time of the end of the pause
        REQUIRE(bench.source.waitUntilAsked(2, timeLimit));
        REQUIRE(bench.sent() == messagesOf(sysExKey(0)));

        WHEN("the delay becomes short and the thread is woken")
        {
            bench.source.setDelay(defaultDelay);
            bench.thread->wake();
            THEN("the change leaves without waiting for the end of the long pause")
            {
                CHECK(bench.source.waitUntilTold(2));
            }
        }
        WHEN("the thread is stopped")
        {
            const auto start = Clock::now();
            bench.thread.reset();
            THEN("it ends at once and the change stays")
            {
                CHECK(Clock::now() - start < timeLimit);
                CHECK(bench.sent() == messagesOf(sysExKey(0)));
            }
        }
    }
}

SCENARIO("A change request does not wait for a blocked sending", "[RQ-MID-011][DEC-MID-003]")
{
    GIVEN("an output whose sending does not return")
    {
        Bench bench;
        bench.startBlocked(sysExKey(0));

        WHEN("1000 changes are requested")
        {
            constexpr int changeCount = 1000;
            constexpr int minimumFastCount = 990; // 99 %
            constexpr std::chrono::milliseconds fastDuration{1};
            // On another thread, so that the test ends even if a request is blocked
            auto requests = std::async(std::launch::async,
                                       [&]
                                       {
                                           std::vector<Duration> durations;
                                           for (int item = 1; item <= changeCount; ++item)
                                           {
                                               const auto start = Clock::now();
                                               bench.request(sysExKey(item));
                                               durations.push_back(Clock::now() - start);
                                           }
                                           return durations;
                                       });
            const bool haveReturned = requests.wait_for(timeLimit) == std::future_status::ready;
            const bool isNothingSent = bench.sent().empty();
            bench.ports.releaseSending(port.identifier);
            const auto durations = requests.get();
            THEN("all return while the sending is still blocked, 99 % of them in less than 1 ms")
            {
                CHECK(haveReturned);
                CHECK(isNothingSent);
                CHECK(std::ranges::count_if(durations, [&](Duration duration) { return duration < fastDuration; }) >= minimumFastCount);
            }
        }
    }
}

SCENARIO("The sending thread stops without sending what waits", "[RQ-MID-001][RQ-MID-009][RQ-MID-012][DEC-MID-003]")
{
    constexpr int waitingCount = 80;

    GIVEN("a thread that sleeps while 80 messages wait")
    {
        Bench bench;
        bench.start();
        REQUIRE(bench.source.waitUntilIdle());
        for (int item = 0; item < waitingCount; ++item)
            bench.source.change(sysExKey(item));
        REQUIRE(bench.ports.isOutputOpen(port.identifier));

        WHEN("it is stopped")
        {
            bench.thread.reset();
            THEN("it asks nothing more, nothing leaves and the output is closed")
            {
                CHECK(bench.source.questionCount() == 1);
                CHECK(bench.sent().empty());
                CHECK_FALSE(bench.ports.isOutputOpen(port.identifier));
            }
        }
    }
    GIVEN("a thread that is sending the first of 80 messages")
    {
        Bench bench;
        bench.startBlocked(sysExKey(0));
        for (int item = 1; item < waitingCount; ++item)
            bench.source.change(sysExKey(item));

        WHEN("it is stopped")
        {
            const bool hasWaited = bench.stopDuringSending();
            THEN("it waits for the end of the current message, then the others stay and the output is closed")
            {
                CHECK(hasWaited);
                CHECK(bench.sent() == messagesOf(sysExKey(0)));
                CHECK(bench.source.toldSendings().size() == 1);
                CHECK_FALSE(bench.ports.isOutputOpen(port.identifier));
            }
        }
    }
    GIVEN("a thread that is sending the first of three controllers")
    {
        Bench bench;
        bench.startBlocked(nrpnKey);

        WHEN("it is stopped")
        {
            const bool hasWaited = bench.stopDuringSending();
            THEN("the change is not cut")
            {
                CHECK(hasWaited);
                CHECK(bench.sent() == messagesOf(nrpnKey));
                CHECK(bench.source.toldSendings().size() == 1);
            }
        }
    }
}

SCENARIO("The three controllers of a change leave together", "[RQ-MID-005][RQ-MID-012][DEC-MID-003]")
{
    GIVEN("a change whose first controller is being sent")
    {
        Bench bench;
        bench.startBlocked(nrpnKey);

        WHEN("another change is requested before the other controllers")
        {
            bench.source.change(sysExKey(1));
            bench.ports.releaseSending(port.identifier);
            REQUIRE(bench.source.waitUntilTold(2));
            THEN("the three controllers leave in order, then the other message")
            {
                auto expected = messagesOf(nrpnKey);
                expected.push_back(messagesOf(sysExKey(1)).front());
                CHECK(bench.sent() == expected);
            }
            THEN("they are told as one message, with the size of the three")
            {
                const auto sendings = bench.source.toldSendings();
                REQUIRE(sendings.size() == 2);
                CHECK(sendings[0].byteCount == nrpnByteCount);
                CHECK(sendings[1].byteCount == sysExByteCount);
                CHECK(sendings[0].start <= sendings[0].returned);
                CHECK(sendings[0].returned <= sendings[1].start);
            }
        }
    }
}

SCENARIO("The sending thread reports a failure once and sends nothing more", "[RQ-MID-010][RQ-MID-012][DEC-MID-003]")
{
    const std::vector expectedFailures{PortFailure{port, FailureReason::disconnected}};

    GIVEN("two changes that wait for an output that fails")
    {
        Bench bench;
        bench.ports.failSending(port.identifier);
        bench.source.change(nrpnKey);
        bench.source.change(sysExKey(1));

        WHEN("the thread sends the first one, and another change is requested")
        {
            bench.start();
            REQUIRE(bench.source.waitUntilFailed(1, timeLimit));
            bench.request(sysExKey(2));
            const bool failedAgain = bench.source.waitUntilFailed(2, shortWait);
            bench.thread.reset();
            THEN("one failure is reported, nothing more is asked and the thread can be stopped")
            {
                CHECK_FALSE(failedAgain);
                CHECK(bench.source.toldFailures() == expectedFailures);
                CHECK(bench.source.questionCount() == 1);
                CHECK(bench.source.toldSendings().empty());
                CHECK(bench.sent().empty());
                CHECK_FALSE(bench.ports.isOutputOpen(port.identifier));
            }
        }
    }
    GIVEN("an output that fails at the second controller of a change")
    {
        QueuedSource source;
        source.change(nrpnKey);
        source.change(sysExKey(1));
        Messages sent;

        WHEN("the change is sent")
        {
            std::optional<SendingThread> thread;
            thread.emplace(std::make_unique<ShortLivedOutput>(1, sent), source);
            REQUIRE(source.waitUntilFailed(1, timeLimit));
            thread.reset();
            THEN("one failure is reported, the third controller stays and the change is not told as sent")
            {
                CHECK(source.toldFailures() == expectedFailures);
                CHECK(source.toldSendings().empty());
                CHECK(source.questionCount() == 1);
                CHECK(sent == Messages{messagesOf(nrpnKey).front()});
            }
        }
    }
    GIVEN("an output that disappears during a sending")
    {
        Bench bench;
        bench.startBlocked(nrpnKey);
        bench.ports.removeOutput(port.identifier);

        WHEN("the sending returns")
        {
            bench.ports.releaseSending(port.identifier);
            REQUIRE(bench.source.waitUntilFailed(1, timeLimit));
            bench.thread.reset();
            THEN("one failure is reported and the change is not told as sent")
            {
                CHECK(bench.source.toldFailures() == expectedFailures);
                CHECK(bench.source.toldSendings().empty());
                CHECK(bench.sent().empty());
            }
        }
    }
}
