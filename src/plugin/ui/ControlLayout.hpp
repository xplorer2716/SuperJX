// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "jx10/ParameterSet.hpp"

#include <optional>
#include <string>
#include <vector>

namespace superjx::plugin::ui
{

/// Rectangle in units of the logical canvas.
struct Area
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    [[nodiscard]] int right() const noexcept { return x + width; }
    [[nodiscard]] int bottom() const noexcept { return y + height; }
    [[nodiscard]] Area movedRight(int distance) const noexcept { return {x + distance, y, width, height}; }

    bool operator==(const Area&) const = default;
};

/// How the user operates a parameter.
enum class ControlKind
{
    slider,   ///< continuous range, or more steps than a selector shows
    selector, ///< one key for each step
    key       ///< one key for two steps named Off and On
};

/// Colour family of the captions of the keys.
enum class Accent
{
    tone, ///< that of the Tone being edited
    toneA,
    toneB,
    patch,
    function
};

/// One control of the window.
struct ControlPlace
{
    const jx10::Parameter* parameter = nullptr;
    const jx10::Parameter* extension = nullptr; ///< Holds the last steps of the same control, for two controls only.
    ControlKind kind = ControlKind::slider;
    std::vector<std::string> steps; ///< Names of the keys, those of the extension included; empty for a slider.
    std::vector<int> values;        ///< Raw values of a slider with steps, from bottom to top; empty for any other control.
    bool isSigned = false;          ///< The middle of a slider is its zero.
    bool startsScale = false;       ///< No other slider on its left goes on with its scale.
    bool endsScale = false;         ///< No other slider on its right goes on with its scale.
    Accent accent = Accent::tone;
    Area area;                 ///< Whole control, with its caption or its light above.
    std::vector<Area> targets; ///< What the pointer operates: the slider, or each key with its light.
};

/// Drawing of an envelope above its controls.
struct EnvelopePlace
{
    Area area;
    const jx10::Parameter* attack = nullptr;
    const jx10::Parameter* decay = nullptr;
    const jx10::Parameter* sustain = nullptr;
    const jx10::Parameter* release = nullptr;
};

/// Drawing of an LFO above its controls.
struct LfoPlace
{
    Area area;
    const jx10::Parameter* waveform = nullptr;
    const jx10::Parameter* delay = nullptr;
    const jx10::Parameter* rate = nullptr;
};

/// One titled group of controls.
struct SectionPlace
{
    std::string title;
    Accent accent = Accent::tone; ///< That of its keys; the title of a part of the Patch has it too.
    Area titleLine; ///< Width of the line; its height is that of the text.
    std::vector<ControlPlace> controls;
    std::optional<EnvelopePlace> envelope;
    std::optional<LfoPlace> lfo;
};

/// Number of units between the same control in both Tones.
[[nodiscard]] int columnDistance() noexcept;

/// Sections of Tone A. Those of Tone B are the same, moved by columnDistance(). The descriptions must live longer.
[[nodiscard]] std::vector<SectionPlace> toneSections(const jx10::ParameterSet& descriptions);

/// Sections of the Patch area. The descriptions must live longer.
[[nodiscard]] std::vector<SectionPlace> patchSections(const jx10::ParameterSet& descriptions);

} // namespace superjx::plugin::ui
