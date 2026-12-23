// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi/SendQueue.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <cstddef>
#include <optional>
#include <vector>

using namespace superjx::midi;
using namespace std::chrono_literals;

namespace
{

constexpr Key k1{0, 1};
constexpr Key k2{0, 2};
constexpr Key k3{1, 1};
constexpr Duration tick{1};
constexpr Duration byteOnCable = 320us;
constexpr std::size_t shortMessage = 10;
constexpr std::size_t wholeToneMessage = 67; // 21.44 ms on the cable

/// Simulated time, counted from an arbitrary start (RQ-MID-012).
constexpr TimePoint at(Duration elapsed)
{
    return TimePoint{} + 1h + elapsed;
}

/// Takes all the keys, each as soon as it is given, with sendings that take no time (RQ-MID-006).
std::vector<Key> takeAll(SendQueue& queue)
{
    std::vector<Key> taken;
    while (const auto next = queue.nextTime())
    {
        const auto key = queue.take(*next);
        REQUIRE(key.has_value());
        taken.push_back(*key);
        queue.messageSent(*next, *next, shortMessage);
    }
    return taken;
}

} // namespace

SCENARIO("Keys added together leave with a pause after each message", "[RQ-MID-005][RQ-MID-012][DEC-MID-003]")
{
    GIVEN("a delay of 20 ms and 10 keys added at the same time")
    {
        constexpr int keyCount = 10;
        constexpr Duration messageDuration = byteOnCable * shortMessage;
        SendQueue queue;
        queue.setDelay(20ms);
        for (int item = 0; item < keyCount; ++item)
            queue.add({0, item});

        WHEN("the queue is asked every millisecond")
        {
            std::vector<Key> taken;
            std::vector<TimePoint> starts;
            for (auto now = at(0ms); now < at(1s); now += 1ms)
            {
                if (const auto key = queue.take(now))
                {
                    taken.push_back(*key);
                    starts.push_back(now);
                    queue.messageSent(now, now, shortMessage);
                }
            }
            THEN("each key leaves in order, at least 20 ms after the end of the previous message")
            {
                REQUIRE(taken.size() == keyCount);
                CHECK(starts.front() == at(0ms));
                for (std::size_t i = 1; i < taken.size(); ++i)
                {
                    CHECK(taken[i].item == taken[i - 1].item + 1);
                    CHECK(starts[i] - (starts[i - 1] + messageDuration) >= 20ms);
                }
            }
        }
    }
}

SCENARIO("The pause counts from the last byte on the cable", "[RQ-MID-005][RQ-MID-012][DEC-MID-003]")
{
    GIVEN("a message of 67 bytes, longer than the pause, whose sending starts at 0 ms and returns at once")
    {
        SendQueue queue;
        queue.messageSent(at(0ms), at(0ms), wholeToneMessage);
        queue.add(k1);
        THEN("nothing is given at 41 ms, then the key at 42 ms")
        {
            CHECK_FALSE(queue.take(at(41ms)).has_value());
            CHECK(queue.take(at(42ms)) == k1);
        }
        THEN("the next time is the end of its 67 bytes of 0.32 ms plus the pause")
        {
            CHECK(queue.nextTime() == at(41440us));
        }
    }
}

SCENARIO("The pause counts from a sending that returned late", "[RQ-MID-005][RQ-MID-012][DEC-MID-003]")
{
    GIVEN("a message of 67 bytes whose sending returned after 100 ms")
    {
        SendQueue queue;
        queue.messageSent(at(0ms), at(100ms), wholeToneMessage);
        queue.add(k1);
        THEN("the key leaves 20 ms after the return")
        {
            CHECK_FALSE(queue.take(at(120ms) - tick).has_value());
            CHECK(queue.take(at(120ms)) == k1);
        }
    }
}

