// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ApplicationContent.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/EditorWindow.hpp"

#include <algorithm>
#include <utility>

namespace superjx::plugin::ui
{

namespace
{

constexpr int percentWhole = 100;

/// Size of the editor for a percentage of the canvas (RQ-DSN-008).
juce::Rectangle<int> editorSize(int percent)
{
    const float scale = static_cast<float>(percent) / percentWhole;
    return {juce::roundToInt(design::canvasWidth * scale), juce::roundToInt(design::canvasHeight * scale)};
}

/// Editor of the processor, with a controller input, which the plugin does not have (RQ-GUI-012, RQ-STA-018).
juce::AudioProcessorEditor* createWindow(Processor& processor)
{
    processor.sessionRelay().offerController();
    return processor.createEditorAndMakeActive();
}

} // namespace

// RQ-STA-016, RQ-GUI-022, DEC-STA-001 to DEC-STA-003, DEC-GUI-009
ApplicationContent::ApplicationContent(Processor& owner, Room availableRoom)
    : processor(owner), room(std::move(availableRoom)), mainMenu(owner.sessionRelay(), *this),
      window(createWindow(owner))
{
    setLookAndFeel(&look.get()); // for the bar and its menus
#if JUCE_MAC
    juce::MenuBarModel::setMacMainMenu(&mainMenu);
#else
    bar = std::make_unique<juce::MenuBarComponent>(&mainMenu);
    addAndMakeVisible(*bar);
#endif
    addAndMakeVisible(*window);
    mainMenu.onAbout = [this]
    {
        if (auto* const editorWindow = dynamic_cast<EditorWindow*>(window.get()))
            editorWindow->showAbout();
    };
    shownWidth = window->getWidth();
    setSize(window->getWidth(), window->getHeight() + barHeight());
}

// RQ-STA-016, DEC-STA-001: the editor goes before the processor.
ApplicationContent::~ApplicationContent()
{
#if JUCE_MAC
    juce::MenuBarModel::setMacMainMenu(nullptr);
#endif
    processor.editorBeingDeleted(window.get());
    window.reset();
    bar.reset();
    setLookAndFeel(nullptr);
}

// DEC-STA-001
juce::AudioProcessorEditor& ApplicationContent::editor() noexcept
{
    return *window;
}

// DEC-STA-002
MainMenu& ApplicationContent::menu() noexcept
{
    return mainMenu;
}

// DEC-STA-003
juce::MenuBarComponent* ApplicationContent::menuBar() noexcept
{
    return bar.get();
}

// RQ-STA-016, DEC-STA-003
int ApplicationContent::barHeight() const noexcept
{
    return bar == nullptr ? 0 : look->getDefaultMenuBarHeight();
}

// RQ-STA-019, RQ-DSN-008: an unknown screen, without any room, sets no limit.
void ApplicationContent::restoreWidth(int width)
{
    constexpr float proportions = design::canvasWidth / design::canvasHeight;
    if (const auto available = room(); !available.isEmpty())
        width = std::min({width, available.getWidth(),
                          static_cast<int>(static_cast<float>(available.getHeight() - barHeight()) * proportions)});
    width = std::clamp(width, juce::roundToInt(design::canvasWidth * design::canvasScaleMinimum),
                       juce::roundToInt(design::canvasWidth * design::canvasScaleMaximum));
    const auto told = std::exchange(widthChanged, {});
    window->setSize(width, juce::roundToInt(static_cast<float>(width) / proportions));
    widthChanged = told;
}

// RQ-STA-019
void ApplicationContent::onWidthChange(std::function<void(int)> function)
{
    widthChanged = std::move(function);
}

// RQ-STA-016, RQ-DSN-008, DEC-STA-003: the bar is outside of the scaled canvas.
void ApplicationContent::resized()
{
    auto area = getLocalBounds();
    const auto top = area.removeFromTop(barHeight());
    if (bar != nullptr)
        bar->setBounds(top);
    window->setBounds(area);
}

// RQ-DSN-008, RQ-STA-019: the editor was resized by its corner, by the window or by the menu.
void ApplicationContent::childBoundsChanged(juce::Component* child)
{
    if (child != window.get())
        return;
    setSize(window->getWidth(), window->getHeight() + barHeight());
    if (std::exchange(shownWidth, window->getWidth()) != window->getWidth() && widthChanged)
        widthChanged(window->getWidth());
}

// RQ-STA-016
bool ApplicationContent::hasSize(int percent) const
{
    const auto size = editorSize(percent);
    return window->getWidth() == size.getWidth() && window->getHeight() == size.getHeight();
}

// RQ-STA-016
bool ApplicationContent::fits(int percent) const
{
    const auto size = editorSize(percent);
    const auto available = room();
    return size.getWidth() <= available.getWidth() && size.getHeight() + barHeight() <= available.getHeight();
}

// RQ-STA-016, RQ-DSN-008
void ApplicationContent::chooseSize(int percent)
{
    const auto size = editorSize(percent);
    window->setSize(size.getWidth(), size.getHeight());
}

} // namespace superjx::plugin::ui
