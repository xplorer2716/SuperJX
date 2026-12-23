// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi_juce/JucePorts.hpp"

#include "midi_juce/ListWatch.hpp"
#include "midi_juce/Messages.hpp"
#include "midi_juce/Reservation.hpp"

#include <juce_audio_devices/juce_audio_devices.h>

#include <atomic>
#include <optional>
#include <utility>

namespace superjx::midi_juce
{

namespace
{

/// Ports of one direction, juce::MidiInput or juce::MidiOutput (RQ-MID-001).
template <typename Device>
std::vector<midi::PortInfo> portsOf()
{
    std::vector<midi::PortInfo> ports;
    for (const auto& device : Device::getAvailableDevices())
        ports.push_back({device.identifier.toStdString(), device.name.toStdString()});
    return ports;
}

/// Identifier in the type of JUCE (RQ-MID-001).
juce::String toJuce(const std::string& identifier)
{
    return juce::String::fromUTF8(identifier.c_str());
}

} // namespace

/// Connection to the list of devices, kept by the open ports too, so that they find their loss alone (RQ-MID-010).
struct JucePorts::SystemList
{
    /// RQ-MID-010, DEC-MID-002: not in the constructor, since a host creates plugins only to list them.
    void connect()
    {
        if (!connection)
            connection = juce::MidiDeviceListConnection::make(
                [this] { watch.listChanged(portsOf<juce::MidiInput>(), portsOf<juce::MidiOutput>()); });
    }

    ListWatch watch;
    std::optional<juce::MidiDeviceListConnection> connection;
};

/// Input whose messages go to a receiver (RQ-MID-001, DEC-MID-002).
class JucePorts::Input final : public midi::InputPort, private juce::MidiInputCallback
{
public:
    /// RQ-MID-010: at its loss, the device is closed, because JUCE would give the dead one to the next port that opens it.
    Input(midi::PortInfo chosen, midi::Receiver function, std::shared_ptr<SystemList> system)
        : port(std::move(chosen)),
          receiver(std::move(function)),
          list(std::move(system)),
          following(list->watch.follow(ListWatch::Direction::input, port.identifier, [this] { device.reset(); }))
    {
    }

    /// RQ-MID-001: JUCE waits here for the end of a delivery, so the receiver must still exist.
    ~Input() override
    {
        device.reset();
    }

    /// RQ-MID-001, RQ-MID-010: false if the device refuses.
    bool open()
    {
        device = juce::MidiInput::openDevice(toJuce(port.identifier), this);
        if (device == nullptr)
            return false;
        device->start();
        return true;
    }

    /// RQ-MID-001
    const midi::PortInfo& info() const noexcept override
    {
        return port;
    }

private:
    /// RQ-MID-001: JUCE gives complete messages only, a long SysEx message included; it drops a truncated one.
    void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message) override
    {
        receiver(bytesOf(message));
    }

    midi::PortInfo port;
    midi::Receiver receiver;
    std::unique_ptr<juce::MidiInput> device;
    std::shared_ptr<SystemList> list;
    ListWatch::Following following;
};

/// Output reserved for one session (RQ-MID-010, DEC-MID-002).
class JucePorts::Output final : public midi::OutputPort
{
public:
    /// RQ-MID-010
    Output(ReservedOutput reserved, std::unique_ptr<juce::MidiOutput> opened, std::shared_ptr<SystemList> system)
        : port(std::move(reserved.info)),
          reservation(std::move(reserved.reservation)),
          device(std::move(opened)),
          list(std::move(system)),
          following(list->watch.follow(ListWatch::Direction::output, port.identifier, [this] { present = false; }))
    {
    }

    /// RQ-MID-001
    const midi::PortInfo& info() const noexcept override
    {
        return port;
    }

    /// RQ-MID-010, DEC-MID-002: the presence is read, because JUCE does not report a SysEx failure on Windows. The device
    /// is not closed at its loss, since another thread can be sending.
    bool send(std::span<const std::uint8_t> bytes) override
    {
        if (!present)
            return false;
        const auto message = toJuceMessage(bytes);
        if (!message)
        {
            jassertfalse; // The caller must give one complete message
            return false;
        }
        return device->sendMessageNow(*message);
    }

private:
    midi::PortInfo port;
    std::atomic<bool> present{true};
    // In this order: the device is closed before the reservation ends
    std::unique_ptr<Reservation> reservation;
    std::unique_ptr<juce::MidiOutput> device;
    std::shared_ptr<SystemList> list;
    ListWatch::Following following;
};

// RQ-MID-010, DEC-MID-002: nothing is listed nor opened here.
JucePorts::JucePorts()
    : list(std::make_shared<SystemList>())
{
}

// RQ-MID-010: a port that is still open keeps the list, but must not call the listener any more.
JucePorts::~JucePorts()
{
    list->watch.setListener({});
}

// RQ-MID-001
std::vector<midi::PortInfo> JucePorts::inputs() const
{
    return portsOf<juce::MidiInput>();
}

// RQ-MID-001
std::vector<midi::PortInfo> JucePorts::outputs() const
{
    return portsOf<juce::MidiOutput>();
}

// RQ-MID-001, RQ-MID-010, DEC-MID-002
std::variant<std::unique_ptr<midi::InputPort>, midi::PortFailure> JucePorts::openInput(const std::string& identifier,
                                                                                    midi::Receiver receiver)
{
    const auto found = findPort(inputs(), identifier);
    if (const auto* failure = std::get_if<midi::PortFailure>(&found))
        return *failure;
    const auto& info = std::get<midi::PortInfo>(found);
    auto input = std::make_unique<Input>(info, std::move(receiver), list);
    if (!input->open())
        return midi::PortFailure{info, midi::FailureReason::refused};
    list->connect();
    return input;
}

// RQ-MID-001, RQ-MID-010, DEC-MID-002: reserved before it is opened, so that two sessions never share it.
std::variant<std::unique_ptr<midi::OutputPort>, midi::PortFailure> JucePorts::openOutput(const std::string& identifier)
{
    auto result = reserveOutput(outputs(), identifier);
    if (const auto* failure = std::get_if<midi::PortFailure>(&result))
        return *failure;
    auto& reserved = std::get<ReservedOutput>(result);
    auto device = juce::MidiOutput::openDevice(toJuce(identifier));
    if (device == nullptr)
        return midi::PortFailure{reserved.info, midi::FailureReason::refused};
    list->connect();
    return std::make_unique<Output>(std::move(reserved), std::move(device), list);
}

// RQ-MID-010, DEC-MID-002: the end of the calls must not start the MIDI part of JUCE.
void JucePorts::onListChange(std::function<void()> listener)
{
    if (listener)
        list->connect();
    list->watch.setListener(std::move(listener));
}

} // namespace superjx::midi_juce
