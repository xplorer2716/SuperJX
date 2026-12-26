// SPDX-License-Identifier: AGPL-3.0-or-later
// Window of the MIDI settings (RQ-STA-013, DEC-STA-014): in the standalone program only (RQ-STA-018, DEC-STA-005).
#include "plugin/ui/SettingsView.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/ConnectionMenu.hpp"
#include "plugin/ui/Light.hpp"
#include "plugin/ui/MainMenu.hpp"

#include <algorithm>
#include <utility>

namespace superjx::plugin::ui
{

namespace
{

using editor::PortDirection;
using editor::Transport;

/// Settings above the table, in their order (RQ-STA-013).
enum FieldIndex : std::size_t
{
    inputField,
    outputField,
    controllerField,
    channelField,
    playingChannelField,
    transportField,
    delayField,
    releaseField
};

constexpr auto none = "None";
constexpr auto missingEnd = " (missing)";
constexpr auto sameChannel = "Same as control channel";
constexpr auto no = "No";
constexpr auto yes = "Yes";
constexpr auto sharedPort = " is chosen for both inputs: choose another port for one of them";
constexpr auto controllerStart = "Controller input: ";

/// Whole units of a token (RQ-DSN-003).
constexpr int units(float length)
{
    return static_cast<int>(length);
}

constexpr int rowHeight = units(design::sizeTargetMinimum);

/// Channels from 1 to 16 (RQ-STA-005, RQ-MID-001).
juce::StringArray channelNames()
{
    juce::StringArray names;
    for (int channel = editor::lowestChannel; channel <= editor::highestChannel; ++channel)
        names.add(juce::String(channel));
    return names;
}

/// Choices of the controller of a parameter: none, then the controllers that can be assigned (RQ-STA-009).
juce::StringArray controllerNames()
{
    juce::StringArray names{none};
    for (int controller = editor::lowestController; controller <= editor::highestController; ++controller)
        names.add("CC " + juce::String(controller));
    return names;
}

} // namespace

/// Parameter of the table with the list of its controller (RQ-STA-009).
class SettingsView::Row final : public juce::Component
{
public:
    /// RQ-STA-009
    explicit Row(SettingsView& settingsView) : view(settingsView)
    {
        list.addItemList(controllerNames(), 1);
        list.onChange = [this]
        {
            const int index = list.getSelectedItemIndex();
            view.assign(parameter, index > 0 ? std::optional(index - 1 + editor::lowestController) : std::nullopt);
        };
        addAndMakeVisible(name);
        addAndMakeVisible(list);
        name.setInterceptsMouseClicks(false, false);
        name.setFont(view.look->getPopupMenuFont());
    }

    /// Shows a parameter and its controller (RQ-STA-009).
    void show(const editor::SoundChoice& choice)
    {
        parameter = choice.identifier();
        name.setText(juce::String::fromUTF8(choice.name().c_str()), juce::dontSendNotification);
        const auto controller = view.controllerOf(parameter);
        list.setSelectedItemIndex(controller ? *controller - editor::lowestController + 1 : 0, juce::dontSendNotification);
    }

    // RQ-STA-013, RQ-DSN-012
    void resized() override
    {
        auto area = getLocalBounds();
        const int listWidth = area.getWidth() / columnCount;
        list.setBounds(area.removeFromRight(listWidth));
        name.setBounds(area);
    }

    juce::ComboBox list;

private:
    static constexpr int columnCount = 3; ///< The list has one third of the row.

