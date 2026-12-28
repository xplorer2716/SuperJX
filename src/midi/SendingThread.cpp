// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi/SendingThread.hpp"

#include <utility>

namespace superjx::midi
{

// RQ-MID-009, DEC-MID-003
SendingThread::SendingThread(std::unique_ptr<OutputPort> output, MessageSource& source)
    : port(std::move(output)), messages(source), thread([this] { run(); })
{
}

// RQ-MID-001, DEC-MID-003: the output is closed after the end of its only user, with the other members
SendingThread::~SendingThread()
{
    {
        const std::lock_guard lock(mutex);
        isStopping = true;
    }
    changed.notify_one();
    thread.join();
}

// RQ-MID-011: the lock is never held during a sending
void SendingThread::wake()
{
    {
        const std::lock_guard lock(mutex);
        isWoken = true;
    }
    changed.notify_one();
}

// RQ-MID-001, RQ-MID-005, RQ-MID-010, DEC-MID-003, DEC-MID-006: the lock is released before the source or the output is
// called. The stop is looked at between two answers only, so that the messages of one answer stay together.
void SendingThread::run()
{
    std::unique_lock lock(mutex);
    while (!isStopping)
    {
        // Before the question, not after the wait: a wake-up that comes during the question must end the next wait
        isWoken = false;
        lock.unlock();
        const auto answer = messages.next(Clock::now());
        if (!answer.messages.empty() && !send(answer.messages))
            return;
        lock.lock();
        if (!answer.messages.empty())
            continue;
        const auto isCalled = [this] { return isWoken || isStopping; };
        if (answer.askAgainAt)
            changed.wait_until(lock, *answer.askAgainAt, isCalled);
        else
            changed.wait(lock, isCalled);
    }
}

// RQ-MID-005, RQ-MID-010: sends the messages of one answer, then tells the source; false after a failure
bool SendingThread::send(const std::vector<Bytes>& together)
{
    std::size_t byteCount = 0;
    const auto start = Clock::now();
    for (const auto& message : together)
    {
        if (!port->send(message))
        {
            messages.failed({port->info(), FailureReason::disconnected});
            return false;
        }
        byteCount += message.size();
    }
    messages.sent(start, Clock::now(), byteCount);
    return true;
}

} // namespace superjx::midi
