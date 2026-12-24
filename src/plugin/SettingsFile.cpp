// SPDX-License-Identifier: AGPL-3.0-or-later
// Storage of the MIDI settings (RQ-STA-003, RQ-STA-004, DEC-STA-004): in the standalone program only (RQ-STA-018, DEC-STA-005).
#include "plugin/SettingsFile.hpp"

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
constexpr auto refusedStart = "The saved MIDI settings were not restored: ";
constexpr auto savingFailed = "The MIDI settings cannot be saved in ";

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

// RQ-STA-003, RQ-STA-004
LoadedSettings SettingsFile::load() const
{
    if (!target.exists())
        return {};
    juce::FileInputStream stream(target);
    if (!target.existsAsFile() || !stream.openedOk() || stream.getTotalLength() > largestSize)
        return {{}, unreadable};
    juce::MemoryBlock content;
    stream.readIntoMemoryBlock(content);
    const auto result = midiSettingsFromJson({static_cast<const char*>(content.getData()), content.getSize()});
    if (const auto* refusal = std::get_if<SettingsRefusal>(&result))
        return {{}, refusal->reason};
    return {std::get<MidiSettings>(result), {}};
}

// RQ-STA-003, DEC-STA-004: written beside, then renamed, so that an abrupt end leaves one whole file.
bool SettingsFile::save(const MidiSettings& settings) const
{
    if (target.getParentDirectory().createDirectory().failed())
        return false;
    const juce::TemporaryFile temporary(target);
    {
        juce::FileOutputStream stream(temporary.getFile());
        const auto text = toJson(settings);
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
    if (!loaded.refusal.empty())
        report(refusedStart + juce::String::fromUTF8(loaded.refusal.c_str()) + ".");
    relay.onChoice([this] { save(); });
}

// DEC-STA-005
SettingsKeeper::~SettingsKeeper()
{
    relay.onChoice({});
}

// RQ-STA-003, RQ-STA-004: the failure is told once for the whole run.
void SettingsKeeper::save()
{
    if (file.save(relay.settings()) || isSavingFailureReported)
        return;
    isSavingFailureReported = true;
    report(savingFailed + file.file().getFullPathName() + ".");
}

} // namespace superjx::plugin
