// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi_juce/JucePorts.hpp"

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_devices/juce_audio_devices.h>

#include <set>
#include <span>
#include <string>
#include <variant>
#include <vector>

// No test opens a device, even if this machine has some (RQ-MID-012): only unknown identifiers are opened.

using superjx::midi::FailureReason;
using superjx::midi::PortFailure;
using superjx::midi::PortInfo;
using superjx::midi_juce::JucePorts;

namespace
{

const std::string noDevice = "SuperJX test: no device has this identifier";

/// Ports as JUCE gives them (RQ-MID-001).
std::vector<PortInfo> asGiven(const juce::Array<juce::MidiDeviceInfo>& devices)
{
    std::vector<PortInfo> ports;
    for (const auto& device : devices)
        ports.push_back({device.identifier.toStdString(), device.name.toStdString()});
    return ports;
}

/// Tells whether each port can be told from the others by its identifier (RQ-MID-001).
bool haveOwnIdentifiers(const std::vector<PortInfo>& ports)
{
    std::set<std::string> identifiers;
    for (const auto& port : ports)
        if (port.identifier.empty() || !identifiers.insert(port.identifier).second)
            return false;
    return true;
}

} // namespace

SCENARIO("An identifier that no device has cannot be opened", "[RQ-MID-001][RQ-MID-010][DEC-MID-002]")
{
    GIVEN("the ports of the system")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        JucePorts ports;
        const PortFailure expected{{noDevice, {}}, FailureReason::notFound};

        WHEN("an input is opened with an unknown identifier")
        {
            const auto result = ports.openInput(noDevice, [](std::span<const std::uint8_t>) {});

            THEN("a failure is given and no port")
            {
                REQUIRE(std::holds_alternative<PortFailure>(result));
                CHECK(std::get<PortFailure>(result) == expected);
            }
        }

        WHEN("an output is opened with an unknown identifier")
        {
            const auto result = ports.openOutput(noDevice);

            THEN("a failure is given and no port")
            {
                REQUIRE(std::holds_alternative<PortFailure>(result));
                CHECK(std::get<PortFailure>(result) == expected);
            }
        }
    }
}

SCENARIO("The system ports are listed, with or without a device", "[RQ-MID-001][RQ-MID-012][DEC-MID-002]")
{
    GIVEN("a machine that may have no MIDI device")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        const JucePorts ports;

        THEN("each list holds the ports of its direction in the order of JUCE, with one identifier for each")
        {
            const auto inputs = ports.inputs();
            const auto outputs = ports.outputs();
            CHECK(inputs == asGiven(juce::MidiInput::getAvailableDevices()));
            CHECK(outputs == asGiven(juce::MidiOutput::getAvailableDevices()));
            CHECK(haveOwnIdentifiers(inputs));
            CHECK(haveOwnIdentifiers(outputs));
        }
    }
}

SCENARIO("The ports leave the system alone until they are used", "[RQ-MID-010][DEC-MID-002]")
{
    // CTest gives each scenario its own process: after another one, JUCE could list from its memory without a new start
    GIVEN("a process that has not used the MIDI devices")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        REQUIRE(juce::ump::Endpoints::getInstanceWithoutCreating() == nullptr);

        WHEN("the ports are created then destroyed")
        {
            {
                const JucePorts ports;
            }

            THEN("the MIDI part of JUCE, without which nothing can be listed nor opened, was not started")
            {
                CHECK(juce::ump::Endpoints::getInstanceWithoutCreating() == nullptr);
            }
        }

        WHEN("an empty listener is set, then the ports are destroyed")
        {
            {
                JucePorts ports;
                ports.onListChange({});
            }

            THEN("the MIDI part of JUCE was not started either")
            {
                CHECK(juce::ump::Endpoints::getInstanceWithoutCreating() == nullptr);
            }
        }

        WHEN("a listener is set, replaced, removed, then set again and left at the destruction")
        {
            int calls = 0;
            {
                JucePorts ports;
                ports.onListChange([&] { ++calls; });
                ports.onListChange([&] { ++calls; });
                ports.onListChange({});
                ports.onListChange([&] { ++calls; });
            }

            THEN("none of these steps calls it")
            {
                CHECK(calls == 0);
            }
        }
    }
}