    SettingsView& view;
    juce::Label name;
    std::string parameter;
};

// RQ-STA-013, DEC-STA-014
SettingsView::SettingsView(SessionRelay& sessionRelay, std::function<void()> closeWindow)
    : relay(sessionRelay), close(std::move(closeWindow)), choices(editor::soundChoices(sessionRelay.descriptions())),
      controller(sessionRelay.controllerSettings()), table({}, this)
{
    setLookAndFeel(&look.get());
    const auto settings = relay.settings();
    inputs = addPortField("input", "Input from the JX-10", PortDirection::input, settings.input);
    outputs = addPortField("output", "Output to the JX-10", PortDirection::output, settings.output);
    controllers = addPortField("controller", "Controller input", PortDirection::controller, controller.port);

    juce::ignoreUnused(addField("channel", "Control channel", channelNames(), settings.channel - editor::lowestChannel));
    auto playing = channelNames();
    playing.insert(0, sameChannel);
    juce::ignoreUnused(addField("playingChannel", "Playing channel", playing, controller.playingChannel.value_or(0)));
    juce::ignoreUnused(addField("transport", "Transport", {nameOf(Transport::sysEx), nameOf(Transport::nrpn)},
                                settings.transport == Transport::sysEx ? 0 : 1));

    // A delay of the file that the menu does not offer stays a choice
    delays.assign(offeredDelays.begin(), offeredDelays.end());
    if (std::ranges::find(delays, settings.delay) == delays.end())
        delays.insert(std::ranges::upper_bound(delays, settings.delay), settings.delay);
    juce::StringArray pauses;
    for (const auto delay : delays)
        pauses.add(textOf(delay));
    juce::ignoreUnused(addField("delay", "Delay between messages", pauses,
                                static_cast<int>(std::ranges::find(delays, settings.delay) - delays.begin())));
    juce::ignoreUnused(addField("releasesNotes", "Release held notes (all notes off)", {no, yes}, controller.releasesNotes ? 1 : 0));

    table.setComponentID("table");
    table.setRowHeight(rowHeight);
    table.setColour(juce::ListBox::backgroundColourId, toJuce(design::surfaceKeyEdge));
    addAndMakeVisible(table);
    messageLine.setComponentID("message");
    messageLine.setFont(look->getPopupMenuFont());
    constexpr float neverReduced = 1.0F;
    messageLine.setMinimumHorizontalScale(neverReduced);
    addAndMakeVisible(messageLine);
    addButton(clearButton, "clear",
              [this]
              {
                  controller.assignments.clear();
                  table.updateContent();
                  table.repaint();
              });
    clearButton.setButtonText("Remove all");
    addButton(cancelButton, "cancel", [this] { close(); });
    cancelButton.setButtonText("Cancel");
    addButton(acceptButton, "accept", [this] { accept(); });
    acceptButton.setButtonText("OK");
    showFailure();
    setSize(units(design::layoutColumnWidth), units(design::layoutColumnWidth));
}

// DEC-DSN-005: JUCE wants no component to refer to a LookAndFeel that goes.
SettingsView::~SettingsView()
{
    table.setModel(nullptr);
    setLookAndFeel(nullptr);
}

// RQ-STA-001, RQ-STA-002
juce::String SettingsView::message() const
{
    return messageLine.getText();
}

// RQ-STA-009
int SettingsView::rowCount() const noexcept
{
    return static_cast<int>(choices.size());
}

// RQ-STA-009
std::optional<int> SettingsView::controllerOf(const std::string& parameter) const
{
    const auto found = controller.assignments.find(parameter);
    return found == controller.assignments.end() ? std::nullopt : std::optional(found->second);
}

// RQ-STA-009
void SettingsView::assign(const std::string& parameter, std::optional<int> newController)
{
    if (newController)
        controller.assignments[parameter] = *newController;
    else
        controller.assignments.erase(parameter);
}

// RQ-STA-009
juce::ComboBox* SettingsView::controllerList(int row) const
{
    auto* const shown = dynamic_cast<Row*>(table.getComponentForRowNumber(row));
    return shown == nullptr ? nullptr : &shown->list;
}

// RQ-STA-013, RQ-DSN-005: a refusal has the light of a failure beside its words
void SettingsView::paint(juce::Graphics& g)
{
    g.fillAll(toJuce(design::surfacePanel));
    if (message().isNotEmpty())
        drawLight(g, {design::spaceLoose, static_cast<float>(messageLine.getBounds().getCentreY()) - design::sizeLightHeight / 2},
                  LightState::failure);
}

// RQ-STA-013, RQ-DSN-012
void SettingsView::resized()
{
    constexpr int gap = units(design::spaceTight);
    auto area = getLocalBounds().reduced(units(design::spaceLoose));
    const int listWidth = area.getWidth() / 2;
    for (const auto& field : fields)
    {
        auto line = area.removeFromTop(rowHeight);
        field.list->setBounds(line.removeFromRight(listWidth));
        field.name->setBounds(line);
        area.removeFromTop(gap);
    }
    auto buttons = area.removeFromBottom(rowHeight);
    const int buttonWidth = units(design::sizeControlHeight);
    acceptButton.setBounds(buttons.removeFromRight(buttonWidth));
    buttons.removeFromRight(units(design::spaceDefault));
    cancelButton.setBounds(buttons.removeFromRight(buttonWidth));
    clearButton.setBounds(buttons.removeFromLeft(buttonWidth));
    area.removeFromBottom(gap);
    messageLine.setBounds(area.removeFromBottom(rowHeight).withTrimmedLeft(units(design::sizeLightWidth + design::spaceTight)));
    area.removeFromBottom(gap);
    table.setBounds(area);
}

// RQ-STA-009
int SettingsView::getNumRows()
{
    return rowCount();
}

// RQ-STA-013: the rows are components, whose background is that of the table
void SettingsView::paintListBoxItem(int, juce::Graphics&, int, int, bool) {}

// RQ-STA-009: only the rows on the screen exist
juce::Component* SettingsView::refreshComponentForRow(int row, bool, juce::Component* existing)
{
    if (!juce::isPositiveAndBelow(row, rowCount()))
    {
        delete existing;
        return nullptr;
    }
    auto* shown = dynamic_cast<Row*>(existing);
    if (shown == nullptr)
    {
        delete existing;
        shown = new Row(*this);
    }
    shown->show(choices[static_cast<std::size_t>(row)]);
    return shown;
}

// RQ-STA-013, RQ-DSN-009
juce::ComboBox& SettingsView::addField(const char* identifier, const juce::String& name, const juce::StringArray& listed, int chosen)
{
    auto& field = fields.emplace_back(Field{std::make_unique<juce::Label>(), std::make_unique<juce::ComboBox>()});
    field.name->setText(name, juce::dontSendNotification);
    field.name->setFont(look->getPopupMenuFont());
    field.list->setComponentID(identifier);
    field.list->setTitle(name);
    field.list->addItemList(listed, 1);
    field.list->setSelectedItemIndex(chosen, juce::dontSendNotification);
    addAndMakeVisible(*field.name);
    addAndMakeVisible(*field.list);
    return *field.list;
}

// RQ-STA-001, RQ-STA-013: a chosen port that is missing stays in the list, so that accepting does not forget it
SettingsView::PortList SettingsView::addPortField(const char* identifier, const juce::String& name, PortDirection direction,
                                                  const std::optional<midi::PortInfo>& chosen)
{
    auto listed = relay.availablePorts(direction);
    juce::StringArray names{none};
    for (const auto& port : listed)
        names.add(juce::String::fromUTF8(port.name.c_str()));
    int index = 0;
    if (chosen)
    {
        auto found = std::ranges::find(listed, chosen->identifier, &midi::PortInfo::identifier);
        if (found == listed.end())
        {
            names.add(juce::String::fromUTF8(chosen->name.c_str()) + missingEnd);
            found = listed.insert(listed.end(), *chosen);
        }
        index = static_cast<int>(found - listed.begin()) + 1;
    }
    juce::ignoreUnused(addField(identifier, name, names, index));
    return listed;
}

// RQ-STA-013
void SettingsView::addButton(juce::TextButton& button, const char* identifier, std::function<void()> action)
{
    button.setComponentID(identifier);
    button.onClick = std::move(action);
    addAndMakeVisible(button);
}

// RQ-STA-001
std::optional<midi::PortInfo> SettingsView::chosenIn(std::size_t field, const PortList& ports) const
{
    const int index = indexIn(field);
    return index > 0 ? std::optional(ports[static_cast<std::size_t>(index - 1)]) : std::nullopt;
}

// RQ-STA-013
int SettingsView::indexIn(std::size_t field) const
{
    return fields[field].list->getSelectedItemIndex();
}

// RQ-STA-001, RQ-STA-002, RQ-STA-013, DEC-STA-014
void SettingsView::accept()
{
    MidiSettings settings;
    settings.input = chosenIn(inputField, inputs);
    settings.output = chosenIn(outputField, outputs);
    settings.channel = indexIn(channelField) + editor::lowestChannel;
    settings.transport = indexIn(transportField) == 0 ? Transport::sysEx : Transport::nrpn;
    settings.delay = delays[static_cast<std::size_t>(indexIn(delayField))];
    controller.port = chosenIn(controllerField, controllers);
    const int playing = indexIn(playingChannelField);
    controller.playingChannel = playing > 0 ? std::optional(playing) : std::nullopt;
    controller.releasesNotes = indexIn(releaseField) == 1;
    if (!relay.accept(settings, controller))
    {
        showMessage(juce::String::fromUTF8(settings.input->name.c_str()) + sharedPort);
        return;
    }
    showFailure();
    if (message().isEmpty())
        close();
}

// RQ-STA-001, RQ-MID-010: the connection state shows the failures of the two other ports
void SettingsView::showFailure()
{
    const auto failure = relay.failure(PortDirection::controller);
    showMessage(failure ? controllerStart + textOf(*failure) : juce::String());
}

// RQ-STA-002, RQ-STA-013
void SettingsView::showMessage(const juce::String& text)
{
    messageLine.setText(text, juce::dontSendNotification);
    repaint();
}

} // namespace superjx::plugin::ui
