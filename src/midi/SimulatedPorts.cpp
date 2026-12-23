// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi/SimulatedPorts.hpp"

#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <utility>

namespace superjx::midi
{

// What the simulated ports and the opened ports share (RQ-MID-012, DEC-MID-001).
// The mutex protects all the members. It is never held while a receiver or the listener is called (DEC-MID-006).
struct SimulatedPorts::State
{
    /// Port that has been added; it stays here after its removal (RQ-MID-010).
    template <typename OpenPort>
    struct Device
    {
        PortInfo info;
        bool present = true;
        std::optional<FailureReason> refusal;
        OpenPort* opened = nullptr; // Exists until its destructor, connected or not
        bool connected = false;
    };

    /// Input (RQ-MID-012).
    struct InputDevice : Device<Input>
    {
        // Stops the deliveries, without waiting for those in progress (RQ-MID-010)
        void disconnect() { connected = false; }
    };

    /// Output, with what it has sent and the way its sending behaves (RQ-MID-011, RQ-MID-012).
    struct OutputDevice : Device<Output>
    {
        std::vector<Bytes> sent;
        bool failing = false;
        bool blocking = false;
        bool sendIsBlocked = false;
        std::uint64_t releases = 0; // Counted, so that a release is seen even if the output is blocked again at once

        // Lets the blocked sending end (RQ-MID-012)
        void release()
        {
            sendIsBlocked = false;
            ++releases;
        }

        // Makes the sendings fail, the blocked one included (RQ-MID-010)
        void disconnect()
        {
            connected = false;
            release();
        }
    };

    std::mutex mutex;
    std::condition_variable changed;
    std::deque<InputDevice> inputs; // Never erased: the opened ports refer to their device
    std::deque<OutputDevice> outputs;
    std::function<void()> listener;

    // Device with this identifier, null if it was never added (RQ-MID-001)
    template <typename AnyDevice>
    static AnyDevice* find(std::deque<AnyDevice>& devices, const std::string& identifier)
    {
        const auto found = std::ranges::find_if(devices, [&](const AnyDevice& device) { return device.info.identifier == identifier; });
        return found == devices.end() ? nullptr : &*found;
    }

    // Device that a control names (RQ-MID-012)
    template <typename AnyDevice>
    static AnyDevice& known(std::deque<AnyDevice>& devices, const std::string& identifier)
    {
        if (auto* device = find(devices, identifier))
            return *device;
        throw std::invalid_argument("no simulated port was added with the identifier " + identifier);
    }

    // Ports of the list (RQ-MID-001)
    template <typename AnyDevice>
    std::vector<PortInfo> list(const std::deque<AnyDevice>& devices)
    {
        const std::lock_guard lock(mutex);
        std::vector<PortInfo> ports;
        for (const auto& device : devices)
            if (device.present)
                ports.push_back(device.info);
        return ports;
    }

    // Adds a device to the list and tells it (RQ-MID-010)
    template <typename AnyDevice>
    void add(std::deque<AnyDevice>& devices, const PortInfo& port)
    {
        {
            const std::lock_guard lock(mutex);
            auto* device = find(devices, port.identifier);
            if (device != nullptr && device->present)
                throw std::invalid_argument("two simulated ports cannot have the identifier " + port.identifier);
            if (device == nullptr)
                device = &devices.emplace_back();
            device->info = port;
            device->present = true;
        }
        callListener();
    }

    // Removes a device from the list, disconnects its port and tells it (RQ-MID-010)
    template <typename AnyDevice>
    void remove(std::deque<AnyDevice>& devices, const std::string& identifier)
    {
        {
            const std::lock_guard lock(mutex);
            auto& device = known(devices, identifier);
            if (!device.present)
                throw std::invalid_argument("the simulated port is already removed: " + identifier);
            device.present = false;
            device.disconnect();
            changed.notify_all(); // Before the listener, which may wait for the end of a sending
        }
        callListener();
    }

    // Reason why a port cannot be opened, if there is one (RQ-MID-010)
    template <typename AnyDevice>
    static std::optional<PortFailure> openingFailure(std::deque<AnyDevice>& devices, const std::string& identifier)
    {
        const auto* device = find(devices, identifier);
        if (device == nullptr || !device->present)
            return PortFailure{{identifier, {}}, FailureReason::notFound};
        if (device->opened != nullptr)
            return PortFailure{device->info, FailureReason::alreadyUsed};
        if (device->refusal)
            return PortFailure{device->info, *device->refusal};
        return std::nullopt;
    }

