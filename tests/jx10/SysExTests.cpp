// SPDX-License-Identifier: AGPL-3.0-or-later
#include "jx10/SysEx.hpp"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

using namespace superjx::jx10;

namespace
{

constexpr Address toneA{0, Level::tone, Group::upper};
constexpr Address toneB{0, Level::tone, Group::lower};
constexpr Address patch{0, Level::patch, Group::upper};
constexpr int cutoff = 0x22;

/// Message that a text must hold; the test stops if it is refused (RQ-SYX-002, RQ-SYX-005).
template <typename Kind>
Kind decoded(const Bytes& bytes)
{
    const auto result = decode(bytes);
    REQUIRE(std::holds_alternative<Message>(result));
    REQUIRE(std::holds_alternative<Kind>(std::get<Message>(result)));
    return std::get<Kind>(std::get<Message>(result));
}

/// Tells whether a message is refused for this reason (RQ-SYX-008).
bool isRefused(const Bytes& bytes, Refusal reason)
{
    const auto result = decode(bytes);
    return std::holds_alternative<Refusal>(result) && std::get<Refusal>(result) == reason;
}

} // namespace

SCENARIO("A parameter value becomes an IPR message", "[RQ-SYX-001]")
{
    GIVEN("LPF Cutoff at 64")
    {
        THEN("the message holds the group of its Tone")
        {
            CHECK(encode(ParameterMessage{toneA, {{cutoff, 64}}}) == Bytes{0xF0, 0x41, 0x36, 0x00, 0x24, 0x20, 0x01, 0x22, 0x40, 0xF7});
            CHECK(encode(ParameterMessage{toneB, {{cutoff, 64}}}) == Bytes{0xF0, 0x41, 0x36, 0x00, 0x24, 0x20, 0x02, 0x22, 0x40, 0xF7});
        }
    }
    GIVEN("a Patch parameter on the control channel 16")
    {
        THEN("the level is 30 and the channel 0F")
        {
            CHECK(encode(ParameterMessage{{15, Level::patch, Group::upper}, {{0x12, 127}}})
                  == Bytes{0xF0, 0x41, 0x36, 0x0F, 0x24, 0x30, 0x01, 0x12, 0x7F, 0xF7});
        }
    }
    GIVEN("numbers that no message can hold")
    {
        THEN("nothing is encoded")
        {
            CHECK_THROWS_AS(encode(ParameterMessage{toneA, {{cutoff, 128}}}), std::out_of_range);
            CHECK_THROWS_AS(encode(ParameterMessage{toneA, {{cutoff, -1}}}), std::out_of_range);
            CHECK_THROWS_AS(encode(ParameterMessage{{16, Level::tone, Group::upper}, {{cutoff, 0}}}), std::out_of_range);
        }
    }
}

SCENARIO("An IPR message gives its changes in order", "[RQ-SYX-002]")
{
    GIVEN("a message with two pairs, one with an undescribed number")
    {
        const Bytes bytes{0xF0, 0x41, 0x36, 0x02, 0x24, 0x20, 0x02, 0x17, 0x05, 0x22, 0x40, 0xF7};
        THEN("both changes are given")
        {
            const ParameterMessage expected{{2, Level::tone, Group::lower}, {{0x17, 5}, {cutoff, 64}}};
            CHECK(decoded<ParameterMessage>(bytes) == expected);
            CHECK(encode(expected) == bytes);
        }
    }
}

SCENARIO("A program number is converted in both directions", "[RQ-SYX-005]")
{
    GIVEN("the Tone number 12 for Tone B")
    {
        const ProgramMessage twelve{toneB, 12};
        THEN("it is sent with 10 bytes, as the JX-10 does")
        {
            CHECK(encode(twelve) == Bytes{0xF0, 0x41, 0x34, 0x00, 0x24, 0x20, 0x02, 0x0C, 0x00, 0xF7});
        }
        THEN("it is read with 10 or 11 bytes, whatever the last data byte")
        {
            CHECK(decoded<ProgramMessage>({0xF0, 0x41, 0x34, 0x00, 0x24, 0x20, 0x02, 0x00, 0x0C, 0x00, 0xF7}) == twelve);
            CHECK(decoded<ProgramMessage>({0xF0, 0x41, 0x34, 0x00, 0x24, 0x20, 0x02, 0x00, 0x0C, 0x02, 0xF7}) == twelve);
            CHECK(decoded<ProgramMessage>({0xF0, 0x41, 0x34, 0x00, 0x24, 0x20, 0x02, 0x0C, 0x00, 0xF7}) == twelve);
        }
    }
    GIVEN("a Patch number")
    {
        THEN("its level is 30")
        {
            CHECK(encode(ProgramMessage{patch, 63}) == Bytes{0xF0, 0x41, 0x34, 0x00, 0x24, 0x30, 0x01, 0x3F, 0x00, 0xF7});
        }
    }
    GIVEN("a Tone number above 99")
    {
        THEN("it is refused in both directions")
        {
            CHECK(isRefused({0xF0, 0x41, 0x34, 0x00, 0x24, 0x20, 0x02, 0x00, 0x64, 0x00, 0xF7}, Refusal::value));
            CHECK_THROWS_AS(encode(ProgramMessage{toneB, 100}), std::out_of_range);
        }
    }
}

