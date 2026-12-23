// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi/Ports.hpp"
#include "midi_juce/Messages.hpp"

#include <catch2/catch_test_macros.hpp>

using superjx::midi::Bytes;
using superjx::midi_juce::bytesOf;
using superjx::midi_juce::toJuceMessage;

namespace
{

/// Bytes after a conversion to a JUCE message and back; empty if the conversion is refused (RQ-MID-010).
Bytes thereAndBack(const Bytes& bytes)
{
    const auto message = toJuceMessage(bytes);
    if (!message)
        return {};
    const auto back = bytesOf(*message);
    return {back.begin(), back.end()};
}

} // namespace

SCENARIO("A message is the same after a conversion to JUCE and back", "[RQ-MID-010][DEC-MID-002]")
{
    GIVEN("a complete SysEx message, a short one and a long one")
    {
        const Bytes change{0xF0, 0x41, 0x36, 0x00, 0x24, 0x20, 0x01, 0x16, 0x40, 0xF7};
        Bytes whole(1000, 0x55);
        whole.front() = 0xF0;
        whole.back() = 0xF7;

        THEN("each one keeps its first byte, its data and its last byte")
        {
            CHECK(thereAndBack(change) == change);
            CHECK(thereAndBack({0xF0, 0xF7}) == Bytes{0xF0, 0xF7});
            CHECK(thereAndBack(whole) == whole);
        }
    }

    GIVEN("a controller, a program change and a real time message")
    {
        THEN("the three of them are identical")
        {
            CHECK(thereAndBack({0xBF, 0x63, 0x01}) == Bytes{0xBF, 0x63, 0x01});
            CHECK(thereAndBack({0xC0, 0x7F}) == Bytes{0xC0, 0x7F});
            CHECK(thereAndBack({0xF8}) == Bytes{0xF8});
        }
    }
}

SCENARIO("Bytes that are not one complete message are refused", "[RQ-MID-010][DEC-MID-002]")
{
    GIVEN("nothing, or data without a status byte")
    {
        THEN("no JUCE message is made")
        {
            CHECK_FALSE(toJuceMessage({}).has_value());
            CHECK_FALSE(toJuceMessage(Bytes{0x40}).has_value());
            CHECK_FALSE(toJuceMessage(Bytes{0x16, 0x40, 0xF7}).has_value());
        }
    }

    GIVEN("a SysEx message without its end, with a status byte inside, or its end alone")
    {
        THEN("no JUCE message is made")
        {
            CHECK_FALSE(toJuceMessage(Bytes{0xF0}).has_value());
            CHECK_FALSE(toJuceMessage(Bytes{0xF0, 0x41, 0x36}).has_value());
            CHECK_FALSE(toJuceMessage(Bytes{0xF0, 0x41, 0xF8, 0x36, 0xF7}).has_value());
            CHECK_FALSE(toJuceMessage(Bytes{0xF0, 0x41, 0xF7, 0xF0, 0x41, 0xF7}).has_value());
            CHECK_FALSE(toJuceMessage(Bytes{0xF7}).has_value());
        }
    }

    GIVEN("a controller that is too short, too long or followed by another one")
    {
        THEN("no JUCE message is made")
        {
            CHECK_FALSE(toJuceMessage(Bytes{0xB0, 0x07}).has_value());
            CHECK_FALSE(toJuceMessage(Bytes{0xB0, 0x07, 0x40, 0x41}).has_value());
            CHECK_FALSE(toJuceMessage(Bytes{0xB0, 0x07, 0x90}).has_value());
            CHECK_FALSE(toJuceMessage(Bytes{0xB0, 0x07, 0x40, 0xB0, 0x07, 0x41}).has_value());
        }
    }
}
