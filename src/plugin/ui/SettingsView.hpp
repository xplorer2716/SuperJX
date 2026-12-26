// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"
#include "plugin/ui/ControlLookAndFeel.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace superjx::plugin::ui
{

/// Content of the window of the MIDI settings of the standalone program: a copy of the settings, taken when it is made, that is
/// applied as a whole when the user accepts it.
class SettingsView final : public juce::Component, private juce::ListBoxModel
{
public:
    /// The relay must live longer. The function given is called when the window has to close, and can destroy this object.
    SettingsView(SessionRelay& sessionRelay, std::function<void()> closeWindow);
    ~SettingsView() override;

    /// Why the settings were refused, or which port has failed; empty at first if all the ports are open.
    [[nodiscard]] juce::String message() const;

    /// Number of parameters of the table.
    [[nodiscard]] int rowCount() const noexcept;

    /// Controller of a parameter in the copy, or nothing.
    [[nodiscard]] std::optional<int> controllerOf(const std::string& parameter) const;

    /// Gives a controller to a parameter in the copy, or none.
    void assign(const std::string& parameter, std::optional<int> controller);

    /// List of the controllers of a row, or null if the row is not on the screen.
    [[nodiscard]] juce::ComboBox* controllerList(int row) const;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    class Row;

    /// Setting with its name.
    struct Field
    {
        std::unique_ptr<juce::Label> name;
        std::unique_ptr<juce::ComboBox> list;
    };

    /// Ports that a list offers, in its order after "None".
    using PortList = std::vector<midi::PortInfo>;

    // ListBoxModel
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool isSelected) override;
    juce::Component* refreshComponentForRow(int row, bool isSelected, juce::Component* existing) override;

    [[nodiscard]] juce::ComboBox& addField(const char* identifier, const juce::String& name, const juce::StringArray& choices,
                                           int chosen);
    [[nodiscard]] PortList addPortField(const char* identifier, const juce::String& name, editor::PortDirection direction,
                                        const std::optional<midi::PortInfo>& chosen);
    void addButton(juce::TextButton& button, const char* identifier, std::function<void()> action);
    [[nodiscard]] std::optional<midi::PortInfo> chosenIn(std::size_t field, const PortList& ports) const;
    [[nodiscard]] int indexIn(std::size_t field) const;
    void accept();
    void showFailure();
    void showMessage(const juce::String& text);

    SessionRelay& relay;
    const std::function<void()> close;
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    const std::vector<editor::SoundChoice> choices;
    ControllerSettings controller;
    std::vector<midi::Duration> delays;
    std::vector<Field> fields;
    PortList inputs;
    PortList outputs;
    PortList controllers;
    juce::ListBox table;
    juce::Label messageLine;
    juce::TextButton clearButton;
    juce::TextButton cancelButton;
    juce::TextButton acceptButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SettingsView)
};

} // namespace superjx::plugin::ui
