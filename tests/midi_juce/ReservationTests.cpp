// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi_juce/Reservation.hpp"

#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <string>
#include <thread>
#include <variant>
#include <vector>

using superjx::midi::FailureReason;
using superjx::midi::PortFailure;
using superjx::midi::PortInfo;
using superjx::midi_juce::findPort;
using superjx::midi_juce::Reservation;
using superjx::midi_juce::ReservedOutput;
using superjx::midi_juce::reserveOutput;

namespace
{
const PortInfo synth{"id-1", "JX-10"};
const PortInfo sameName{"id-2", "JX-10"};
const std::vector<PortInfo> ports{synth, sameName};
const std::string unknown = "id-3";
} // namespace

SCENARIO("An output has one user at a time in the process", "[RQ-MID-010][DEC-MID-002]")
{
    GIVEN("an output already reserved")
    {
        auto first = Reservation::take(synth.identifier);
        REQUIRE(first != nullptr);

        WHEN("it is reserved again")
        {
            THEN("the answer is that it is already used, with its name")
            {
                CHECK(Reservation::take(synth.identifier) == nullptr);
                CHECK(std::get<PortFailure>(reserveOutput(ports, synth.identifier))
                      == PortFailure{synth, FailureReason::alreadyUsed});
            }
        }

        WHEN("its device leaves the list then comes back")
        {
            const auto whileAbsent = reserveOutput({sameName}, synth.identifier);
            const auto afterReturn = reserveOutput(ports, synth.identifier);

            THEN("it is not found, then still used by the port that was not destroyed")
            {
                CHECK(std::get<PortFailure>(whileAbsent) == PortFailure{{synth.identifier, {}}, FailureReason::notFound});
                CHECK(std::get<PortFailure>(afterReturn) == PortFailure{synth, FailureReason::alreadyUsed});
            }
        }

        WHEN("another output with the same name is reserved")
        {
            THEN("it is given")
            {
                CHECK(std::get<ReservedOutput>(reserveOutput(ports, sameName.identifier)).info == sameName);
            }
        }

        WHEN("it is released")
        {
            first.reset();

            THEN("it can be reserved, and is released with its reservation")
            {
                CHECK(std::get<ReservedOutput>(reserveOutput(ports, synth.identifier)).info == synth);
                CHECK(Reservation::take(synth.identifier) != nullptr);
            }
        }
    }

    GIVEN("many threads that ask for the same output")
    {
        constexpr int threadCount = 8;
        std::atomic<int> given{0};
        std::vector<std::unique_ptr<Reservation>> reservations(threadCount);
        {
            std::vector<std::thread> threads;
            for (auto& reservation : reservations)
                threads.emplace_back([&] {
                    reservation = Reservation::take(synth.identifier);
                    if (reservation != nullptr)
                        ++given;
                });
            for (auto& thread : threads)
                thread.join();
        }

        THEN("only one of them receives it")
        {
            CHECK(given == 1);
        }
    }
}

SCENARIO("A port that is not in the list is not found", "[RQ-MID-001][RQ-MID-010]")
{
    GIVEN("a list of ports, or an empty one")
    {
        THEN("an identifier of the list gives its port, another one a failure without name")
        {
            CHECK(std::get<PortInfo>(findPort(ports, sameName.identifier)) == sameName);
            const PortFailure notFound{{unknown, {}}, FailureReason::notFound};
            CHECK(std::get<PortFailure>(findPort(ports, unknown)) == notFound);
            CHECK(std::get<PortFailure>(findPort({}, unknown)) == notFound);
            CHECK(std::get<PortFailure>(reserveOutput(ports, unknown)) == notFound);
        }

        THEN("an output that was not found is not reserved")
        {
            const auto result = reserveOutput(ports, unknown);
            CHECK(Reservation::take(unknown) != nullptr);
        }
    }
}
