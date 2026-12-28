// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace superjx::plugin::ui
{

/// Window of its own that only shows information, not modal, with the title bar of the system. It stays above the window of a
/// host. Its close button and Escape ask its owner to delete it.
class InfoWindow : public juce::DocumentWindow
{
public:
    /// Shows a content, whose size gives that of the window, around the middle of another component.
    InfoWindow(const juce::String& title, std::unique_ptr<juce::Component> content, juce::Component& beside,
               std::function<void()> closeWindow);

    void closeButtonPressed() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    const std::function<void()> close;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(InfoWindow)
};

/// Calls a function once the call in progress has ended, unless the owner is gone: a window cannot be deleted by its own button.
void callLater(juce::Component& owner, std::function<void()> function);

} // namespace superjx::plugin::ui
