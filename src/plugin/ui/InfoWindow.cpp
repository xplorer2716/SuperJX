// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/InfoWindow.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"

#include <utility>

namespace superjx::plugin::ui
{

// RQ-GUI-022, RQ-GUI-023, DEC-GUI-008: the application has no other window to stay above
InfoWindow::InfoWindow(const juce::String& title, std::unique_ptr<juce::Component> content, juce::Component& beside,
                       std::function<void()> closeWindow)
    : DocumentWindow(title, toJuce(design::surfacePanelDark), DocumentWindow::closeButton), close(std::move(closeWindow))
{
    setUsingNativeTitleBar(true);
    setContentOwned(content.release(), true);
    setResizable(false, false);
    centreAroundComponent(&beside, getWidth(), getHeight());
    setAlwaysOnTop(!juce::JUCEApplicationBase::isStandaloneApp());
    setVisible(true);
}

// RQ-GUI-022
void InfoWindow::closeButtonPressed()
{
    close();
}

// RQ-GUI-022
bool InfoWindow::keyPressed(const juce::KeyPress& key)
{
    if (key != juce::KeyPress(juce::KeyPress::escapeKey))
        return DocumentWindow::keyPressed(key);
    close();
    return true;
}

// DEC-GUI-008
void callLater(juce::Component& owner, std::function<void()> function)
{
    juce::MessageManager::callAsync(
        [alive = juce::Component::SafePointer<juce::Component>(&owner), called = std::move(function)]
        {
            if (alive != nullptr)
                called();
        });
}

} // namespace superjx::plugin::ui
