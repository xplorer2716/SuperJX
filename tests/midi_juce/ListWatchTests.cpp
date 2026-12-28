// SPDX-License-Identifier: AGPL-3.0-or-later
#include "midi_juce/ListWatch.hpp"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <string>
#include <vector>

using superjx::midi::PortInfo;
using superjx::midi_juce::ListWatch;
using Direction = superjx::midi_juce::ListWatch::Direction;

namespace
{

const PortInfo synth{"id-1", "JX-10"};
const PortInfo other{"id-2", "Other"};
using Steps = std::vector<std::string>;

} // namespace

SCENARIO("A port whose device leaves the list is lost for good", "[RQ-MID-010][DEC-MID-002]")
{
    GIVEN("inputs and outputs that are followed, with the same identifiers in both directions")
    {
        ListWatch watch;
        Steps lost;
        const auto synthInput = watch.follow(Direction::input, synth.identifier, [&] { lost.push_back("synth input"); });
        const auto otherInput = watch.follow(Direction::input, other.identifier, [&] { lost.push_back("other input"); });
        auto synthOutput = watch.follow(Direction::output, synth.identifier, [&] { lost.push_back("synth output"); });
        const auto otherOutput = watch.follow(Direction::output, other.identifier, [&] { lost.push_back("other output"); });

        WHEN("the lists change and still hold them all")
        {
            watch.listChanged({other, synth}, {other, synth});

            THEN("none is lost")
            {
                CHECK(lost.empty());
            }
        }

        WHEN("an input leaves the list, comes back and leaves again")
        {
            watch.listChanged({other}, {synth, other});
            const Steps afterDeparture = lost;
            watch.listChanged({synth, other}, {synth, other});
            watch.listChanged({other}, {synth, other});

            THEN("this port only is lost, once, since it does not come back to life with its device")
            {
                CHECK(afterDeparture == Steps{"synth input"});
                CHECK(lost == Steps{"synth input"});
            }
        }

        WHEN("an output leaves the list, comes back and leaves again")
        {
            watch.listChanged({synth, other}, {other});
            const Steps afterDeparture = lost;
            watch.listChanged({synth, other}, {synth, other});
            watch.listChanged({synth, other}, {other});

            THEN("this port only is lost, once")
            {
                CHECK(afterDeparture == Steps{"synth output"});
                CHECK(lost == Steps{"synth output"});
            }
        }

        WHEN("a port is closed before its device leaves the list")
        {
            synthOutput.reset();
            watch.listChanged({synth, other}, {other});

            THEN("it is not told")
            {
                CHECK(lost.empty());
            }
        }
    }

    GIVEN("two ports on the same input")
    {
        ListWatch watch;
        Steps lost;
        const auto first = watch.follow(Direction::input, synth.identifier, [&] { lost.push_back("first"); });
        const auto second = watch.follow(Direction::input, synth.identifier, [&] { lost.push_back("second"); });

        WHEN("its device leaves the list")
        {
            watch.listChanged({}, {});

            THEN("both are lost")
            {
                CHECK(lost == Steps{"first", "second"});
            }
        }
    }
}

SCENARIO("The listener is called when the list of ports changes", "[RQ-MID-010][DEC-MID-002]")
{
    GIVEN("a listener, an input and an output that are followed")
    {
        auto watch = std::make_unique<ListWatch>();
        Steps steps;
        const auto input = watch->follow(Direction::input, synth.identifier, [&] { steps.push_back("input lost"); });
        const auto output = watch->follow(Direction::output, synth.identifier, [&] { steps.push_back("output lost"); });
        watch->setListener([&] { steps.push_back("listener"); });

        WHEN("the device leaves the lists")
        {
            watch->listChanged({}, {});

            THEN("the listener is called once, after the loss of both ports")
            {
                CHECK(steps == Steps{"input lost", "output lost", "listener"});
            }
        }

        WHEN("the listener is replaced by an empty one")
        {
            watch->setListener({});
            watch->listChanged({}, {});

            THEN("it is not called, and the ports are lost all the same")
            {
                CHECK(steps == Steps{"input lost", "output lost"});
            }
        }

        WHEN("the listener destroys what called it")
        {
            watch->setListener([&, last = std::make_shared<std::string>("end")] {
                watch.reset();
                steps.push_back(*last);
            });
            watch->listChanged({synth}, {synth});

            THEN("it can end its work")
            {
                CHECK(steps == Steps{"end"});
            }
        }
    }
}
