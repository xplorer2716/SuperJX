// SPDX-License-Identifier: AGPL-3.0-or-later
#include "jx10/ParameterSet.hpp"
#include "jx10/SysEx.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace superjx::jx10;

namespace
{

const std::filesystem::path patchFolder{SUPERJX_PATCH_FOLDER};
const std::filesystem::path hardwareFolder{SUPERJX_HARDWARE_FOLDER};

/// Whole content of a file (RQ-SYX-010).
Bytes contentOf(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(stream), {});
}

/// The one file of the folder with this name; the test stops if it is missing (RQ-SYX-003).
Bytes patchFile(const std::string& name)
{
    for (const auto& entry : std::filesystem::recursive_directory_iterator(patchFolder))
        if (entry.path().filename() == name)
            return contentOf(entry.path());
    throw std::logic_error("missing file " + name);
}

/// SysEx messages that a report of the hardware check received from the JX-10 (RQ-SYX-004, RQ-SYX-005).
std::vector<Bytes> receivedMessages(const std::filesystem::path& report)
{
    std::vector<Bytes> messages;
    std::ifstream stream(report);
    for (std::string line; std::getline(stream, line);)
    {
        const std::string mark = "received  ";
        const auto place = line.find(mark + "F0 ");
        if (place == std::string::npos)
            continue;
        std::istringstream words(line.substr(place + mark.size()));
        Bytes message;
        for (std::string word; message.empty() || message.back() != 0xF7;)
        {
            REQUIRE(words >> word);
            message.push_back(static_cast<std::uint8_t>(std::stoi(word, nullptr, 16)));
        }
        messages.push_back(std::move(message));
    }
    return messages;
}

/// Message that the bytes must hold; the test stops if they are refused (RQ-SYX-003, RQ-SYX-006).
template <typename Kind>
Kind decoded(const Bytes& bytes)
{
    const auto result = decode(bytes);
    REQUIRE(std::holds_alternative<Message>(result));
    REQUIRE(std::holds_alternative<Kind>(std::get<Message>(result)));
    return std::get<Kind>(std::get<Message>(result));
}

/// Reason of a refusal, or nothing (RQ-SYX-008).
std::optional<Refusal> refusalOf(const Bytes& bytes)
{
    const auto result = decode(bytes);
    return std::holds_alternative<Refusal>(result) ? std::optional(std::get<Refusal>(result)) : std::nullopt;
}

/// APR message whose data bytes are 0, 1, 2... (RQ-SYX-003, RQ-SYX-004).
Bytes countingMessage(std::uint8_t level, std::size_t dataSize)
{
    Bytes bytes{0xF0, 0x41, 0x35, 0x00, 0x24, level, 0x01};
    for (std::size_t i = 0; i < dataSize; ++i)
        bytes.push_back(static_cast<std::uint8_t>(i));
    bytes.push_back(0xF7);
    return bytes;
}

} // namespace

SCENARIO("A whole Tone is converted in both directions", "[RQ-SYX-003][RQ-SYX-007]")
{
    GIVEN("DemoTone.syx")
    {
        const auto bytes = patchFile("DemoTone.syx");
        THEN("the 67 bytes come back")
        {
            REQUIRE(bytes.size() == 67);
            const auto message = decoded<SoundMessage>(bytes);
            CHECK(message.address.level == Level::tone);
            CHECK(message.data.size() == 59);
            CHECK(encode(message) == bytes);
        }
    }
    GIVEN("a Tone whose undescribed byte 17H is 55H")
    {
        auto bytes = countingMessage(0x20, 59);
        bytes.at(7 + 0x17) = 0x55;
        THEN("the byte is kept")
        {
            const auto message = decoded<SoundMessage>(bytes);
            CHECK(message.valueOf(0x17) == 0x55);
            CHECK(message.valueOf(0x22) == 0x22);
            CHECK(encode(message) == bytes);
        }
    }
}

SCENARIO("The real Tones made of saws are read as saws", "[RQ-PRM-002]")
{
    GIVEN("the first message of a JX-8P file named after its saws, whose format the codec refuses")
    {
        constexpr std::size_t headerSize = 7;
        const auto* const name = GENERATE("SAWTONE.SYX", "SAWBASS.SYX", "SAWBASS2.SYX", "OBSAWS.SYX");
        INFO(name);
        const auto bytes = patchFile(name);
        THEN("both DCOs are Saw")
        {
            for (const auto* identifier : {"tone.dco1.waveform", "tone.dco2.waveform"})
            {
                const auto* const waveform = ParameterSet::vecoven3().find(identifier);
                REQUIRE(waveform != nullptr);
                const auto value = bytes.at(headerSize + static_cast<std::size_t>(waveform->sysexNumber));
                CHECK(waveform->displayText(value) == "Saw");
            }
        }
    }
}

SCENARIO("A whole Patch is converted in both directions", "[RQ-SYX-004][RQ-SYX-007]")
{
    GIVEN("a Patch message of 53 data bytes, as the JX-10 sends it")
    {
        const auto bytes = countingMessage(0x30, 53);
        const auto message = decoded<SoundMessage>(bytes);
        THEN("00H to 34H are known")
        {
            for (int number = 0; number <= 0x34; ++number)
                CHECK(message.valueOf(number) == number);
            CHECK_FALSE(message.valueOf(0x35).has_value());
            CHECK(encode(message) == bytes);
        }
    }
    GIVEN("a Patch message of 51 data bytes, as the documents describe it")
    {
        const auto bytes = countingMessage(0x30, 51);
        const auto message = decoded<SoundMessage>(bytes);
        THEN("00H to 32H are known, 33H and 34H are not")
        {
            for (int number = 0; number <= 0x32; ++number)
                CHECK(message.valueOf(number) == number);
            CHECK_FALSE(message.valueOf(0x33).has_value());
            CHECK_FALSE(message.valueOf(0x34).has_value());
            CHECK_FALSE(message.valueOf(-1).has_value());
            CHECK(encode(message) == bytes);
        }
    }
}

