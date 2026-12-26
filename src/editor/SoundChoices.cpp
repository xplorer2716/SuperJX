// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/SoundChoices.hpp"

#include <cstddef>
#include <string_view>

namespace superjx::editor
{

namespace
{

/// End of the identifiers of the parameters that select another Tone of the memory (RQ-DAW-002).
constexpr std::string_view toneNumberSuffix = "toneNumber";
/// Choice whose steps are the key modes, in their order (RQ-DAW-002).
constexpr std::string_view keyModeId = "patch.common.keyMode";
constexpr int controllerMaximum = 127;

} // namespace

// RQ-DAW-003, DEC-DAW-004, DEC-STA-012
std::string SoundChoice::identifier() const
{
    if (target == Target::patch)
        return described->id;
    return (target == Target::toneA ? "a." : "b.") + described->id;
}

// RQ-DAW-001
std::string SoundChoice::name() const
{
    if (target == Target::patch)
        return described->name;
    return (target == Target::toneA ? "A " : "B ") + described->name;
}

// RQ-DAW-002, DEC-PRM-003: the first step of the extension means that the other parameter decides
std::vector<std::string> SoundChoice::stepNames() const
{
    std::vector<std::string> names;
    for (const int value : described->stepValuesInOrder())
        names.push_back(described->displayText(value));
    if (extension != nullptr)
        for (std::size_t step = 1; step < extension->steps.size(); ++step)
            names.push_back(extension->steps[step].label);
    return names;
}

// RQ-DAW-002, RQ-DAW-004: a choice spread over two parameters is a key mode, or a bend range whose steps show the semitones
HostChange SoundChoice::changeAt(int position) const
{
    if (extension != nullptr)
    {
        if (described->id == keyModeId)
            return static_cast<KeyMode>(position);
        return BendRange{std::stoi(stepNames()[static_cast<std::size_t>(position)])};
    }
    const ParameterId parameter{target, described->sysexNumber};
    if (described->steps.empty())
        return HostValue{parameter, described->minimum + position};
    return HostValue{parameter, described->stepValuesInOrder()[static_cast<std::size_t>(position)]};
}

// RQ-STA-008: evenly over a range, rounded to the nearest value, or in equal shares over steps
HostChange SoundChoice::changeFor(int controllerValue) const
{
    if (described->steps.empty())
    {
        const int highest = described->maximum - described->minimum;
        return changeAt((controllerValue * highest + controllerMaximum / 2) / controllerMaximum);
    }
    const auto count = static_cast<int>(stepNames().size());
    return changeAt(controllerValue * count / (controllerMaximum + 1));
}

// RQ-DAW-005, RQ-DAW-002, RQ-STA-010
bool SoundChoice::holds(int number) const noexcept
{
    return described->sysexNumber == number || (extension != nullptr && extension->sysexNumber == number);
}

// RQ-DAW-001, RQ-DAW-002, RQ-STA-009, DEC-STA-012
std::vector<SoundChoice> soundChoices(const jx10::ParameterSet& descriptions)
{
    std::vector<SoundChoice> found;
    for (const auto target : {Target::toneA, Target::toneB, Target::patch})
        for (const auto& parameter : descriptions.parameters())
            if (parameter.level == levelOf(target) && !parameter.isExtension() && !parameter.id.ends_with(toneNumberSuffix))
                found.push_back({target, &parameter, descriptions.extensionOf(parameter)});
    return found;
}

} // namespace superjx::editor
