// SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/NrpnReader.hpp"

#include "editor/Nrpn.hpp"

#include <utility>

namespace superjx::editor
{

namespace
{

// Other controllers of the MIDI standard for the numbers and their values (RQ-STA-021, DEC-STA-009)
constexpr int registeredHighController = 101;
constexpr int registeredLowController = 100;
constexpr int fineValueController = 38;
constexpr int incrementController = 96;
constexpr int decrementController = 97;

/// Tells whether a controller is a half of a number (DEC-STA-009).
bool isHalf(int controller) noexcept
{
    return controller >= nrpnNumberController && controller <= registeredHighController;
}

} // namespace

// RQ-MID-015, RQ-STA-021, DEC-STA-009
NrpnReader::NrpnReader(const jx10::ParameterSet& descriptions) noexcept : parameters(descriptions) {}

// RQ-MID-015, RQ-STA-021, DEC-STA-009
bool NrpnReader::reads(int controller) noexcept
{
    return isHalf(controller) || controller == nrpnValueController || controller == fineValueController
           || controller == incrementController || controller == decrementController;
}

// RQ-MID-003, RQ-MID-015, RQ-STA-021, DEC-STA-009: a number is only kept. For a described one, the JX-10 needs controller 6 alone
// (FACT-HWT-003).
NrpnReading NrpnReader::read(int channel, ControllerValue controller)
{
    auto& number = numbers[static_cast<std::size_t>(channel)];
    if (isHalf(controller.number))
    {
        const bool isRegistered = controller.number >= registeredLowController;
        if (number.isRegistered != isRegistered)
            number = {isRegistered, std::nullopt, std::nullopt};
        const bool isHigh = controller.number == nrpnToneController || controller.number == registeredHighController;
        (isHigh ? number.high : number.low) = controller.value;
        return {};
    }
    if (const auto* const parameter = describedBy(number))
    {
        if (controller.number != nrpnValueController)
            return {};
        std::optional<Target> tone;
        if (number.high != nrpnBothTones)
            tone = number.high == nrpnToneA ? Target::toneA : Target::toneB;
        return NrpnChange{tone, parameter->sysexNumber, controller.value};
    }
    std::vector<ControllerValue> together;
    if (number.high)
        together.push_back({number.isRegistered ? registeredHighController : nrpnToneController, *number.high});
    if (number.low)
        together.push_back({number.isRegistered ? registeredLowController : nrpnNumberController, *number.low});
    if (together.empty())
        return {};
    together.push_back(controller);
    return together;
}

// RQ-STA-021, DEC-STA-009
void NrpnReader::restart() noexcept
{
    numbers = {};
}

// RQ-MID-003, FACT-NRS-002 to FACT-NRS-045
const jx10::Parameter* NrpnReader::describedBy(const Number& number) const noexcept
{
    if (number.isRegistered || !number.high || !number.low || *number.high > nrpnBothTones)
        return nullptr;
    return parameters.findByControl(*number.low);
}

} // namespace superjx::editor
