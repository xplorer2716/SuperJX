// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "midi/SimulatedPorts.hpp"
#include "plugin/Processor.hpp"
#include "plugin/SessionRelay.hpp"
#include "plugin/ui/Canvas.hpp"
#include "plugin/ui/EditorWindow.hpp"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace superjx::tests
{

/// Window on a relay with open simulated ports (RQ-GUI-001, RQ-MID-012).
struct WindowBench
{
    using Values = std::map<std::pair<editor::Target, std::string>, std::optional<int>>;

    static const midi::PortInfo input;
    static const midi::PortInfo output;

    const juce::ScopedJuceInitialiser_GUI gui;
    midi::SimulatedPorts ports;
    plugin::Processor processor;
    std::unique_ptr<plugin::SessionRelay> relay;
    std::unique_ptr<plugin::ui::EditorWindow> window;

    WindowBench();

    [[nodiscard]] plugin::ui::Canvas& canvas() const;

    /// Control of a parameter in the part of the window of a target.
    [[nodiscard]] plugin::ui::ParameterControl& control(editor::Target target, const std::string& identifier) const;

    /// Current value of a parameter.
    [[nodiscard]] std::optional<int> value(editor::Target target, const std::string& identifier) const;

    /// Every value of the sound.
    [[nodiscard]] Values values() const;

    /// Gives a message to the input, then lets the message thread apply it; once for each bench.
    void receive(const midi::Bytes& message);

    /// Lets the message thread do all that was asked before; once for each bench (DEC-MID-006).
    static void runPending();
};

/// Counts how many times a component asks to be drawn (RQ-GUI-016).
struct DrawingCounter final : juce::CachedComponentImage
{
    int requests = 0;

    /// Counter of a component, which owns it; nothing is counted yet.
    static DrawingCounter& on(juce::Component& component);

    void paint(juce::Graphics&) override {}
    bool invalidateAll() override
    {
        ++requests;
        return true;
    }
    bool invalidate(const juce::Rectangle<int>&) override { return invalidateAll(); }
    void releaseResources() override {}
};

/// Position that a control shows: that of the slider, or the step whose light is on (RQ-GUI-003).
[[nodiscard]] int shownBy(const plugin::ui::ParameterControl& control);

/// Moves the slider of a parameter as the user does, to a position (RQ-GUI-003).
void moveTo(const plugin::ui::ParameterControl& control, int position);

/// Presses a key of the selector of a parameter (RQ-GUI-003).
void pressKey(const plugin::ui::ParameterControl& control, std::size_t key);

} // namespace superjx::tests