SCENARIO("The next time is the first one at which a key is given", "[RQ-MID-005][RQ-MID-012][DEC-MID-003]")
{
    GIVEN("a message already sent and a waiting key")
    {
        SendQueue queue;
        queue.messageSent(at(0ms), at(0ms), shortMessage);
        queue.add(k1);
        const auto next = queue.nextTime();
        REQUIRE(next.has_value());
        THEN("nothing is given one tick before it")
        {
            CHECK_FALSE(queue.take(*next - tick).has_value());
            CHECK(queue.contains(k1));
        }
        THEN("the key is given exactly at it")
        {
            CHECK(queue.take(*next) == k1);
        }
    }
    GIVEN("a queue that has sent nothing")
    {
        SendQueue queue;
        queue.add(k1);
        THEN("the next time is already past and the key is given at once")
        {
            const auto next = queue.nextTime();
            REQUIRE(next.has_value());
            CHECK(*next <= at(0ms));
            CHECK(queue.take(at(0ms)) == k1);
        }
    }
    GIVEN("a queue where nothing waits")
    {
        SendQueue queue;
        THEN("there is no next time and no key")
        {
            CHECK_FALSE(queue.nextTime().has_value());
            CHECK_FALSE(queue.take(at(0ms)).has_value());
        }
    }
}

SCENARIO("A key that already waits keeps its place", "[RQ-MID-006][RQ-MID-012][DEC-MID-003]")
{
    GIVEN("the waiting keys K1, K2 and K3")
    {
        SendQueue queue;
        queue.add(k1);
        queue.add(k2);
        queue.add(k3);
        WHEN("K1 is added again")
        {
            queue.add(k1);
            THEN("the order stays K1, K2, K3 and K1 leaves once")
            {
                CHECK(takeAll(queue) == std::vector{k1, k2, k3});
            }
        }
        WHEN("K1 is added again after it has left")
        {
            REQUIRE(queue.take(at(0ms)) == k1);
            queue.add(k1);
            THEN("it waits at the end")
            {
                CHECK(takeAll(queue) == std::vector{k2, k3, k1});
            }
        }
    }
}

SCENARIO("A new delay applies to the message already sent", "[RQ-MID-005][RQ-MID-012][DEC-MID-003]")
{
    GIVEN("a key that waits after a message that ended at 0 ms, with a delay of 20 ms")
    {
        SendQueue queue;
        queue.setDelay(20ms);
        queue.messageSent(at(-10ms), at(0ms), shortMessage);
        queue.add(k1);
        WHEN("the delay goes to 50 ms")
        {
            queue.setDelay(50ms);
            THEN("the key leaves 50 ms after the end of the message")
            {
                CHECK_FALSE(queue.take(at(50ms) - tick).has_value());
                CHECK(queue.take(at(50ms)) == k1);
            }
        }
    }
}

SCENARIO("A key added after the pause leaves at once", "[RQ-MID-005][RQ-MID-012][DEC-MID-003]")
{
    GIVEN("an empty queue whose last message ended more than one delay ago")
    {
        SendQueue queue;
        queue.messageSent(at(-10ms), at(0ms), shortMessage);
        WHEN("a key is added at 21 ms")
        {
            queue.add(k1);
            THEN("it can leave at 21 ms")
            {
                CHECK(queue.take(at(21ms)) == k1);
            }
        }
    }
}

SCENARIO("Waiting keys can be found and removed", "[RQ-MID-006][RQ-MID-012][DEC-MID-003]")
{
    GIVEN("a new queue")
    {
        SendQueue queue;
        THEN("nothing waits")
        {
            CHECK_FALSE(queue.nextTime().has_value());
            CHECK_FALSE(queue.contains(k1));
        }
    }
    GIVEN("two keys of one target around a key of another target")
    {
        SendQueue queue;
        queue.add(k1);
        queue.add(k3);
        queue.add(k2);
        THEN("each one is found")
        {
            CHECK(queue.contains(k1));
            CHECK(queue.contains(k2));
            CHECK(queue.contains(k3));
        }
        WHEN("the keys of the first target are removed")
        {
            queue.removeIf([](const Key& key) { return key.target == k1.target; });
            THEN("only the other key waits")
            {
                CHECK_FALSE(queue.contains(k1));
                CHECK_FALSE(queue.contains(k2));
                CHECK(takeAll(queue) == std::vector{k3});
            }
        }
        WHEN("the last key is taken")
        {
            takeAll(queue);
            THEN("nothing waits any more")
            {
                CHECK_FALSE(queue.nextTime().has_value());
                CHECK_FALSE(queue.contains(k1));
            }
        }
    }
}
