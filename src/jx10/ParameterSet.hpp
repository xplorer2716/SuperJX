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
    Level level = Level::tone;
    int sysexNumber = 0;
    std::optional<int> controlNumber;
    int minimum = 0;
    int maximum = 0;
    std::vector<Step> steps; ///< Empty for a continuous parameter.
    DisplayScale scale;      ///< Used by a continuous parameter only.

    /// Position that holds a raw value; only for a stepped parameter.
    [[nodiscard]] std::size_t stepAt(int rawValue) const noexcept;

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

    /// Parameter with this identifier, or null.
    [[nodiscard]] const Parameter* find(std::string_view id) const noexcept;

    /// Parameter with this SysEx number, or null.
    [[nodiscard]] const Parameter* findBySysex(Level level, int number) const noexcept;

private:
    std::string romFamily;
    std::vector<Parameter> all;
    std::vector<NameField> names;
};

} // namespace superjx::jx10
