// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ConnectionText.hpp"

#include "plugin/ui/DisplayLayout.hpp"

#include <string_view>

namespace superjx::plugin::ui
{

namespace
{

constexpr std::string_view inputLabel = "IN  ";
constexpr std::string_view outputLabel = "OUT ";
constexpr std::string_view noInput = "NO INPUT";
constexpr std::string_view noOutput = "NO OUTPUT";
constexpr std::string_view failedEnd = " FAILED";
constexpr std::string_view channelStart = " CH";
constexpr int twoDigits = 10;

/// Characters that the display has (RQ-GUI-010); any other one of a port name is replaced.
constexpr unsigned char firstCharacter = 0x20;
constexpr unsigned char lastCharacter = 0x7E;
constexpr char replacement = '?';
/// Bytes of UTF-8 that go on with a character start with these two bits.
constexpr unsigned char continuationMask = 0xC0;
constexpr unsigned char continuationMark = 0x80;

/// Port name with one character of the display for each of its own (RQ-GUI-012).
std::string displayable(std::string_view name)
{
    std::string text;
    for (const char character : name)
    {
        const auto byte = static_cast<unsigned char>(character);
        if ((byte & continuationMask) == continuationMark)
            continue;
        text += byte >= firstCharacter && byte <= lastCharacter ? character : replacement;
    }
    return text;
}

/// Line with a start and an end that are always whole, and a middle cut or completed with spaces (RQ-GUI-012).
std::string lineOf(std::string_view start, std::string middle, std::string_view end)
{
    const auto columns = static_cast<std::size_t>(measuresOf(DisplayKind::connectionState).columns);
    middle.resize(columns - start.size() - end.size(), ' ');
    return std::string{start} + middle + std::string{end};
}

/// Line of a side; the end is that of a port that did not fail (RQ-GUI-012).
std::string lineOf(std::string_view label, const PortState& state, std::string_view nothing, std::string_view end)
{
    if (state.status == PortStatus::notChosen)
        return lineOf(label, std::string{nothing}, end);
    return lineOf(label, displayable(state.port.name), state.status == PortStatus::failed ? failedEnd : end);
}

} // namespace

// RQ-GUI-012, RQ-GUI-015
std::string inputLine(const PortState& state, int channel)
{
    const auto number = std::to_string(channel);
    return lineOf(inputLabel, state, noInput,
                  std::string{channelStart} + (channel < twoDigits ? " " + number : number));
}

// RQ-GUI-012, RQ-GUI-015
std::string outputLine(const PortState& state)
{
    return lineOf(outputLabel, state, noOutput, {});
}

} // namespace superjx::plugin::ui
