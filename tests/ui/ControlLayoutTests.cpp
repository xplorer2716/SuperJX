// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/Tokens.hpp"
#include "plugin/ui/ControlLayout.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace design = superjx::design;
using namespace superjx::plugin::ui;
using superjx::jx10::Level;
using superjx::jx10::ParameterSet;

namespace
{

constexpr std::size_t toneControls = 44;
constexpr std::size_t patchControls = 29;
constexpr std::size_t patchParameters = 33;

/// Every control of a table, whatever its section (RQ-GUI-002, RQ-GUI-007).
std::vector<ControlPlace> controlsOf(const std::vector<SectionPlace>& sections)
{
    std::vector<ControlPlace> controls;
    for (const auto& section : sections)
        controls.insert(controls.end(), section.controls.begin(), section.controls.end());
    return controls;
}

/// Tells whether two rectangles share a surface (RQ-GUI-002).
bool overlap(const Area& first, const Area& second)
{
    return first.x < second.right() && second.x < first.right() && first.y < second.bottom() && second.y < first.bottom();
}

/// Tells whether a rectangle is inside another one (RQ-GUI-001).
bool isInside(const Area& inner, const Area& outer)
{
    return inner.x >= outer.x && inner.right() <= outer.right() && inner.y >= outer.y && inner.bottom() <= outer.bottom();
}

/// Control of a parameter found by its name (RQ-GUI-003).
ControlPlace controlNamed(const std::string& name)
{
    const auto& descriptions = ParameterSet::vecoven3();
    for (const auto& sections : {toneSections(descriptions), patchSections(descriptions)})
        for (const auto& control : controlsOf(sections))
            if (control.parameter->name == name)
                return control;
    throw std::logic_error("no control for " + name);
}

/// Checks that the controls are inside an area, away from the titles, and without overlap (RQ-GUI-001, RQ-GUI-002).
void checkPlaces(const std::vector<SectionPlace>& sections, const Area& whole)
{
    const auto controls = controlsOf(sections);
    for (std::size_t first = 0; first < controls.size(); ++first)
    {
        INFO(controls[first].parameter->id);
        CHECK(isInside(controls[first].area, whole));
        for (std::size_t second = first + 1; second < controls.size(); ++second)
            CHECK_FALSE(overlap(controls[first].area, controls[second].area));
        for (const auto& section : sections)
            CHECK_FALSE(overlap(controls[first].area, section.titleLine));
        for (const auto& target : controls[first].targets)
        {
            CHECK(isInside(target, controls[first].area));
            CHECK(target.width >= static_cast<int>(design::sizeTargetMinimum));
            CHECK(target.height >= static_cast<int>(design::sizeTargetMinimum));
        }
    }
    for (std::size_t first = 0; first < sections.size(); ++first)
        for (std::size_t second = first + 1; second < sections.size(); ++second)
            CHECK_FALSE(overlap(sections[first].titleLine, sections[second].titleLine));
}

} // namespace

