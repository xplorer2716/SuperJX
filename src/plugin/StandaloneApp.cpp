// SPDX-License-Identifier: AGPL-3.0-or-later
// Application of the standalone program (RQ-STA-016, RQ-STA-017, DEC-STA-001): it opens no audio device, and replaces that
// of JUCE, whose window and settings are about audio.
#include "plugin/Processor.hpp"
#include "plugin/SettingsFile.hpp"
#include "plugin/Version.hpp"
#include "plugin/ui/ApplicationContent.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/SettingsView.hpp"

#include "design/Tokens.hpp"

#if JUCE_LINUX
#include "IconData.h"
#endif

#include <memory>

namespace superjx::plugin
{

namespace
{

constexpr int quitRetryMilliseconds = 100;
constexpr auto acknowledge = "OK";
constexpr auto settingsTitle = "MIDI settings";

/// Gives the icon of the program to a window on Linux; on the other systems, it comes from the file (RQ-BLD-012, DEC-BLD-012).
void showIcon([[maybe_unused]] const juce::Component& window)
{
#if JUCE_LINUX
    constexpr int side = 128;
    if (auto* const peer = window.getPeer())
        peer->setIcon(juce::ImageFileFormat::loadFrom(superjx_icondata::superjx_png,
                                                      static_cast<std::size_t>(superjx_icondata::superjx_pngSize))
                          .rescaled(side, side, juce::Graphics::highResamplingQuality));
#endif
}

/// Window of the MIDI settings, which is not modal (RQ-STA-013, DEC-STA-014).
class SettingsWindow final : public juce::DocumentWindow
{
public:
    // RQ-STA-013, DEC-STA-014
    SettingsWindow(SessionRelay& relay, juce::Component& beside, std::function<void()> closeWindow)
        : DocumentWindow(settingsTitle, ui::toJuce(design::surfacePanelDark), DocumentWindow::closeButton),
          view(relay, closeWindow), closed(std::move(closeWindow))
    {
        setUsingNativeTitleBar(true);
        setContentNonOwned(&view, true);
        setResizable(false, false);
        centreAroundComponent(&beside, getWidth(), getHeight());
        setVisible(true);
    }

    // DEC-STA-014
    ~SettingsWindow() override { clearContentComponent(); }

    // RQ-STA-001: as "Cancel"
    void closeButtonPressed() override { closed(); }

private:
    ui::SettingsView view;
    const std::function<void()> closed;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SettingsWindow)
};

/// Window of the application, with the title bar of the system: the limits and the proportions of the editor, the menu bar
/// and the frame added (RQ-STA-016, RQ-DSN-008, DEC-STA-001, DEC-STA-003).
class StandaloneWindow final : public juce::DocumentWindow
{
public:
    // RQ-STA-016, RQ-STA-017, RQ-STA-019, DEC-STA-001: the size is restored before the window is shown, then followed.
    StandaloneWindow(const juce::String& title, Processor& processor, SettingsKeeper& keeper)
        : DocumentWindow(title, ui::toJuce(design::surfacePanelDark),
                         DocumentWindow::minimiseButton | DocumentWindow::closeButton),
          content(processor, [this] { return screenRoom(); }), constrainer(content)
    {
        setUsingNativeTitleBar(true);
        setContentNonOwned(&content, true);
        setConstrainer(&constrainer);
        setResizable(true, false);
        if (const auto width = keeper.windowWidth())
            content.restoreWidth(*width);
        centreWithSize(getWidth(), getHeight());
        setVisible(true);
        showIcon(*this);
        content.menu().onSettings = [this, &processor] { openSettings(processor.sessionRelay()); };
        content.onWidthChange([&keeper](int width) { keeper.chooseWindowWidth(width); });
    }

    // DEC-STA-001
    ~StandaloneWindow() override
    {
        settings.reset();
        setConstrainer(nullptr);
        clearContentComponent();
    }

    // RQ-STA-016: a size chosen in the menu must not leave a part of the canvas outside of the screen. A size that the user
    // drags is left where it is.
    void childBoundsChanged(juce::Component* child) override
    {
        DocumentWindow::childBoundsChanged(child);
        if (isOnDesktop() && !isMouseButtonDownAnywhere())
            if (const auto area = screenRoom(); !area.isEmpty())
                setBounds(getBounds().constrainedWithin(area));
    }

    // RQ-STA-017
    void closeButtonPressed() override { juce::JUCEApplicationBase::quit(); }

private:
    /// Limits of the editor, around which the bar and the frame are counted (RQ-DSN-008).
    class Constrainer final : public juce::BorderedComponentBoundsConstrainer
    {
    public:
        // RQ-DSN-008
        explicit Constrainer(ui::ApplicationContent& shown) : content(shown) {}

