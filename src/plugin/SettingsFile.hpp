// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/SessionRelay.hpp"

#include <juce_core/juce_core.h>

#include <functional>
#include <string>

namespace superjx::plugin
{

/// What a settings file gives: the settings, or the initial ones with the reason of the refusal. No file is not a fault.
struct LoadedSettings
{
    MidiSettings settings;
    std::string refusal; ///< Empty if the file was read, or if there is none.
};

/// File of the MIDI settings of the standalone application.
class SettingsFile
{
public:
    explicit SettingsFile(juce::File settingsFile);

    /// File of the user of the system.
    [[nodiscard]] static juce::File ofUser();

    /// Reads the file, which is not changed.
    [[nodiscard]] LoadedSettings load() const;

    /// Replaces the file as a whole; false if it cannot be written, the earlier one then stays.
    [[nodiscard]] bool save(const MidiSettings& settings) const;

    [[nodiscard]] const juce::File& file() const noexcept;

private:
    juce::File target;
};

/// Restores the settings of a file in a relay, then saves them there at each choice of the user, until its destruction.
class SettingsKeeper
{
public:
    /// Told in English, on the message thread; it must not wait for the user.
    using Report = std::function<void(const juce::String&)>;

    /// Restores at once. The relay must live longer.
    SettingsKeeper(SessionRelay& sessionRelay, juce::File settingsFile, Report reportFault);
    SettingsKeeper(const SettingsKeeper&) = delete;
    SettingsKeeper& operator=(const SettingsKeeper&) = delete;
    ~SettingsKeeper();

private:
    void save();

    SessionRelay& relay;
    const SettingsFile file;
    const Report report;
    bool isSavingFailureReported = false;
};

} // namespace superjx::plugin
