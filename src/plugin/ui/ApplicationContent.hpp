// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/Processor.hpp"
#include "plugin/ui/ControlLookAndFeel.hpp"
#include "plugin/ui/MainMenu.hpp"

#include <functional>
#include <memory>

namespace superjx::plugin::ui
{

/// Content of the window of the standalone program: the menu bar above the editor of one processor. Its size follows that of
/// the editor, and the editor follows its size. On macOS, the menus are in the bar of the system.
class ApplicationContent final : public juce::Component, private WindowSize
{
public:
    /// Room that the screen leaves to this content.
    using Room = std::function<juce::Rectangle<int>()>;

    /// The processor must live longer.
    ApplicationContent(Processor& owner, Room availableRoom);
    ~ApplicationContent() override;

    [[nodiscard]] juce::AudioProcessorEditor& editor() noexcept;
    [[nodiscard]] MainMenu& menu() noexcept;

    /// The bar in the window; null where the system shows the menus.
    [[nodiscard]] juce::MenuBarComponent* menuBar() noexcept;

    /// Height of the bar in the window.
    [[nodiscard]] int barHeight() const noexcept;

    void resized() override;
    void childBoundsChanged(juce::Component* child) override;

private:
    bool hasSize(int percent) const override;
    bool fits(int percent) const override;
    void chooseSize(int percent) override;

    Processor& processor;
    const Room room;
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    MainMenu mainMenu;
    std::unique_ptr<juce::MenuBarComponent> bar;
    std::unique_ptr<juce::AudioProcessorEditor> window;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ApplicationContent)
};

} // namespace superjx::plugin::ui
