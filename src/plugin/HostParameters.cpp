// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/HostParameters.hpp"

#include <algorithm>
#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace superjx::plugin
{

namespace
{

using editor::Target;
using jx10::Level;
using jx10::Parameter;

/// Version of the plugin in which these parameters came, for the Audio Unit format (DEC-DAW-004). Later ones get a higher number.
constexpr int firstVersion = 1;
/// End of the identifiers of the parameters that select another Tone of the memory (RQ-DAW-002).
constexpr std::string_view toneNumberSuffix = "toneNumber";
/// Choice whose steps are the key modes, in their order (RQ-DAW-002).
constexpr std::string_view keyModeId = "patch.common.keyMode";
/// Time during which the host can give back a value that it was given (RQ-DAW-005, DEC-DAW-010).
constexpr std::chrono::seconds echoTime{1};

/// Tells whether the present thread is giving a value to the host, which is then not a change made by the host (RQ-DAW-005).
thread_local bool isGiving = false;
/// Characters of a whole number (RQ-DAW-001).
constexpr auto numberCharacters = "+-0123456789";

/// Told of the new position of a parameter, on the thread of the host (RQ-DAW-004).
using Moved = std::function<void(int)>;

/// Text of a description, in UTF-8 (RQ-DAW-001).
juce::String toJuce(const std::string& text)
{
    return juce::String::fromUTF8(text.c_str());
}

/// Continuous parameter, whose values have the texts of the JX-10 (RQ-DAW-001, RQ-PRM-006, DEC-DAW-003).
class ContinuousParameter final : public juce::AudioParameterInt
{
public:
    // RQ-DAW-001, DEC-DAW-003, DEC-DAW-004
    ContinuousParameter(const juce::ParameterID& identifier, const juce::String& name, const Parameter& parameter, Moved whenMoved)
        : AudioParameterInt(identifier, name, parameter.minimum, parameter.maximum, parameter.initial,
                            juce::AudioParameterIntAttributes().withStringFromValueFunction(
                                [&parameter](int raw, int) { return toJuce(parameter.displayText(raw)); })),
          described(parameter), moved(std::move(whenMoved))
    {
    }

    // RQ-DAW-001: several values can have the same text; the first one is taken. A text that none has changes nothing.
    float getValueForText(const juce::String& text) const override
    {
        const auto typed = text.trim();
        const bool isNumber = typed.isNotEmpty() && typed.containsOnly(numberCharacters);
        for (int raw = described.minimum; raw <= described.maximum; ++raw)
        {
            const auto shown = toJuce(described.displayText(raw));
            if (shown.equalsIgnoreCase(typed)
                || (isNumber && !described.scale.isNote && shown.getIntValue() == typed.getIntValue()))
                return convertTo0to1(static_cast<float>(raw));
        }
        return convertTo0to1(static_cast<float>(get()));
    }

private:
    // RQ-DAW-004, RQ-DAW-014
    void valueChanged(int raw) override { moved(raw - described.minimum); }

    const Parameter& described;
    const Moved moved;
};

/// Parameter with steps (RQ-DAW-001, DEC-DAW-003).
class SteppedParameter final : public juce::AudioParameterChoice
{
public:
    // RQ-DAW-001, DEC-DAW-003, DEC-DAW-004
    SteppedParameter(const juce::ParameterID& identifier, const juce::String& name, const juce::StringArray& steps, int initial,
                     Moved whenMoved)
        : AudioParameterChoice(identifier, name, steps, initial), moved(std::move(whenMoved))
    {
    }

    // RQ-DAW-001: a text that no step has changes nothing.
    float getValueForText(const juce::String& text) const override
    {
        const int step = choices.indexOf(text.trim(), true);
        return convertTo0to1(static_cast<float>(step < 0 ? getIndex() : step));
    }

private:
    // RQ-DAW-004, RQ-DAW-014
    void valueChanged(int step) override { moved(step); }

    const Moved moved;
};

/// Names of the steps in the order of what they show, then those of the extension: its first step means that the other
/// parameter decides (RQ-DAW-002, DEC-PRM-003).
juce::StringArray stepNames(const Parameter& parameter, const Parameter* extension)
{
    juce::StringArray names;
    for (const int value : parameter.stepValuesInOrder())
        names.add(toJuce(parameter.displayText(value)));
    if (extension != nullptr)
        for (std::size_t step = 1; step < extension->steps.size(); ++step)
            names.add(toJuce(extension->steps[step].label));
    return names;
}

/// Position of the step that a raw value belongs to (RQ-DAW-005, RQ-PRM-004).
int stepPosition(const Parameter& parameter, int raw)
{
    const auto values = parameter.stepValuesInOrder();
    return static_cast<int>(std::ranges::find(values, parameter.steps[parameter.stepAt(raw)].value) - values.begin());
}

/// Parameter of the host for one of a target (RQ-DAW-001, RQ-DAW-002, DEC-DAW-003, DEC-DAW-004).
std::unique_ptr<juce::RangedAudioParameter> hostedParameter(Target target, const Parameter& parameter, const Parameter* extension,
                                                            Moved moved)
{
    juce::String identifierStart;
    juce::String nameStart;
    if (target != Target::patch)
    {
        identifierStart = target == Target::toneA ? "a." : "b.";
        nameStart = target == Target::toneA ? "A " : "B ";
    }
    const juce::ParameterID identifier{identifierStart + toJuce(parameter.id), firstVersion};
    const auto name = nameStart + toJuce(parameter.name);
    if (parameter.steps.empty())
        return std::make_unique<ContinuousParameter>(identifier, name, parameter, std::move(moved));
    return std::make_unique<SteppedParameter>(identifier, name, stepNames(parameter, extension),
                                              stepPosition(parameter, parameter.initial), std::move(moved));
}

/// Parameters of the descriptions that the host gets, in their order (RQ-DAW-001, RQ-DAW-002).
std::vector<HostParameter> describedParameters(const jx10::ParameterSet& descriptions)
{
    std::vector<HostParameter> found;
    for (const auto target : {Target::toneA, Target::toneB, Target::patch})
        for (const auto& parameter : descriptions.parameters())
            if (parameter.level == editor::levelOf(target) && !parameter.isExtension()
                && !parameter.id.ends_with(toneNumberSuffix))
                found.push_back({target, &parameter, descriptions.extensionOf(parameter), nullptr});
    return found;
}

/// Change of the sound for a position of a parameter (RQ-DAW-002, RQ-DAW-004). A choice spread over two parameters is a key
/// mode, or a bend range whose steps show the semitones.
editor::HostChange changeOf(const HostParameter& parameter, int position)
{
    const auto& described = *parameter.described;
    if (parameter.extension != nullptr)
    {
        if (described.id == keyModeId)
            return static_cast<editor::KeyMode>(position);
        return editor::BendRange{stepNames(described, parameter.extension)[position].getIntValue()};
    }
    const editor::ParameterId identifier{parameter.target, described.sysexNumber};
    if (described.steps.empty())
        return editor::HostValue{identifier, described.minimum + position};
    return editor::HostValue{identifier, described.stepValuesInOrder()[static_cast<std::size_t>(position)]};
}

/// Position of the present value of the sound (RQ-DAW-005, RQ-DAW-002). An extension that is unknown decides nothing.
int positionOf(const HostParameter& parameter, const editor::EditorSession& session)
{
    const auto valueOf = [&](const Parameter& described)
    { return session.value({parameter.target, described.sysexNumber}).value_or(described.initial); };
    const auto& described = *parameter.described;
    if (parameter.extension != nullptr)
        if (const int step = stepPosition(*parameter.extension, valueOf(*parameter.extension)); step > 0)
            return static_cast<int>(described.steps.size()) - 1 + step;
    const int raw = valueOf(described);
    if (described.steps.empty())
        return std::clamp(raw, described.minimum, described.maximum) - described.minimum;
    return stepPosition(described, raw);
}

/// Position that the host reads, which can be an echo (RQ-DAW-005).
int shownPosition(const juce::RangedAudioParameter& hosted)
{
    return juce::roundToInt(hosted.getValue() * static_cast<float>(hosted.getNumSteps() - 1));
}

/// Tells whether a parameter holds this number of its target (RQ-DAW-005, RQ-DAW-002).
bool holds(const HostParameter& parameter, int number)
{
    return parameter.described->sysexNumber == number
           || (parameter.extension != nullptr && parameter.extension->sysexNumber == number);
}

} // namespace

// RQ-DAW-001, RQ-DAW-002, RQ-DAW-004, RQ-DAW-005, DEC-DAW-003, DEC-DAW-005
HostParameters::HostParameters(const jx10::ParameterSet& descriptions, juce::AudioProcessor& processor,
                               std::function<midi::TimePoint()> clock)
    : parameters(describedParameters(descriptions)), mailbox(parameters.size()), now(std::move(clock)), exchanges(parameters.size())
{
    for (std::size_t index = 0; index < parameters.size(); ++index)
    {
        auto& parameter = parameters[index];
        auto hosted = hostedParameter(parameter.target, *parameter.described, parameter.extension,
                                      [this, index](int position)
                                      {
                                          if (!isGiving)
                                              mailbox.put(index, position);
                                      });
        parameter.hosted = hosted.get();
        exchanges[index].position = shownPosition(*hosted);
        processor.addParameter(hosted.release());
    }
}

// RQ-DAW-001
const std::vector<HostParameter>& HostParameters::all() const noexcept
{
    return parameters;
}

// RQ-DAW-004, RQ-DAW-005, DEC-DAW-005, DEC-DAW-010: what is too old is dropped after the reading only, since an echo that waited
// for this reading may have come long before
std::vector<editor::HostChange> HostParameters::take()
{
    std::vector<editor::HostChange> changes;
    const auto oldest = now() - echoTime;
    const std::lock_guard lock(mutex);
    for (std::size_t index = 0; index < parameters.size(); ++index)
    {
        auto& exchange = exchanges[index];
        if (const auto position = mailbox.take(index); position && !takeEcho(exchange, *position))
        {
            exchange.position = *position;
            changes.push_back(changeOf(parameters[index], *position));
        }
        std::erase_if(exchange.given, [oldest](const Given& given) { return given.at < oldest; });
    }
    return changes;
}

// RQ-DAW-005, RQ-MID-008, DEC-DAW-010
bool HostParameters::report(const editor::SoundChange& change, const editor::EditorSession& session)
{
    if (change.origin == editor::Origin::host)
        return true;
    std::vector<int> untold = change.numbers;
    for (std::size_t index = 0; index < parameters.size(); ++index)
    {
        const auto& parameter = parameters[index];
        const auto isHeld = [&parameter](int number) { return holds(parameter, number); };
        if (parameter.target == change.target && std::ranges::any_of(change.numbers, isHeld)
            && give(index, positionOf(parameter, session), change.origin))
            std::erase_if(untold, isHeld);
    }
    return untold.empty();
}

// RQ-DAW-005, DEC-DAW-010: the values given before the one that comes back will not come any more
bool HostParameters::takeEcho(Exchange& exchange, int position)
{
    const auto found = std::ranges::find(exchange.given, position, &Given::position);
    if (found == exchange.given.end())
        return false;
    exchange.given.erase(exchange.given.begin(), found + 1);
    return true;
}

// RQ-DAW-005, RQ-DAW-006, DEC-DAW-010: false if the host already has this position. After a project, an echo must not stay, since
// the host reads all the values. The host is called without the lock.
bool HostParameters::give(std::size_t index, int position, editor::Origin origin)
{
    auto& hosted = *parameters[index].hosted;
    const bool isEchoShown = origin == editor::Origin::project && shownPosition(hosted) != position;
    {
        const std::lock_guard lock(mutex);
        auto& exchange = exchanges[index];
        if (exchange.position == position && !isEchoShown)
            return false;
        exchange.position = position;
        exchange.given.push_back({position, now()});
    }
    const juce::ScopedValueSetter<bool> giving{isGiving, true};
    hosted.beginChangeGesture();
    hosted.setValueNotifyingHost(static_cast<float>(position) / static_cast<float>(hosted.getNumSteps() - 1));
    hosted.endChangeGesture();
    return true;
}

} // namespace superjx::plugin