SCENARIO("Whole sounds of another size are refused", "[RQ-SYX-003][RQ-SYX-004][RQ-SYX-008]")
{
    GIVEN("one byte missing or too many")
    {
        THEN("the reason is the length")
        {
            CHECK(refusalOf(countingMessage(0x20, 58)) == Refusal::length);
            CHECK(refusalOf(countingMessage(0x20, 60)) == Refusal::length);
            for (const std::size_t size : {50, 52, 54, 59})
                CHECK(refusalOf(countingMessage(0x30, size)) == Refusal::length);
            CHECK(refusalOf(countingMessage(0x20, 53)) == Refusal::length);
        }
        THEN("nothing is encoded")
        {
            CHECK_THROWS_AS(encode(SoundMessage{{}, Bytes(58)}), std::out_of_range);
            CHECK_THROWS_AS(encode(SoundMessage{{0, Level::patch, Group::upper}, Bytes(52)}), std::out_of_range);
        }
    }
}

SCENARIO("A Tone of a bulk dump is read", "[RQ-SYX-006]")
{
    GIVEN("a bulk message made from the bytes of DemoTone.syx")
    {
        const auto tone = decoded<SoundMessage>(patchFile("DemoTone.syx"));
        Bytes bytes{0xF0, 0x41, 0x37, 0x00, 0x24, 0x20, 0x02, 0x00, 0x31};
        bytes.insert(bytes.end(), tone.data.begin(), tone.data.end());
        bytes.push_back(0xF7);
        THEN("the memory, the number and the same Tone are given")
        {
            const auto message = decoded<BulkToneMessage>(bytes);
            CHECK(message.channel == 0);
            CHECK(message.memory == Memory::cartridge);
            CHECK(message.number == 0x31);
            CHECK(message.data == tone.data);
            CHECK(encode(message) == bytes);
        }
        THEN("a missing byte is refused")
        {
            bytes.erase(bytes.end() - 2);
            CHECK(refusalOf(bytes) == Refusal::length);
        }
    }
    GIVEN("a Patch of a bulk dump")
    {
        THEN("it is refused, since its content is not documented")
        {
            Bytes bytes{0xF0, 0x41, 0x37, 0x00, 0x24, 0x30, 0x01, 0x00, 0x00};
            bytes.insert(bytes.end(), 96, 0x00);
            bytes.push_back(0xF7);
            CHECK(refusalOf(bytes) == Refusal::format);
        }
    }
}

SCENARIO("The supplied files are given back or refused", "[RQ-SYX-010][RQ-SYX-009]")
{
    GIVEN("every SysEx file of the source documents")
    {
        constexpr std::size_t formatPlace = 4;
        constexpr std::uint8_t jx10 = 0x24;
        int fileCount = 0;
        int identicalCount = 0;
        int refusedCount = 0;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(patchFolder))
        {
            auto extension = entry.path().extension().string();
            std::ranges::transform(extension, extension.begin(), [](unsigned char letter) { return static_cast<char>(std::tolower(letter)); });
            if (extension != ".syx")
                continue;
            ++fileCount;
            INFO(entry.path().string());
            const auto content = contentOf(entry.path());
            const auto messages = splitMessages(content);
            REQUIRE_FALSE(messages.empty());
            if (messages.front().at(formatPlace) == jx10)
            {
                Bytes result;
                for (const auto& message : messages)
                {
                    const auto encoded = encode(std::get<Message>(decode(message)));
                    result.insert(result.end(), encoded.begin(), encoded.end());
                }
                CHECK(result == content);
                ++identicalCount;
            }
            else
            {
                for (const auto& message : messages)
                    CHECK(refusalOf(message) == Refusal::format);
                ++refusedCount;
            }
        }
        THEN("the 4 JX-10 files are identical and the 109 others are refused for their format")
        {
            CHECK(fileCount == 113);
            CHECK(identicalCount == 4);
            CHECK(refusedCount == 109);
        }
    }
}

SCENARIO("The messages of a real JX-10 are given back", "[RQ-SYX-001][RQ-SYX-003][RQ-SYX-004][RQ-SYX-005]")
{
    GIVEN("every SysEx message received in the reports of the hardware check")
    {
        std::map<std::size_t, int> countOfKind; // Place of the kind of message in Message
        for (const auto& entry : std::filesystem::directory_iterator(hardwareFolder))
        {
            if (entry.path().extension() != ".txt")
                continue;
            INFO(entry.path().string());
            for (const auto& bytes : receivedMessages(entry.path()))
            {
                const auto result = decode(bytes);
                REQUIRE(std::holds_alternative<Message>(result));
                const auto& message = std::get<Message>(result);
                CHECK(encode(message) == bytes);
                ++countOfKind[message.index()];
            }
        }
        THEN("each one is accepted and encoded with the same bytes")
        {
            CHECK(countOfKind == std::map<std::size_t, int>{{0, 883}, {1, 36}, {2, 36}}); // IPR, PGR, APR
        }
    }
}
