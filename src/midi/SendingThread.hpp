// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi/Ports.hpp"
#include "midi/SendQueue.hpp"

#include <condition_variable>
#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>

namespace superjx::midi
{

/// Answer of a source: messages that leave together, or the time of the next question, or neither if nothing waits.
/// No message is empty. The time is ignored if there are messages: the next question follows their sending.
struct NextMessages
{
    std::vector<Bytes> messages;
    std::optional<TimePoint> askAgainAt;
};

/// Gives the messages to send. Every function is called by the sending thread, which holds no lock. None may throw, which
/// would end the program, nor wait for the thread that destroys the SendingThread, which waits for them.
/// Each answer with messages is followed by one call of sent() or failed() before the next question, even during a stop.
class MessageSource
{
public:
    MessageSource() = default;
    MessageSource(const MessageSource&) = delete;
    MessageSource& operator=(const MessageSource&) = delete;
    virtual ~MessageSource() = default;

    [[nodiscard]] virtual NextMessages next(TimePoint now) = 0;

    /// The messages given last have left, all of them.
    virtual void sent(TimePoint start, TimePoint returned, std::size_t byteCount) = 0;

    /// The output cannot be used any more; called once, and nothing is asked afterwards. The output stays open until the
    /// SendingThread is destroyed: it cannot be opened again before.
    virtual void failed(const PortFailure& failure) = 0;
};

/// Only user of an open output, which it closes at its end. It exists only while an output is open.
class SendingThread
{
public:
    /// The source must live longer than this object. It can be called before the constructor returns.
    SendingThread(std::unique_ptr<OutputPort> output, MessageSource& source);
    SendingThread(const SendingThread&) = delete;
    SendingThread& operator=(const SendingThread&) = delete;

    /// Ends after the current message at most, then closes the output. The source can be called until it returns, and never
    /// afterwards. It must not be called by the source, nor with a lock that the source takes.
    ~SendingThread();

    /// Tells that the source may have something new; never waits for a sending, and can be called with a lock of the source.
    void wake();

private:
    void run();
    [[nodiscard]] bool send(const std::vector<Bytes>& together);

    std::unique_ptr<OutputPort> port;
    MessageSource& messages;
    std::mutex mutex;
    std::condition_variable changed;
    bool isWoken = false;
    bool isStopping = false;
    std::thread thread; ///< Last member: it starts when the others exist.
};

} // namespace superjx::midi