SCENARIO("An unsupported message is refused with its first reason", "[RQ-SYX-008]")
{
    GIVEN("messages from elsewhere")
    {
        THEN("the reason is the format, even if they are also too short")
        {
            CHECK(isRefused({0xF0, 0x42, 0x36, 0x00, 0x24, 0x20, 0x01, 0x22, 0x40, 0xF7}, Refusal::format));
            CHECK(isRefused({0xF0, 0x41, 0x36, 0x00, 0x21, 0x20, 0x01, 0x22, 0xF7}, Refusal::format));
            CHECK(isRefused({0xF0, 0x41, 0x40, 0x00, 0x24, 0x20, 0x01, 0x22, 0x40, 0xF7}, Refusal::format));
            CHECK(isRefused({0xF0, 0x41, 0x36, 0x00, 0x24, 0x40, 0x01, 0x22, 0x40, 0xF7}, Refusal::format));
            CHECK(isRefused({0xF0, 0x41, 0x36, 0x00, 0x24, 0x20, 0x03, 0x22, 0x40, 0xF7}, Refusal::format));
            CHECK(isRefused({0xF0, 0x41, 0x36, 0x00, 0x24, 0x30, 0x02, 0x22, 0x40, 0xF7}, Refusal::format));
            CHECK(isRefused({}, Refusal::format));
            CHECK(isRefused({0x90, 0x40, 0x7F}, Refusal::format));
        }
    }
    GIVEN("messages that are cut")
    {
        THEN("the reason is the length")
        {
            CHECK(isRefused({0xF0, 0x41, 0x36, 0x00, 0x24}, Refusal::length));
            CHECK(isRefused({0xF0, 0x41, 0x36, 0x00, 0x24, 0x20, 0x01, 0xF7}, Refusal::length));
            CHECK(isRefused({0xF0, 0x41, 0x36, 0x00, 0x24, 0x20, 0x01, 0x22, 0xF7}, Refusal::length));
            CHECK(isRefused({0xF0, 0x41, 0x36, 0x00, 0x24, 0x20, 0x01, 0x22, 0x40}, Refusal::length));
            CHECK(isRefused({0xF0, 0x41, 0x34, 0x00, 0x24, 0x20, 0x02, 0x0C, 0xF7}, Refusal::length));
        }
    }
    GIVEN("a message with a byte above 7F, or a channel above 16")
    {
        THEN("the reason is the value")
        {
            CHECK(isRefused({0xF0, 0x41, 0x36, 0x00, 0x24, 0x20, 0x01, 0x22, 0xFF, 0xF7}, Refusal::value));
            CHECK(isRefused({0xF0, 0x41, 0x36, 0x10, 0x24, 0x20, 0x01, 0x22, 0x40, 0xF7}, Refusal::value));
        }
    }
}

SCENARIO("A stream gives its complete messages", "[RQ-SYX-009]")
{
    const Bytes first{0xF0, 0x41, 0x01, 0xF7};
    const Bytes second{0xF0, 0x42, 0xF7};
    GIVEN("two messages with bytes around them")
    {
        THEN("both are given")
        {
            CHECK(splitMessages(Bytes{0x90, 0xF0, 0x41, 0x01, 0xF7, 0xF7, 0x33, 0xF0, 0x42, 0xF7, 0x00})
                  == std::vector<Bytes>{first, second});
        }
    }
    GIVEN("messages without an end")
    {
        THEN("they are left out")
        {
            CHECK(splitMessages(Bytes{0xF0, 0x10, 0xF0, 0x42, 0xF7, 0xF0, 0x41}) == std::vector<Bytes>{second});
            CHECK(splitMessages(Bytes{}).empty());
        }
    }
}
