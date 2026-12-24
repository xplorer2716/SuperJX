// SPDX-License-Identifier: AGPL-3.0-or-later
#include "design/Tokens.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <string_view>
#include <utility>

namespace design = superjx::design;

namespace
{

// Counts and widths of sections 2.3 and 2.7 of FTR-DSN-001 (RQ-DSN-008, RQ-DSN-007)
/// A display has its margins on the left and on the right.
constexpr int displaySides = 2;
constexpr int plainToneRows = 2;
constexpr int mainDisplayCharacters = 32;
constexpr int toneNameCharacters = 10;
constexpr int stateCharacters = 20;
constexpr float documentedMainDisplayWidth = 552.0f;
constexpr float documentedToneNameWidth = 176.0f;
constexpr float documentedStateWidth = 216.0f;
/// Error of the sums of fractional widths.
constexpr float rounding = 0.01f;

constexpr float mainDisplayWidth = displaySides * (design::displayBevel + design::displayStrip + design::displayPadding)
                                   + mainDisplayCharacters * design::displayCellWidth;
constexpr float toneNameWidth = displaySides * design::displayPadding + toneNameCharacters * design::displayCellWidth;
constexpr float stateWidth = displaySides * design::displayStatePadding + stateCharacters * design::displayStateCellWidth;

} // namespace

SCENARIO("The layout tokens fill the canvas", "[RQ-DSN-008][RQ-BLD-003][DEC-DSN-006]")
{
    GIVEN("the constants of section 2.3")
    {
        THEN("margins, columns, gaps and command strip give the canvas width")
        {
            constexpr float width = design::spaceLoose + design::layoutColumnWidth + design::spaceDefault
                                    + design::layoutCommandWidth + design::spaceDefault + design::layoutColumnWidth
                                    + design::spaceLoose;
            CHECK(width == design::canvasWidth);
        }
        THEN("header, Tone header, rows and Patch area give the canvas height")
        {
            constexpr float height = design::layoutHeaderHeight + design::layoutToneHeaderHeight
                                     + plainToneRows * design::layoutRowHeight + design::layoutEnvelopeRowHeight
                                     + design::layoutPatchHeight;
            CHECK(height == design::canvasHeight);
        }
    }
    GIVEN("the constants of section 2.7")
    {
        THEN("the displays have the widths of the document")
        {
            CHECK_THAT(mainDisplayWidth, Catch::Matchers::WithinAbs(documentedMainDisplayWidth, rounding));
            CHECK_THAT(toneNameWidth, Catch::Matchers::WithinAbs(documentedToneNameWidth, rounding));
            CHECK_THAT(stateWidth, Catch::Matchers::WithinAbs(documentedStateWidth, rounding));
        }
    }
}

SCENARIO("No token makes a pointer target too small", "[RQ-DSN-012][DEC-DSN-006]")
{
    GIVEN("the sizes that bound what the pointer operates")
    {
        // Not targets: the light space, the envelope (a mark, RQ-DSN-014) and the line pitches of the displays
        constexpr std::pair<std::string_view, float> targets[]{
            {"size.controlHeight", design::sizeControlHeight},
            {"size.keyPitch", design::sizeKeyPitch},
            {"size.sliderWidth", design::sizeSliderWidth},
            {"size.stepNarrowWidth", design::sizeStepNarrowWidth},
            {"size.stepWidth", design::sizeStepWidth},
            {"size.stepWideWidth", design::sizeStepWideWidth},
            {"size.toggleWidth", design::sizeToggleWidth},
            {"size.toggleHeight", design::sizeToggleHeight},
            {"size.dialDiameter", design::sizeDialDiameter},
            {"display.nameHeight", design::displayNameHeight},
            {"display.stateHeight", design::displayStateHeight},
            {"width of a Tone name display", toneNameWidth},
            {"width of the connection state display", stateWidth}};

        THEN("each one is at least size.targetMinimum")
        {
            for (const auto& [name, size] : targets)
            {
                INFO("size: " << name);
                CHECK(size >= design::sizeTargetMinimum);
            }
        }
    }
}
