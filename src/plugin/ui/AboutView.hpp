// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ui/ControlLookAndFeel.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace superjx::plugin::ui
{

/// Content of the About window: the wordmark, the version, the copyright, the address of the project and the licence.
class AboutView final : public juce::Component
{
public:
    /// The first function is called when the background is clicked, the second one when the list of the components is asked for.
    AboutView(std::function<void()> closeWindow, std::function<void()> showDependencies);
    ~AboutView() override;

    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    /// Address that opens in the browser of the system, with a line below when it is pointed at or has the keyboard.
    class Link final : public juce::HyperlinkButton
    {
    public:
        explicit Link(const juce::String& address);
        void paintButton(juce::Graphics& g, bool isOver, bool isDown) override;
    };

    void addText(juce::Label& label, const char* identifier, const juce::String& text);
    void addLink(Link& link, const char* identifier);
    void placeParts();

    const std::function<void()> close;
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    juce::Label firmware;
    juce::Label version;
    juce::Label copyright;
    Link author;
    Link project;
    juce::TextButton dependencies;
    int lineTop = 0; ///< Line above the licence.
    juce::Label notice;
    Link licence;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AboutView)
};

} // namespace superjx::plugin::ui
