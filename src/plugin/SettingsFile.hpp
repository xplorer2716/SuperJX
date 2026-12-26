// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ControllerSettings.hpp"
#include "plugin/SessionRelay.hpp"

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <functional>
#include <optional>
#include <string>

namespace superjx::plugin
{

/// What a settings file gives: the settings, or the initial ones with the reason of the refusal. No file is not a fault.
struct LoadedSettings
{
    MidiSettings settings;
    std::optional<int> windowWidth; ///< Width of the canvas; none if the user has not chosen a size.
    std::string refusal{}; ///< Empty if the file was read, or if there is none.
    ControllerSettings controller{};
};

/// File of the settings of the standalone application: MIDI settings, controller input and size of the window.
class SettingsFile
{
public:
    explicit SettingsFile(juce::File settingsFile);

    /// File of the user of the system.
    [[nodiscard]] static juce::File ofUser();

    /// Reads the file, which is not changed.
    [[nodiscard]] LoadedSettings load() const;

    /// Replaces the file as a whole; false if it cannot be written, the earlier one then stays.
    [[nodiscard]] bool save(const MidiSettings& settings, std::optional<int> windowWidth = {},
                            const ControllerSettings& controller = {}) const;

    [[nodiscard]] const juce::File& file() const noexcept;

private:
    juce::File target;
};

/// Restores the settings of a file in a relay, then saves them there at each choice of the user, until its destruction.
class SettingsKeeper final : private juce::Timer
{
public:
    /// Told in English, on the message thread; it must not wait for the user.
    using Report = std::function<void(const juce::String&)>;

    /// Restores at once. The relay must live longer.
    SettingsKeeper(SessionRelay& sessionRelay, juce::File settingsFile, Report reportFault);
    SettingsKeeper(const SettingsKeeper&) = delete;
    SettingsKeeper& operator=(const SettingsKeeper&) = delete;
    ~SettingsKeeper() override;

    /// Width of the canvas that the user chose last, if there is one.
    [[nodiscard]] std::optional<int> windowWidth() const noexcept;

    /// Keeps a new width of the canvas. It is saved once the size has stopped changing, and at the destruction.
    void chooseWindowWidth(int width);

private:
    void timerCallback() override;
    void save();

    SessionRelay& relay;
    const SettingsFile file;
    const Report report;
    std::optional<int> chosenWidth;
    bool isSavingFailureReported = false;
};

} // namespace superjx::plugin