SCENARIO("A column holds every parameter of a Tone", "[RQ-GUI-001][RQ-GUI-002][RQ-DSN-012][DEC-GUI-003]")
{
    GIVEN("the sections of a Tone")
    {
        const auto& descriptions = ParameterSet::vecoven3();
        const auto sections = toneSections(descriptions);
        const auto controls = controlsOf(sections);

        THEN("the titles are those of the requirement, in its order")
        {
            std::vector<std::string> titles;
            for (const auto& section : sections)
                titles.push_back(section.title);
            CHECK(titles == std::vector<std::string>{"DCO-1", "DCO-2", "DCO MOD", "MIXER", "VCF", "VCA", "LFO", "ENV-1",
                                                     "ENV-2", "CHORUS"});
        }
        THEN("each parameter has one control, in its section")
        {
            std::set<std::string> identifiers;
            for (const auto& section : sections)
                for (const auto& control : section.controls)
                {
                    CHECK(control.parameter->level == Level::tone);
                    CHECK(control.parameter->section == section.title);
                    CHECK(control.extension == nullptr);
                    CHECK(control.accent == Accent::tone);
                    identifiers.insert(control.parameter->id);
                }
            CHECK(controls.size() == toneControls);
            CHECK(identifiers.size() == toneControls);
        }
        THEN("the controls are inside the column, without overlap, and large enough for the pointer")
        {
            checkPlaces(sections, {static_cast<int>(design::spaceLoose),
                                   static_cast<int>(design::layoutHeaderHeight + design::layoutToneHeaderHeight),
                                   static_cast<int>(design::layoutColumnWidth),
                                   static_cast<int>(2 * design::layoutRowHeight + design::layoutEnvelopeRowHeight)});
        }
        THEN("the other column is at the distance that the tokens give, inside the window")
        {
            CHECK(static_cast<float>(columnDistance()) ==
                  design::canvasWidth - 2 * design::spaceLoose - design::layoutColumnWidth);
        }
    }
}

SCENARIO("The Patch area joins the parameters that belong together", "[RQ-GUI-007][RQ-DSN-012][DEC-GUI-003]")
{
    GIVEN("the sections of the Patch")
    {
        const auto sections = patchSections(ParameterSet::vecoven3());
        const auto controls = controlsOf(sections);

        THEN("29 controls cover the parameters other than the numbers of the Tones")
        {
            std::set<std::string> identifiers;
            for (const auto& control : controls)
            {
                CHECK(control.parameter->level == Level::patch);
                identifiers.insert(control.parameter->id);
                if (control.extension != nullptr)
                    identifiers.insert(control.extension->id);
            }
            CHECK(controls.size() == patchControls);
            CHECK(identifiers.size() == patchParameters - 2);
            CHECK_FALSE(identifiers.contains("patch.upper.toneNumber"));
            CHECK_FALSE(identifiers.contains("patch.lower.toneNumber"));
        }
        THEN("the key mode and the bend range offer all their steps")
        {
            const auto keyMode = controlNamed("Key Mode");
            CHECK(keyMode.steps == std::vector<std::string>{"Dual", "Split", "Whole Upper", "Whole Lower", "X-Fade", "T-Voice"});
            CHECK(keyMode.targets.size() == keyMode.steps.size());
            const auto bend = std::ranges::find(controls, "patch.common.bendRange",
                                                [](const auto& control) { return control.parameter->id; });
            REQUIRE(bend != controls.end());
            CHECK(bend->steps == std::vector<std::string>{"2", "3", "4", "7", "12"});
        }
        THEN("the controls are inside the area, without overlap, and large enough for the pointer")
        {
            checkPlaces(sections, {static_cast<int>(design::spaceLoose),
                                   static_cast<int>(design::canvasHeight - design::layoutPatchHeight),
                                   static_cast<int>(design::canvasWidth - 2 * design::spaceLoose),
                                   static_cast<int>(design::layoutPatchHeight)});
        }
        THEN("the sections are those of the requirement, from left to right")
        {
            std::vector<std::string> titles;
            for (const auto& section : sections)
                titles.push_back(section.title);
            CHECK(titles == std::vector<std::string>{"KEYS", "LOWER [B]", "UPPER [A]", "PERFORMANCE", "CHASE PLAY"});
            CHECK(std::ranges::is_sorted(sections, {}, [](const auto& section) { return section.titleLine.x; }));
        }
        THEN("the captions of the split points name the part that each one limits")
        {
            CHECK(controlNamed("Upper Split Point").parameter->caption == "SPLU");
            CHECK(controlNamed("Lower Split Point").parameter->caption == "SPLL");
        }
        THEN("the split points are in the order of the columns, that of the Lower part first")
        {
            CHECK(controlNamed("Lower Split Point").area.right() == controlNamed("Upper Split Point").area.x);
        }
        THEN("each section has its accent")
        {
            const std::map<std::string, Accent> expected{{"KEYS", Accent::function},
                                                         {"LOWER [B]", Accent::toneB},
                                                         {"UPPER [A]", Accent::toneA},
                                                         {"PERFORMANCE", Accent::patch},
                                                         {"CHASE PLAY", Accent::function}};
            CHECK(sections.size() == expected.size());
            for (const auto& section : sections)
            {
                CHECK(section.accent == expected.at(section.title));
                for (const auto& control : section.controls)
                    CHECK(control.accent == expected.at(section.title));
            }
        }
    }
}

