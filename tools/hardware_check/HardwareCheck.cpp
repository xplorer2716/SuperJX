// SPDX-License-Identifier: AGPL-3.0-or-later
#include "hardware_check/HardwareCheck.hpp"

#include "editor/Encoder.hpp"
#include "hardware_check/Describe.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>

namespace superjx::hardware_check
{

namespace
{

constexpr auto cutoffId = "tone.vcf.cutoff";

// Clearly different values: closed, open, half open
constexpr std::array cutoffValues{0, 127, 64};

// Controllers that can hold the value of an NRPN change (RQ-MID-003). The editing session uses the first one.
constexpr int dataEntryController = 6;
constexpr int dataEntryLsbController = 38;

/// Time given to the user to hear each value.
constexpr std::chrono::milliseconds listeningPause{1500};
/// A SysEx sending can be blocked for several seconds on Windows (ADR-MID-001).
constexpr std::chrono::seconds leavingLimit{10};
/// Time between two looks at the keyboard and at the messages.
constexpr std::chrono::milliseconds loopTurn{20};

constexpr int untilEnter = 0;
constexpr int longestListening = 600;

// Whole Patches (RQ-SYX-004, RQ-PAT-004). Without 33H and 34H, the values of 17H and 18H mean 2 semitones and Dual; with them,
// 12 semitones and X-Fade (FACT-VEC-218, FACT-VEC-219, FACT-VEC-246).
constexpr auto bendRangeId = "patch.common.bendRange";
constexpr auto keyModeId = "patch.common.keyMode";
constexpr auto keyModeExtensionId = "patch.common.keyModeExtension";
constexpr auto bendRangeExtensionId = "patch.common.bendRangeExtension";
constexpr std::uint8_t twoSemitones = 0;
constexpr std::uint8_t dualMode = 0;
constexpr std::uint8_t xFadeMode = 1;
constexpr std::uint8_t twelveSemitones = 1;
constexpr std::size_t patchNameSize = 18;

/// Time for a Patch that was just chosen on the JX-10 to arrive.
constexpr std::chrono::seconds arrivalLimit{1};

// Answers to the question on the key mode, and names of the modes
constexpr int firstKeyModeAnswer = 1;
constexpr std::array<std::string_view, 3> keyModeAnswers{"DUAL", "X-FADE", "another one"};
constexpr int xFadeAnswer = 2;
constexpr int lowestBenderRange = 2;
constexpr int highestBenderRange = 12;

constexpr std::string_view stopAnswer = "q";
constexpr auto separatorLine = "------------------------------------------------------------";

/// Answer without the spaces around it, in small letters (RQ-MID-001).
std::string normalised(std::string_view answer)
{
    constexpr std::string_view spaces = " \t";
    const auto first = answer.find_first_not_of(spaces);
    if (first == std::string_view::npos)
        return {};
    std::string text(answer.substr(first, answer.find_last_not_of(spaces) - first + 1));
    for (auto& character : text)
        if (character >= 'A' && character <= 'Z')
            character = static_cast<char>(character - 'A' + 'a');
    return text;
}

/// Whole number between two limits, or nothing (RQ-MID-001).
std::optional<int> numberIn(const std::string& text, int lowest, int highest)
{
    int number = 0;
    const auto* const end = text.data() + text.size();
    const auto [stop, error] = std::from_chars(text.data(), end, number);
    if (error != std::errc{} || stop != end || number < lowest || number > highest)
        return std::nullopt;
    return number;
}

/// Name of an NRPN way (RQ-MID-003).
std::string textOf(const NrpnVariant& variant)
{
    return "controller " + std::to_string(variant.valueController) + " on channel " + std::to_string(variant.channel);
}

/// Name of a port, if one was chosen (RQ-MID-001).
std::string textOf(const std::optional<midi::PortInfo>& port)
{
    return port ? port->name : "none";
}

/// What a port failure means for the user (RQ-MID-010).
std::string textOf(editor::PortDirection direction, const midi::PortFailure& failure)
{
    const std::string side = direction == editor::PortDirection::input ? "input" : "output";
    const auto start = "The " + side + " \"" + (failure.port.name.empty() ? failure.port.identifier : failure.port.name) + "\" ";
    switch (failure.reason)
    {
        case midi::FailureReason::notFound: return start + "cannot be opened: it has left the list.";
        case midi::FailureReason::refused: return start + "cannot be opened: another program may use it.";
        case midi::FailureReason::alreadyUsed: return start + "cannot be opened: it is already open.";
        case midi::FailureReason::disconnected: break;
    }
    return start + "has been disconnected.";
}

/// First words of the line of a message, all of the same width (RQ-MID-007).
std::string_view textOf(Event event)
{
    switch (event)
    {
        case Event::sending: return "sent      ";
        case Event::sendingFailed: return "not sent  ";
        case Event::received: break;
    }
    return "received  ";
}

/// Number of data bytes of a whole Patch, for the user (RQ-SYX-004).
std::string sizeText(std::size_t dataSize)
{
    return "Patch of " + std::to_string(dataSize) + " data bytes";
}

/// Name of a whole Patch, without the spaces around it (RQ-SYX-004).
std::string patchNameOf(const jx10::SoundMessage& patch)
{
    const std::string name(patch.data.begin(), patch.data.begin() + patchNameSize);
    const auto first = name.find_first_not_of(' ');
    return first == std::string::npos ? std::string() : name.substr(first, name.find_last_not_of(' ') - first + 1);
}

/// Name of the test Patch of this size, which the display of the JX-10 must show (RQ-SYX-004).
std::string testNameOf(std::size_t dataSize)
{
    return "SUPERJX TEST " + std::to_string(dataSize);
}

/// Result of a step for the user (RQ-MID-002, RQ-MID-003).
std::string_view textOf(bool isHeard)
{
    return isHeard ? "change heard" : "no change heard";
}

} // namespace

/// Thrown to leave the steps from any depth, and caught by run() only (RQ-MID-010).
struct HardwareCheck::Stop
{
    Ending ending;
};

// RQ-MID-003
std::vector<NrpnVariant> nrpnVariants(const Channels& channels)
{
    std::vector<NrpnVariant> variants;
    for (const int channel : {channels.control, channels.upper, channels.lower})
        for (const int controller : {dataEntryController, dataEntryLsbController})
            if (const NrpnVariant variant{channel, controller}; std::ranges::find(variants, variant) == variants.end())
                variants.push_back(variant);
    return variants;
}

// RQ-MID-001, RQ-MID-010, DEC-MID-006: the request of a dispatch is only noted, since the loop of the check looks at it
HardwareCheck::HardwareCheck(const jx10::ParameterSet& parameterDescriptions, midi::Ports& systemPorts, Terminal& userTerminal,
                             MessageLoop& messageLoop, std::ostream& reportStream, const std::string& date)
    : descriptions(parameterDescriptions),
      cutoff(*parameterDescriptions.find(cutoffId)),
      terminal(userTerminal),
      loop(messageLoop),
      report(reportStream),
      start(messageLoop.now()),
      journal([&messageLoop] { return messageLoop.now(); }),
      ports(systemPorts, journal),
      session(parameterDescriptions, ports, *this, [this] { isDispatchRequested = true; })
{
    write(start, "SuperJX, check on a real JX-10, " + date + ". The times are in seconds from here.");
}

// RQ-MID-001 to RQ-MID-003, RQ-MID-007, RQ-MID-010, RQ-SYX-004
Ending HardwareCheck::run()
{
    auto ending = Ending::complete;
    try
    {
        introduce();
        openPorts();
        if (askYesOrNo("Check the LPF cutoff, by SysEx then by NRPN?"))
        {
            checkTone(editor::Target::toneA);
            if (askYesOrNo("Check Tone B too?"))
                checkTone(editor::Target::toneB);
        }
        checkPatches();
        listen();
    }
    catch (const Stop& stop)
    {
        ending = stop.ending;
    }
    conclude(ending);
    return ending;
}

// RQ-MID-007: the check hears the answer of the user, and the journal has the messages
void HardwareCheck::soundChanged(const editor::SoundChange&) {}

// RQ-MID-010: called by the session or by the list of ports, which no exception may cross
void HardwareCheck::portFailed(editor::PortDirection direction, const midi::PortFailure& failure)
{
    if (!failureText)
        failureText = textOf(direction, failure);
}

// RQ-MID-002, RQ-MID-003, RQ-MID-007: menus of FACT-VEC-157, FACT-VEC-158, FACT-VEC-336 and FACT-VEC-341
void HardwareCheck::introduce()
{
    say("This program checks the MIDI exchange of SuperJX with a real JX-10.");
    say("It moves the LPF cutoff of the Tones, then sends whole Patches: each part only if you agree.");
    say("The changes are temporary: do not press WRITE on the JX-10 during the check, or they will be stored.");
    say("On the JX-10, look at these MIDI menus first:");
    say("  15, 13, 14  CONTROL CHANNEL, UPPER CHANNEL, LOWER CHANNEL: you will be asked for them.");
    say("  21 SYSTEM EXCLUSIVE: ON, to receive and to send.");
    say("  22 SYSEX APR: ON, to receive and to send whole sounds.");
    say("  23 SYSEX IPR and 17 TONE CC: may matter too, but the manual does not give their values.");
    say("Type q to stop, at any question.");
}

// RQ-MID-001, RQ-MID-010
void HardwareCheck::openPorts()
{
    input = askPort("input", ports.inputs(), true);
    output = askPort("output", ports.outputs(), false);
    chooseChannels();
    if (input)
        session.chooseInput(input->identifier);
    stopIfFailed();
    session.chooseOutput(output->identifier);
    stopIfFailed();
    say("The ports are open.");
}

// RQ-MID-001, FACT-VEC-155, FACT-VEC-158, FACT-VEC-161: no default value, since no document gives the control channel
void HardwareCheck::chooseChannels()
{
    const auto askChannel = [this](const std::string& menu)
    { return askNumber(menu + " of the JX-10, from 1 to 16:", editor::lowestChannel, editor::highestChannel); };
    Channels chosen;
    chosen.control = askChannel("15 CONTROL CHANNEL");
    chosen.upper = askChannel("13 UPPER CHANNEL");
    chosen.lower = askChannel("14 LOWER CHANNEL");
    static_cast<void>(session.chooseChannel(chosen.control)); // Never refused, since the question has the same limits
    channels = chosen;
}

// RQ-MID-002
void HardwareCheck::checkTone(editor::Target target)
{
    auto& result = results.emplace_back(ToneResult{target, {}, {}, {}});
    const auto name = nameOf(target);
    say(separatorLine);
    say("Choose a Patch that plays " + name + ", with a bright sound that lasts.");
    static_cast<void>(ask("Hold a note, or play it again and again. Press Enter when you hear it."));

    session.chooseTransport(editor::Transport::sysEx);
    constexpr std::size_t oneMessage = 1;
    result.isSysExHeard = isHeard(name + ", by SysEx on channel " + std::to_string(channels->control),
                                  [&](int value) { sendBySession({target, cutoff.sysexNumber}, value, oneMessage); });
    checkNrpn(result);
}

// RQ-MID-002, RQ-MID-003: the first way is the one of the session, the others go straight to the output
void HardwareCheck::checkNrpn(ToneResult& result)
{
    const auto variants = nrpnVariants(*channels);
    say("Now the same by NRPN, which no document describes completely: up to " + std::to_string(variants.size()) + " ways are tried.");
    // FACT-NRS-008, FACT-NRS-038
    say("Controllers " + std::to_string(dataEntryController) + " and " + std::to_string(dataEntryLsbController)
        + " alone are also DCO 2 Wave and Env 1 Sustain: answer y only if the cutoff itself moves.");
    const auto& assumed = variants.front();
    session.chooseTransport(editor::Transport::nrpn);
    const auto sendAssumed = [&](int value)
    { sendBySession({result.target, cutoff.sysexNumber}, value, nrpnMessages(result.target, assumed, value).size()); };
    if (tryVariant(result, assumed, sendAssumed))
        return;

    withOutput(
        [&](const SendMessage& send)
        {
            for (std::size_t i = 1; i < variants.size() && !result.heardVariant; ++i)
            {
                const auto sendVariant = [&](int value)
                {
                    for (const auto& message : nrpnMessages(result.target, variants[i], value))
                        send(message);
                };
                static_cast<void>(tryVariant(result, variants[i], sendVariant)); // Kept in the result
            }
        });
    if (!result.heardVariant)
        say("No NRPN way was heard.");
}

// RQ-MID-003
bool HardwareCheck::tryVariant(ToneResult& result, const NrpnVariant& variant, const SendValue& send)
{
    result.triedVariants.push_back(variant);
    if (!isHeard(nameOf(result.target) + ", by NRPN with the value in " + textOf(variant), send))
        return false;
    result.heardVariant = variant;
    say("NRPN works with the value in " + textOf(variant) + ".");
    return true;
}

// RQ-SYX-004, RQ-SYX-005, RQ-PAT-004: the first message sets X-Fade and 12 semitones, so that the second one, without 33H and
// 34H, shows whether the JX-10 keeps the values that it does not receive. The memory is safe: a received Patch is only edited
// (FACT-VEC-064, FACT-VEC-112).
void HardwareCheck::checkPatches()
{
    say(separatorLine);
    if (!input)
    {
        say("The sending of whole Patches needs an input: it is left out.");
        return;
    }
    if (!askYesOrNo("Check the sending of whole Patches?"))
        return;
    say("Two changed copies of a Patch are sent, then its number, to come back to it. Nothing is stored, unless you press WRITE.");
    say("For more safety, set the memory PROTECT switch of the rear panel to ON.");
    if (!receivePatch())
        return;

    // Kept here, since the JX-10 can send another Patch during the step
    const auto program = *receivedProgram;
    const auto patchName = patchNameOf(*receivedPatch);
    auto large = *receivedPatch;
    large.data.resize(jx10::soundSize(jx10::Level::patch));
    const auto valueOf = [&](std::string_view identifier) -> std::uint8_t&
    { return large.data[static_cast<std::size_t>(descriptions.find(identifier)->sysexNumber)]; };
    valueOf(bendRangeId) = twoSemitones;
    valueOf(keyModeId) = dualMode;
    valueOf(keyModeExtensionId) = xFadeMode;
    valueOf(bendRangeExtensionId) = twelveSemitones;
    auto small = large;
    small.data.resize(jx10::documentedPatchSize);

    withOutput(
        [&](const SendMessage& send)
        {
            const auto result = checkPatch(send, large);
            if (!result.isNameShown || result.keyModeAnswer != xFadeAnswer || result.benderRange != highestBenderRange)
                static_cast<void>(ask("For the next sending, set 17 KEY MODE to X-FADE and 16 BENDER RANGE to 12 on the JX-10. "
                                      "Press Enter then."));
            static_cast<void>(checkPatch(send, small)); // Kept in the results
            checkProgramNumber(send, program, patchName);
        });
}

// RQ-SYX-004, FACT-HWT-005: the JX-10 sends its number and its values when a Patch is chosen. False if the user gives up.
bool HardwareCheck::receivePatch()
{
    do
    {
        receivedPatch.reset();
        receivedProgram.reset();
        say("Choose a Patch on the JX-10 now, another one than the present one, so that the JX-10 sends it.");
        static_cast<void>(ask("Press Enter when it is chosen."));
        if (waitUntil([this] { return receivedPatch && receivedProgram; }, arrivalLimit))
        {
            say("Received: \"" + patchNameOf(*receivedPatch) + "\", " + std::to_string(receivedPatch->data.size()) + " data bytes.");
            return true;
        }
        say("No whole Patch was received on the control channel. Look at the menus 21 and 22 of the JX-10.");
    } while (askYesOrNo("Try again?"));
    return false;
}

// RQ-SYX-004, RQ-PAT-004: factors of FACT-VEC-067
HardwareCheck::PatchResult HardwareCheck::checkPatch(const SendMessage& send, const jx10::SoundMessage& patch)
{
    const auto dataSize = patch.data.size();
    const auto name = testNameOf(dataSize);
    auto message = patch;
    std::fill_n(message.data.begin(), patchNameSize, static_cast<std::uint8_t>(' '));
    std::ranges::copy(name, message.data.begin());

    say(sizeText(dataSize) + ":");
    static_cast<void>(ask("Press Enter when the display shows the name of a Patch, not a parameter: the message leaves then."));
    send(jx10::encode(message));

    PatchResult result{.dataSize = dataSize};
    result.isNameShown = askYesOrNo("Does the display show the name \"" + name + "\"?");
    say("Now press PATCH in the EDIT section, and call the parameters 17 and 16 without changing them.");
    std::string choices;
    for (int answer = firstKeyModeAnswer; const auto mode : keyModeAnswers)
        choices += (choices.empty() ? "" : ", ") + std::to_string(answer++) + " = " + std::string(mode);
    result.keyModeAnswer = askNumber("17 KEY MODE shown (" + choices + "):", firstKeyModeAnswer, static_cast<int>(keyModeAnswers.size()));
    result.benderRange = askNumber("16 BENDER RANGE shown, in semitones:", lowestBenderRange, highestBenderRange);
    patchResults.push_back(result);
    return result;
}

// RQ-SYX-005
void HardwareCheck::checkProgramNumber(const SendMessage& send, const jx10::ProgramMessage& program, const std::string& patchName)
{
    say("Number of the first Patch, to come back to it:");
    static_cast<void>(ask("Press Enter when the display shows the name of a Patch, not a parameter: the message leaves then."));
    send(jx10::encode(program));
    isProgramFollowed = askYesOrNo("Does the display show the name \"" + patchName + "\" again?");
}

// RQ-MID-007
void HardwareCheck::listen()
{
    say(separatorLine);
    if (!input)
    {
        say("There is nothing to listen to: no input was chosen.");
        return;
    }
    if (!askYesOrNo("Listen to the JX-10 now, while you move the controls of its front panel?"))
        return;
    const int seconds = askNumber("How many seconds, up to " + std::to_string(longestListening) + "? 0 = until you press Enter:",
                                  untilEnter, longestListening);
    say("Listening. Move one control at a time. Press Enter to end.");
    isListening = true;
    const auto end = seconds == untilEnter ? std::nullopt : std::optional(loop.now() + std::chrono::seconds(seconds));
    const auto line = waitForLine(end);
    isListening = false;
    if (line && normalised(*line) == stopAnswer)
        throw Stop{Ending::stoppedByUser};
    say("End of the listening.");
}

// RQ-MID-010
void HardwareCheck::conclude(Ending ending)
{
    say(separatorLine);
    if (failureText)
        say(*failureText);
    say("SUMMARY");
    switch (ending)
    {
        case Ending::complete: say("The check is complete."); break;
        case Ending::stoppedByUser: say("The check was stopped by the user."); break;
        case Ending::portFailure: say("The check was stopped by a failure of a MIDI port."); break;
    }
    say("Input: " + textOf(input));
    say("Output: " + textOf(output));
    if (channels)
        say("Channels: control " + std::to_string(channels->control) + ", Upper " + std::to_string(channels->upper) + ", Lower "
            + std::to_string(channels->lower));
    for (const auto& result : results)
    {
        const auto name = nameOf(result.target);
        say(name + ", SysEx: " + (result.isSysExHeard ? std::string(textOf(*result.isSysExHeard)) : "not answered"));
        if (result.heardVariant)
            say(name + ", NRPN: " + std::string(textOf(true)) + " with the value in " + textOf(*result.heardVariant));
        else if (result.triedVariants.empty())
            say(name + ", NRPN: not tried");
        else
        {
            std::string tried;
            for (const auto& variant : result.triedVariants)
                tried += (tried.empty() ? "" : "; ") + textOf(variant);
            say(name + ", NRPN: " + std::string(textOf(false)) + ", tried: " + tried);
        }
    }
    for (const auto& result : patchResults)
        say(sizeText(result.dataSize) + ": name " + (result.isNameShown ? "shown" : "not shown") + ", key mode "
            + std::string(keyModeAnswers[static_cast<std::size_t>(result.keyModeAnswer - firstKeyModeAnswer)]) + ", bender range "
            + std::to_string(result.benderRange));
    if (isProgramFollowed)
        say("Program number of 10 bytes: " + std::string(*isProgramFollowed ? "followed" : "not followed"));
    say("Received: " + std::to_string(receivedCount) + " messages, of which " + std::to_string(possibleRepetitionCount)
        + " possible repetitions (at most " + std::to_string(repetitionWindow.count()) + " ms after a sending)");
    say("To restore the sound, choose the Patch again on the JX-10, without WRITE.");
    say("SuperJX does not know the sound that the JX-10 had before, so it cannot restore it.");
}

// RQ-MID-002, RQ-MID-003
bool HardwareCheck::isHeard(const std::string& way, const SendValue& send)
{
    say(way + ":");
    for (const int value : cutoffValues)
    {
        say("  " + valueText(cutoff, value));
        send(value);
        static_cast<void>(waitUntil([] { return false; }, listeningPause));
    }
    return askYesOrNo("Did the sound become dark, then bright, then in between?");
}

// RQ-MID-010, DEC-MID-002: sends straight to the output, which the session closes before, since an output is never opened twice
void HardwareCheck::withOutput(const std::function<void(const SendMessage&)>& work)
{
    session.closeOutput();
    {
        auto opened = ports.openOutput(output->identifier);
        if (const auto* failure = std::get_if<midi::PortFailure>(&opened))
            portFailed(editor::PortDirection::output, *failure);
        stopIfFailed();
        auto& port = *std::get<std::unique_ptr<midi::OutputPort>>(opened);
        work(
            [&](const midi::Bytes& message)
            {
                if (port.send(message))
                    return;
                portFailed(editor::PortDirection::output, {*output, midi::FailureReason::disconnected});
                stopIfFailed();
            });
    }
    session.chooseOutput(output->identifier);
    stopIfFailed();
}

// RQ-MID-002, RQ-MID-006, RQ-MID-010: the next value would replace this one if it had not left
void HardwareCheck::sendBySession(editor::ParameterId parameter, int value, std::size_t messageCount)
{
    const auto expected = journal.leftCount() + messageCount;
    const bool isAccepted = session.change(parameter, value, editor::Origin::user);
    if (isAccepted && waitUntil([&] { return journal.leftCount() >= expected; }, leavingLimit))
        return;
    failureText = "The message has not left by the output \"" + output->name + "\".";
    throw Stop{Ending::portFailure};
}

// RQ-MID-003: messages of the session, except for the controller of the value and the channel
std::vector<midi::Bytes> HardwareCheck::nrpnMessages(editor::Target target, const NrpnVariant& variant, int value) const
{
    constexpr std::size_t controllerPlace = 1;
    auto messages = editor::NrpnEncoder(descriptions)
                        .encode({target, cutoff.sysexNumber}, value, variant.channel - editor::lowestChannel);
    messages.back()[controllerPlace] = static_cast<std::uint8_t>(variant.valueController);
    return messages;
}

// RQ-MID-010
std::string HardwareCheck::ask(const std::string& question)
{
    say(question);
    const auto answer = normalised(waitForLine(std::nullopt).value());
    write(loop.now(), "Answer: " + answer);
    if (answer == stopAnswer)
        throw Stop{Ending::stoppedByUser};
    return answer;
}

// RQ-MID-002, RQ-MID-003
bool HardwareCheck::askYesOrNo(const std::string& question)
{
    while (true)
    {
        const auto answer = ask(question + " (y/n)");
        if (answer == "y" || answer == "yes")
            return true;
        if (answer == "n" || answer == "no")
            return false;
        say("Please type y or n.");
    }
}

// RQ-MID-001
int HardwareCheck::askNumber(const std::string& question, int lowest, int highest)
{
    while (true)
    {
        if (const auto number = numberIn(ask(question), lowest, highest))
            return *number;
        say("Please type a number from " + std::to_string(lowest) + " to " + std::to_string(highest) + ".");
    }
}

// RQ-MID-001, RQ-MID-010
std::optional<midi::PortInfo> HardwareCheck::askPort(const std::string& kind, const std::vector<midi::PortInfo>& list, bool canBeNone)
{
    constexpr int none = 0;
    constexpr int firstPort = 1;
    say("MIDI " + kind + "s of this computer:");
    if (canBeNone)
        say("  " + std::to_string(none) + ". none");
    for (int number = firstPort; const auto& port : list)
        say("  " + std::to_string(number++) + ". " + port.name);
    if (list.empty() && !canBeNone)
    {
        failureText = "There is no MIDI " + kind + " on this computer.";
        throw Stop{Ending::portFailure};
    }
    const int number = askNumber("Number of the MIDI " + kind + ":", canBeNone ? none : firstPort, static_cast<int>(list.size()));
    if (number == none)
        return std::nullopt;
    return list[static_cast<std::size_t>(number - firstPort)];
}

// RQ-MID-010
void HardwareCheck::stopIfFailed() const
{
    if (failureText)
        throw Stop{Ending::portFailure};
}

// RQ-MID-007, RQ-MID-010, DEC-MID-006: one turn of the message thread, with the work that the session has asked for
void HardwareCheck::letWork()
{
    loop.run(loopTurn);
    if (isDispatchRequested.exchange(false))
        session.dispatch();
    writeMessages();
    stopIfFailed();
}

// RQ-MID-010, DEC-MID-006
bool HardwareCheck::waitUntil(const std::function<bool()>& isDone, midi::Duration limit)
{
    const auto end = loop.now() + limit;
    while (!isDone())
    {
        if (loop.now() >= end)
            return false;
        letWork();
    }
    return true;
}

// RQ-MID-010, DEC-MID-006: gives nothing at the end of the time only. The closing is read before the line, which could
// otherwise come between both.
std::optional<std::string> HardwareCheck::waitForLine(std::optional<midi::TimePoint> end)
{
    while (!end || loop.now() < *end)
    {
        const bool isLast = terminal.isClosed();
        if (auto line = terminal.takeLine())
            return line;
        if (isLast)
            throw Stop{Ending::stoppedByUser};
        letWork();
    }
    return std::nullopt;
}

// RQ-MID-010: the messages that came before this line are written first
void HardwareCheck::say(const std::string& text)
{
    writeMessages();
    terminal.show(text);
    write(loop.now(), text);
}

// RQ-MID-010: written to the disk at once, for the case where the program is closed
void HardwareCheck::write(midi::TimePoint time, const std::string& text)
{
    const std::chrono::duration<double> elapsed = time - start;
    std::array<char, 32> prefix{};
    std::snprintf(prefix.data(), prefix.size(), "[%9.3f] ", elapsed.count());
    report << prefix.data() << text << std::endl;
}

// RQ-SYX-004, RQ-SYX-005, FACT-HWT-005: last Patch that the JX-10 has sent on its control channel, with its number
void HardwareCheck::keepPatch(const midi::Bytes& bytes)
{
    const auto decoded = jx10::decode(bytes);
    const auto* message = std::get_if<jx10::Message>(&decoded);
    if (message == nullptr || !channels)
        return;
    const auto isWanted = [this](const jx10::Address& address)
    { return address.level == jx10::Level::patch && address.channel == channels->control - editor::lowestChannel; };
    if (const auto* patch = std::get_if<jx10::SoundMessage>(message); patch != nullptr && isWanted(patch->address))
        receivedPatch = *patch;
    if (const auto* program = std::get_if<jx10::ProgramMessage>(message); program != nullptr && isWanted(program->address))
        receivedProgram = *program;
}

// RQ-MID-007, RQ-MID-008, DEC-MID-007
void HardwareCheck::writeMessages()
{
    for (const auto& entry : journal.take())
    {
        const bool isReceived = entry.event == Event::received;
        receivedCount += isReceived ? 1 : 0;
        if (isReceived)
            keepPatch(entry.bytes);
        possibleRepetitionCount += entry.isPossibleRepetition ? 1 : 0;
        const auto text = std::string(textOf(entry.event)) + hexOf(entry.bytes) + "  " + describe(entry.bytes, descriptions)
                          + (entry.isPossibleRepetition ? "  (possible repetition)" : "");
        write(entry.time, text);
        if (isListening && isReceived)
            terminal.show(text);
    }
}

} // namespace superjx::hardware_check
