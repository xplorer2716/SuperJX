// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace superjx::jx10
{

/// Part of the JX-10 memory that holds a parameter.
enum class Level
{
    tone,
    patch
};

/// One position of a stepped parameter.
struct Step
{
    int value = 0;
    std::string label;
};

/// Scale of a continuous parameter on the display of the JX-10.
struct DisplayScale
{
    bool isNote = false;
    int from = 0;
    int to = 0;
};

/// One parameter of the JX-10, as described in the data file.
struct Parameter
{
    std::string id;
    std::string name;
    std::string caption;
    std::string section;
    std::string help; ///< What it does, in one or two sentences; empty for a parameter without a control of its own.
    Level level = Level::tone;
    int sysexNumber = 0;
    std::optional<int> controlNumber;
    int minimum = 0;
    int maximum = 0;
    int initial = 0; ///< Raw value in the starting sound.
    std::vector<Step> steps; ///< Empty for a continuous parameter.
    DisplayScale scale;      ///< Used by a continuous parameter only.

    /// Position that holds a raw value; only for a stepped parameter.
    [[nodiscard]] std::size_t stepAt(int rawValue) const noexcept;

    /// Raw values of the steps in the order of what they show, the negative ones first; empty for a continuous parameter.
    [[nodiscard]] std::vector<int> stepValuesInOrder() const;

    /// Tells whether it holds the last steps of another parameter.
    [[nodiscard]] bool isExtension() const noexcept;

    /// Text of a raw value, as the JX-10 shows it.
    [[nodiscard]] std::string displayText(int rawValue) const;
};

/// Name of a Tone or of a Patch: one SysEx number for each character.
struct NameField
{
    std::string id;
    std::string name;
    Level level = Level::tone;
    int firstSysexNumber = 0;
    int length = 0;
    std::string initial; ///< Name in the starting sound, with its final spaces.

    /// Text completed with spaces, or nothing if it is too long or holds a character that the JX-10 does not have.
    [[nodiscard]] std::optional<std::string> completed(std::string_view text) const;
};

/// Refusal of a description file; the message names the faulty entry.
class InvalidDescription final : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

/// All the parameters of one ROM family.
class ParameterSet
{
public:
    /// Reads and checks a description file; throws InvalidDescription.
    [[nodiscard]] static ParameterSet fromJson(std::string_view json);

    /// Parameters of the Vecoven 3.x ROM, read at first use.
    [[nodiscard]] static const ParameterSet& vecoven3();

    [[nodiscard]] const std::string& rom() const noexcept;
    [[nodiscard]] const std::vector<Parameter>& parameters() const noexcept;
    [[nodiscard]] const NameField& nameField(Level level) const;

    /// Raw values of the starting sound, one for each SysEx number from 0, undescribed bytes included.
    [[nodiscard]] const std::vector<int>& startingValues(Level level) const noexcept;

    /// Parameter with this identifier, or null.
    [[nodiscard]] const Parameter* find(std::string_view id) const noexcept;

    /// Parameter that holds the last steps of this one, or null. Its first step means that this one decides.
    [[nodiscard]] const Parameter* extensionOf(const Parameter& parameter) const noexcept;

    /// Parameter with this SysEx number, or null.
    [[nodiscard]] const Parameter* findBySysex(Level level, int number) const noexcept;

    /// Tone parameter with this control number, or null.
    [[nodiscard]] const Parameter* findByControl(int number) const noexcept;

private:
    std::string romFamily;
    std::vector<Parameter> all;
    std::vector<NameField> names;
    std::vector<int> startingTone;
    std::vector<int> startingPatch;
};

} // namespace superjx::jx10