SCENARIO("The description gives the kind of each control", "[RQ-GUI-003]")
{
    GIVEN("a continuous range")
    {
        THEN("it is a slider, whose middle is its zero only when its values have a sign")
        {
            const auto cutoff = controlNamed("LPF Cutoff");
            CHECK(cutoff.kind == ControlKind::slider);
            CHECK_FALSE(cutoff.isSigned);
            CHECK(cutoff.steps.empty());
            CHECK(controlNamed("DCO1 Tune").isSigned);
        }
    }
    GIVEN("a few steps")
    {
        THEN("it is a selector with their names, on one column up to four, on two above")
        {
            const auto waveform = controlNamed("DCO1 Waveform");
            CHECK(waveform.kind == ControlKind::selector);
            CHECK(waveform.steps == std::vector<std::string>{"Noise", "Square", "Pulse", "Saw"});
            CHECK(waveform.targets.front().x == waveform.targets.back().x);
            const auto keyMode = controlNamed("Key Mode");
            CHECK(keyMode.targets.front().y == keyMode.targets[3].y);
            CHECK(keyMode.targets.front().right() == keyMode.targets[3].x);
        }
    }
    GIVEN("two steps named Off and On")
    {
        THEN("it is a single key")
        {
            const auto hold = controlNamed("Upper Hold");
            CHECK(hold.kind == ControlKind::key);
            CHECK(hold.targets.size() == 1);
        }
    }
    GIVEN("more than six steps")
    {
        THEN("it is a slider")
        {
            const auto shift = controlNamed("Upper Chromatic Shift");
            CHECK(shift.kind == ControlKind::slider);
            CHECK(shift.isSigned);
        }
        THEN("its positions go from the lowest value shown to the highest one, with the zero in the middle")
        {
            const auto shift = controlNamed("Upper Chromatic Shift");
            constexpr int farthest = 24;
            constexpr int lowestRaw = 104; // -24 (FACT-VEC-227)
            REQUIRE(shift.values.size() == 2 * farthest + 1);
            for (int position = 0; position <= 2 * farthest; ++position)
                CHECK(shift.values[static_cast<std::size_t>(position)] ==
                      (position < farthest ? lowestRaw + position : position - farthest));
            CHECK(controlNamed("LPF Cutoff").values.empty());
        }
    }
}

SCENARIO("Neighbouring sliders share one scale", "[RQ-GUI-003]")
{
    GIVEN("the controls of every section, from left to right")
    {
        const auto& descriptions = ParameterSet::vecoven3();
        THEN("a scale starts and ends where a slider has no slider beside it")
        {
            for (const auto& sections : {toneSections(descriptions), patchSections(descriptions)})
                for (const auto& section : sections)
                    for (std::size_t index = 0; index < section.controls.size(); ++index)
                    {
                        const auto isSlider = [&section](std::size_t place)
                        { return place < section.controls.size() && section.controls[place].kind == ControlKind::slider; };
                        const auto& control = section.controls[index];
                        INFO(control.parameter->id);
                        CHECK(control.startsScale == (isSlider(index) && (index == 0 || !isSlider(index - 1))));
                        CHECK(control.endsScale == (isSlider(index) && !isSlider(index + 1)));
                        if (index > 0)
                            CHECK(control.area.x == section.controls[index - 1].area.right());
                    }
        }
    }
}