        // RQ-DSN-008
        juce::ComponentBoundsConstrainer* getWrappedConstrainer() const override { return content.editor().getConstrainer(); }

        // RQ-STA-016, RQ-DSN-008
        juce::BorderSize<int> getAdditionalBorder() const override
        {
            auto border = frameOf(content);
            border.setTop(border.getTop() + content.barHeight());
            return border;
        }

    private:
        ui::ApplicationContent& content;
    };

    /// Frame that the system draws around the window of a component (RQ-STA-016).
    static juce::BorderSize<int> frameOf(const juce::Component& component)
    {
        if (const auto* peer = component.getPeer())
            if (const auto frame = peer->getFrameSizeIfPresent())
                return *frame;
        return {};
    }

    /// Opens the window of the settings, or brings it to the front: there is only one (RQ-STA-013, DEC-STA-014).
    void openSettings(SessionRelay& relay)
    {
        if (settings == nullptr)
            settings = std::make_unique<SettingsWindow>(relay, *this, [this] { closeSettings(); });
        settings->toFront(true);
    }

    /// Closes it once the call of its button has ended, which is still in progress (DEC-STA-014).
    void closeSettings()
    {
        juce::MessageManager::callAsync(
            [window = juce::Component::SafePointer<StandaloneWindow>(this)]
            {
                if (window != nullptr)
                    window->settings.reset();
            });
    }

    /// Part of the screen of the window that its content can take (RQ-STA-016).
    juce::Rectangle<int> screenRoom() const
    {
        const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds());
        if (display == nullptr)
            return {};
        return frameOf(*this).subtractedFrom(display->userBounds.toNearestInt());
    }

    ui::ApplicationContent content;
    Constrainer constrainer;
    std::unique_ptr<SettingsWindow> settings;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StandaloneWindow)
};

/// The program: one processor and its window, without any audio device (RQ-STA-017, DEC-STA-001).
class StandaloneApp final : public juce::JUCEApplication
{
public:
    // RQ-BLD-002
    const juce::String getApplicationName() override { return juce::CharPointer_UTF8(JucePlugin_Name); }

    // RQ-BLD-010
    const juce::String getApplicationVersion() override { return fullVersion(); }

    // RQ-BLD-002: as before, several programs can run.
    bool moreThanOneInstanceAllowed() override { return true; }

    // RQ-STA-017
    void initialise(const juce::String&) override
    {
        processor = std::make_unique<Processor>();
        // Restored before the window is shown, which then opens on these settings (RQ-STA-003)
        keeper = std::make_unique<SettingsKeeper>(processor->sessionRelay(), SettingsFile::ofUser(),
                                                  [this](const juce::String& fault) { report(fault); });
        window = std::make_unique<StandaloneWindow>(getApplicationName(), *processor, *keeper);
    }

    // DEC-STA-001: the editor, in the window, goes before the processor.
    void shutdown() override
    {
        window.reset();
        keeper.reset();
        processor.reset();
    }

    // DEC-STA-001: an open menu is closed before the program quits.
    void systemRequestedQuit() override
    {
        if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents())
            juce::Timer::callAfterDelay(quitRetryMilliseconds, [] {
                if (auto* application = juce::JUCEApplicationBase::getInstance())
                    application->systemRequestedQuit();
            });
        else
            quit();
    }

private:
    // RQ-STA-004, DEC-GUI-005: shown once the window is, without waiting for the user.
    void report(const juce::String& fault)
    {
        juce::MessageManager::callAsync([this, fault, alive = juce::WeakReference<StandaloneApp>(this)] {
            if (alive != nullptr)
                juce::NativeMessageBox::showForOptionsAsync(juce::MessageBoxOptions{}
                                                      .withIconType(juce::MessageBoxIconType::WarningIcon)
                                                      .withTitle(getApplicationName())
                                                      .withMessage(fault)
                                                      .withButton(acknowledge, 0)
                                                      .withAssociatedComponent(window.get()),
                                                  std::function<void(int)>{});
        });
    }

    std::unique_ptr<Processor> processor;
    std::unique_ptr<SettingsKeeper> keeper;
    std::unique_ptr<StandaloneWindow> window;

    JUCE_DECLARE_WEAK_REFERENCEABLE(StandaloneApp)
};

} // namespace

} // namespace superjx::plugin

// RQ-STA-017, DEC-STA-001: entry point asked by JUCE for a custom standalone application.
juce::JUCEApplicationBase* juce_CreateApplication()
{
    return new superjx::plugin::StandaloneApp();
}
