// SPDX-License-Identifier: AGPL-3.0-or-later
#include "WindowBench.hpp"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

namespace superjx::tests
{

using editor::Target;
using plugin::ui::ParameterControl;
using plugin::ui::StepSelector;
using plugin::ui::ValueSlider;

const midi::PortInfo WindowBench::input{"in-1", "JX-10 IN"};
const midi::PortInfo WindowBench::output{"out-1", "JX-10 OUT"};

// RQ-GUI-001, RQ-MID-012: opens both ports, then the window.
WindowBench::WindowBench()
{
    ports.addInput(input);
    ports.addOutput(output);
    relay = std::make_unique<plugin::SessionRelay>(jx10::ParameterSet::vecoven3(), ports);
    relay->choosePort(editor::PortDirection::input, input.identifier);
    relay->choosePort(editor::PortDirection::output, output.identifier);
    window = std::make_unique<plugin::ui::EditorWindow>(processor, *relay);
}

// DEC-DSN-007
plugin::ui::Canvas& WindowBench::canvas() const
{
    return window->content();
}

// RQ-GUI-002, RQ-GUI-007
ParameterControl& WindowBench::control(Target target, const std::string& identifier) const
{
    for (const auto& control : canvas().controls(target))
        if (control->parameter().id == identifier)
            return *control;
    throw std::invalid_argument(identifier);
}

// RQ-TON-001, RQ-PAT-001
std::optional<int> WindowBench::value(Target target, const std::string& identifier) const
{
    return relay->session().value({target, relay->descriptions().find(identifier)->sysexNumber});
}

// RQ-TON-001, RQ-PAT-001
WindowBench::Values WindowBench::values() const
{
    Values found;
    for (const auto target : {Target::toneA, Target::toneB, Target::patch})
        for (const auto& parameter : relay->descriptions().parameters())
            if (parameter.level == editor::levelOf(target))
                found[{target, parameter.id}] = value(target, parameter.id);
    return found;
}

// RQ-MID-007
void WindowBench::receive(const midi::Bytes& message)
{
    REQUIRE(ports.receive(input.identifier, message));
    runPending();
}

// DEC-MID-006
void WindowBench::runPending()
{
    auto* const manager = juce::MessageManager::getInstance();
    manager->stopDispatchLoop();
    manager->runDispatchLoop();
}

// RQ-GUI-016
DrawingCounter& DrawingCounter::on(juce::Component& component)
{
    auto* const counter = new DrawingCounter;
    component.setCachedComponentImage(counter); // it owns it from now on, and asks for a drawing
    counter->requests = 0;
    return *counter;
}

// RQ-GUI-003
int shownBy(const ParameterControl& control)
{
    if (const auto* slider = dynamic_cast<const ValueSlider*>(&control.component()))
        return juce::roundToInt(slider->getValue());
    return dynamic_cast<const StepSelector&>(control.component()).shownStep();
}

// RQ-GUI-003
void moveTo(const ParameterControl& control, int position)
{
    dynamic_cast<ValueSlider&>(control.component()).setValue(position, juce::sendNotificationSync);
}

// RQ-GUI-003
void pressKey(const ParameterControl& control, std::size_t key)
{
    dynamic_cast<StepSelector&>(control.component()).keys()[key]->onClick();
}

} // namespace superjx::tests