    // Tells a change of the list, with a copy of the listener because it may replace itself (RQ-MID-010, DEC-MID-006)
    void callListener()
    {
        std::unique_lock lock(mutex);
        const auto current = listener;
        lock.unlock();
        if (current)
            current();
    }
};

// Open input (RQ-MID-001, RQ-MID-012, DEC-MID-001)
class SimulatedPorts::Input final : public InputPort
{
public:
    // Called with the lock held (RQ-MID-001)
    Input(std::shared_ptr<State> state, State::InputDevice& device, Receiver receiver)
        : shared(std::move(state)), simulated(device), portInfo(device.info), onMessage(std::move(receiver))
    {
    }

    // Closes the input, then waits for the deliveries in progress (RQ-MID-001)
    ~Input() override
    {
        std::unique_lock lock(shared->mutex);
        simulated.disconnect();
        shared->changed.wait(lock, [this] { return deliveryCount == 0; });
        simulated.opened = nullptr;
    }

    // Port as it was when it was opened (RQ-MID-001)
    const PortInfo& info() const noexcept override { return portInfo; }

    // Calls the receiver without the lock, which is held again at the end, even after an exception (RQ-MID-012, DEC-MID-006)
    void deliver(std::unique_lock<std::mutex>& lock, std::span<const std::uint8_t> message)
    {
        /// Marks the delivery, so that the port is not destroyed before its end (RQ-MID-001).
        struct Delivery
        {
            Input& input;
            std::unique_lock<std::mutex>& lock;

            // Starts the delivery (RQ-MID-001)
            Delivery(Input& port, std::unique_lock<std::mutex>& held) : input(port), lock(held)
            {
                ++input.deliveryCount;
                lock.unlock();
            }

            // Ends the delivery; the port can be destroyed as soon as the lock is released (RQ-MID-001)
            ~Delivery()
            {
                lock.lock();
                --input.deliveryCount;
                input.shared->changed.notify_all();
            }

            Delivery(const Delivery&) = delete;
            Delivery& operator=(const Delivery&) = delete;
        };

        const Delivery delivery(*this, lock);
        onMessage(message);
    }

private:
    std::shared_ptr<State> shared;
    State::InputDevice& simulated;
    PortInfo portInfo;
    Receiver onMessage;
    int deliveryCount = 0; // Protected by the mutex of the state
};

// Open output (RQ-MID-001, RQ-MID-012, DEC-MID-001)
class SimulatedPorts::Output final : public OutputPort
{
public:
    // Called with the lock held (RQ-MID-001)
    Output(std::shared_ptr<State> state, State::OutputDevice& device)
        : shared(std::move(state)), simulated(device), portInfo(device.info)
    {
    }

    // Closes the output (RQ-MID-001)
    ~Output() override
    {
        const std::lock_guard lock(shared->mutex);
        simulated.disconnect();
        simulated.opened = nullptr;
    }

    // Port as it was when it was opened (RQ-MID-001)
    const PortInfo& info() const noexcept override { return portInfo; }

