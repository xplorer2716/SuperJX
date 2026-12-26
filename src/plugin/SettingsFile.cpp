// SPDX-License-Identifier: AGPL-3.0-or-later
// Storage of the settings (RQ-STA-003, RQ-STA-004, RQ-STA-019, DEC-STA-004, DEC-STA-006): in the standalone program only (RQ-STA-018, DEC-STA-005).
#include "plugin/SettingsFile.hpp"

#include "design/Tokens.hpp"

#include <string_view>
#include <utility>

namespace superjx::plugin
{

namespace
{

constexpr auto folderName = "SuperJX";
constexpr auto fileName = "settings.json";
#if JUCE_MAC
constexpr auto macFolder = "Application Support";
#endif
/// Far above the size of the settings: a larger file is not one.
constexpr juce::int64 largestSize = 65536;
constexpr auto unreadable = "the file cannot be read";
constexpr auto refusedStart = "The saved settings were not restored: ";
constexpr auto savingFailed = "The settings cannot be saved in ";
constexpr auto widthKey = "windowWidth";
constexpr auto controllerKey = "controller";
constexpr auto wrongWidth = "the value of \"windowWidth\" is wrong";
/// Time without a change after which the size of the window is saved (DEC-STA-006).
constexpr int settledMilliseconds = 500;

/// Tells whether a value is a width that the canvas can have (RQ-STA-019, RQ-DSN-008).
bool isCanvasWidth(const juce::var& value)
{
    if (!value.isInt())
        return false;
    const auto width = static_cast<float>(static_cast<int>(value));
    return width >= design::canvasWidth * design::canvasScaleMinimum && width <= design::canvasWidth * design::canvasScaleMaximum;
}

} // namespace

// DEC-STA-004
SettingsFile::SettingsFile(juce::File settingsFile) : target(std::move(settingsFile)) {}

// DEC-STA-004
juce::File SettingsFile::ofUser()
{
    auto folder = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
#if JUCE_MAC
    folder = folder.getChildFile(macFolder);
#endif
    return folder.getChildFile(folderName).getChildFile(fileName);
}

// RQ-STA-003, RQ-STA-004, RQ-STA-019, DEC-STA-006, DEC-STA-013
LoadedSettings SettingsFile::load() const
{
    if (!target.exists())
        return {};
    juce::FileInputStream stream(target);
    if (!target.existsAsFile() || !stream.openedOk() || stream.getTotalLength() > largestSize)
        return {{}, {}, unreadable};
    juce::MemoryBlock content;
    stream.readIntoMemoryBlock(content);
    const std::string_view text{static_cast<const char*>(content.getData()), content.getSize()};
    const auto result = midiSettingsFromJson(text);
    if (const auto* refusal = std::get_if<SettingsRefusal>(&result))
        return {{}, {}, refusal->reason};
    const auto root = juce::JSON::parse(content.toString());
    std::optional<int> width;
    if (root.hasProperty(widthKey))
    {
        if (!isCanvasWidth(root[widthKey]))
            return {{}, {}, wrongWidth};
        width = static_cast<int>(root[widthKey]);
    }
    ControllerSettings controller;
    if (root.hasProperty(controllerKey))
    {
        auto read = controllerSettingsFrom(root[controllerKey], jx10::ParameterSet::vecoven3());
        if (const auto* refusal = std::get_if<SettingsRefusal>(&read))
            return {{}, {}, refusal->reason};
        controller = std::get<ControllerSettings>(std::move(read));
    }
    return {std::get<MidiSettings>(result), width, {}, controller};
}

// RQ-STA-003, RQ-STA-019, DEC-STA-004, DEC-STA-006, DEC-STA-013: written beside, then renamed, so that an abrupt end leaves one whole file.
bool SettingsFile::save(const MidiSettings& settings, std::optional<int> windowWidth, const ControllerSettings& controller) const
{
    if (target.getParentDirectory().createDirectory().failed())
        return false;
    auto text = toJson(settings);
    if (const bool isControllerSet = controller != ControllerSettings{}; windowWidth || isControllerSet)
    {
        const auto root = juce::JSON::fromString(juce::String::fromUTF8(text.c_str()));
        if (windowWidth)
            root.getDynamicObject()->setProperty(widthKey, *windowWidth);
        if (isControllerSet)
            root.getDynamicObject()->setProperty(controllerKey, toVar(controller));
        text = juce::JSON::toString(root).toStdString();
    }
    const juce::TemporaryFile temporary(target);
    {
        juce::FileOutputStream stream(temporary.getFile());
        if (!stream.openedOk() || !stream.write(text.data(), text.size()))
            return false;
        stream.flush();
        if (stream.getStatus().failed())
            return false;
    }
    return temporary.overwriteTargetFileWithTemporary();
}

// DEC-STA-004
const juce::File& SettingsFile::file() const noexcept
{
    return target;
}

// RQ-STA-003, RQ-STA-004: restoring is not a choice, so that a refused file stays as it is until the next one.
SettingsKeeper::SettingsKeeper(SessionRelay& sessionRelay, juce::File settingsFile, Report reportFault)
    : relay(sessionRelay), file(std::move(settingsFile)), report(std::move(reportFault))
{
    const auto loaded = file.load();
    relay.applySettings(loaded.settings);
    relay.applyController(loaded.controller);
    chosenWidth = loaded.windowWidth;
    if (!loaded.refusal.empty())
        report(refusedStart + juce::String::fromUTF8(loaded.refusal.c_str()) + ".");
    relay.onChoice([this] { save(); });
}

// DEC-STA-005, DEC-STA-006: a size that has just changed is saved now.
SettingsKeeper::~SettingsKeeper()
{
    relay.onChoice({});
    if (isTimerRunning())
        timerCallback();
}

// RQ-STA-019
std::optional<int> SettingsKeeper::windowWidth() const noexcept
{
    return chosenWidth;
}

// RQ-STA-019, DEC-STA-006
void SettingsKeeper::chooseWindowWidth(int width)
{
    if (chosenWidth == width)
        return;
    chosenWidth = width;
    startTimer(settledMilliseconds);
}

// RQ-STA-019, DEC-STA-006
void SettingsKeeper::timerCallback()
{
    stopTimer();
    save();
}

// RQ-STA-003, RQ-STA-004, RQ-STA-019: the failure is told once for the whole run.
void SettingsKeeper::save()
{
    if (file.save(relay.settings(), chosenWidth, relay.controllerSettings()) || isSavingFailureReported)
        return;
    isSavingFailureReported = true;
    report(savingFailed + file.file().getFullPathName() + ".");
}

} // namespace superjx::plugin
