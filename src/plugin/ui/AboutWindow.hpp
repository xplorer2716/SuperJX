// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/InfoWindow.hpp"

namespace superjx::plugin::ui
{

/// About window, with the window of the third-party components that it opens and that closes with it.
class AboutWindow final : public InfoWindow
{
public:
    /// The function given is called when the window has to close. It must not destroy this object at once.
    AboutWindow(juce::Component& beside, const std::function<void()>& closeWindow);

    /// Opens the window of the components, or brings it to the front: there is only one.
    void showDependencies();

private:
    std::unique_ptr<InfoWindow> dependencies;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AboutWindow)
};

} // namespace superjx::plugin::ui