    // Records the message, after the release if the output is blocked (RQ-MID-010 to RQ-MID-012)
    bool send(std::span<const std::uint8_t> message) override
    {
        std::unique_lock lock(shared->mutex);
        if (simulated.connected && simulated.blocking)
        {
            simulated.sendIsBlocked = true;
            shared->changed.notify_all();
            shared->changed.wait(lock, [this, releases = simulated.releases] { return simulated.releases != releases; });
        }
        // The port may have been disconnected during the wait
        if (!simulated.connected || simulated.failing)
            return false;
        simulated.sent.emplace_back(message.begin(), message.end());
        shared->changed.notify_all();
        return true;
    }

private:
    std::shared_ptr<State> shared;
    State::OutputDevice& simulated;
    PortInfo portInfo;
};

// RQ-MID-012
SimulatedPorts::SimulatedPorts() : shared(std::make_shared<State>()) {}

// RQ-MID-012: nothing could release a blocked sending afterwards, and a listener that owns a port would never be freed
SimulatedPorts::~SimulatedPorts()
{
    {
        const std::lock_guard lock(shared->mutex);
        for (auto& device : shared->inputs)
            device.disconnect();
        for (auto& device : shared->outputs)
            device.disconnect();
        shared->changed.notify_all();
    }
    onListChange({}); // After the end of the sendings, since the listener may own the thread that sends
}

// RQ-MID-001
std::vector<PortInfo> SimulatedPorts::inputs() const
{
    return shared->list(shared->inputs);
}

// RQ-MID-001
std::vector<PortInfo> SimulatedPorts::outputs() const
{
    return shared->list(shared->outputs);
}

// RQ-MID-001, RQ-MID-010
std::variant<std::unique_ptr<InputPort>, PortFailure> SimulatedPorts::openInput(const std::string& identifier, Receiver receiver)
{
    const std::lock_guard lock(shared->mutex);
    if (const auto failure = State::openingFailure(shared->inputs, identifier))
        return *failure;
    auto& device = State::known(shared->inputs, identifier);
    auto port = std::make_unique<Input>(shared, device, std::move(receiver));
    device.opened = port.get();
    device.connected = true;
    return port;
}

// RQ-MID-001, RQ-MID-010
std::variant<std::unique_ptr<OutputPort>, PortFailure> SimulatedPorts::openOutput(const std::string& identifier)
{
    const std::lock_guard lock(shared->mutex);
    if (const auto failure = State::openingFailure(shared->outputs, identifier))
        return *failure;
    auto& device = State::known(shared->outputs, identifier);
    auto port = std::make_unique<Output>(shared, device);
    device.opened = port.get();
    device.connected = true;
    return port;
}

// RQ-MID-010: the previous listener is destroyed after the lock is released, since it may hold a port
void SimulatedPorts::onListChange(std::function<void()> listener)
{
    const std::lock_guard lock(shared->mutex);
    shared->listener.swap(listener);
}

// RQ-MID-010, RQ-MID-012
void SimulatedPorts::addInput(const PortInfo& port)
{
    shared->add(shared->inputs, port);
}

// RQ-MID-010, RQ-MID-012
void SimulatedPorts::addOutput(const PortInfo& port)
{
    shared->add(shared->outputs, port);
}

// RQ-MID-010, RQ-MID-012
void SimulatedPorts::removeInput(const std::string& identifier)
{
    shared->remove(shared->inputs, identifier);
}

// RQ-MID-010, RQ-MID-012
void SimulatedPorts::removeOutput(const std::string& identifier)
{
    shared->remove(shared->outputs, identifier);
}

// RQ-MID-010, RQ-MID-012
void SimulatedPorts::refuseInput(const std::string& identifier, FailureReason reason)
{
    const std::lock_guard lock(shared->mutex);
    State::known(shared->inputs, identifier).refusal = reason;
}

// RQ-MID-010, RQ-MID-012
void SimulatedPorts::refuseOutput(const std::string& identifier, FailureReason reason)
{
    const std::lock_guard lock(shared->mutex);
    State::known(shared->outputs, identifier).refusal = reason;
}

// RQ-MID-001, RQ-MID-012
bool SimulatedPorts::isInputOpen(const std::string& identifier) const
{
    const std::lock_guard lock(shared->mutex);
    return State::known(shared->inputs, identifier).opened != nullptr;
}

// RQ-MID-001, RQ-MID-012
bool SimulatedPorts::isOutputOpen(const std::string& identifier) const
{
    const std::lock_guard lock(shared->mutex);
    return State::known(shared->outputs, identifier).opened != nullptr;
}

// RQ-MID-012
bool SimulatedPorts::receive(const std::string& identifier, std::span<const std::uint8_t> message)
{
    std::unique_lock lock(shared->mutex);
    const auto& device = State::known(shared->inputs, identifier);
    if (!device.connected)
        return false;
    device.opened->deliver(lock, message);
    return true;
}

// RQ-MID-012
std::vector<Bytes> SimulatedPorts::sent(const std::string& identifier) const
{
    const std::lock_guard lock(shared->mutex);
    return State::known(shared->outputs, identifier).sent;
}

// RQ-MID-012
bool SimulatedPorts::waitUntilSent(const std::string& identifier, std::size_t count, std::chrono::milliseconds limit) const
{
    std::unique_lock lock(shared->mutex);
    const auto& device = State::known(shared->outputs, identifier);
    return shared->changed.wait_for(lock, limit, [&] { return device.sent.size() >= count; });
}

// RQ-MID-011, RQ-MID-012
void SimulatedPorts::blockSending(const std::string& identifier)
{
    const std::lock_guard lock(shared->mutex);
    State::known(shared->outputs, identifier).blocking = true;
}

// RQ-MID-011, RQ-MID-012
void SimulatedPorts::releaseSending(const std::string& identifier)
{
    const std::lock_guard lock(shared->mutex);
    auto& device = State::known(shared->outputs, identifier);
    device.blocking = false;
    device.release();
    shared->changed.notify_all();
}

// RQ-MID-011, RQ-MID-012
bool SimulatedPorts::waitUntilSendBlocked(const std::string& identifier, std::chrono::milliseconds limit) const
{
    std::unique_lock lock(shared->mutex);
    const auto& device = State::known(shared->outputs, identifier);
    return shared->changed.wait_for(lock, limit, [&] { return device.sendIsBlocked; });
}

// RQ-MID-010, RQ-MID-012
void SimulatedPorts::failSending(const std::string& identifier)
{
    const std::lock_guard lock(shared->mutex);
    State::known(shared->outputs, identifier).failing = true;
}

} // namespace superjx::midi
