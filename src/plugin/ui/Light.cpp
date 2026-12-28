// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/Light.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"

namespace superjx::plugin::ui
{

namespace
{

/// Colours of a lit light: its body and its bright centre (RQ-DSN-005, FACT-PHO-019).
struct LitColours
{
    design::Colour body;
    design::Colour core;
};

/// Colours of each lit state (section 2.1 of FTR-DSN-001).
LitColours coloursOf(LightState state)
{
    if (state == LightState::open)
        return {design::lightOpen, design::lightOpenCore};
    if (state == LightState::active)
        return {design::lightActive, design::lightActiveCore};
    return {state == LightState::failure ? design::lightFailure : design::lightOn, design::lightOnCore};
}

} // namespace

// RQ-DSN-005, RQ-DSN-013, RQ-STA-014, FACT-PHO-019: an active light has a second, wider halo
void drawLight(juce::Graphics& g, juce::Point<float> corner, LightState state)
{
    const juce::Rectangle<float> frame{corner.x, corner.y, design::sizeLightWidth, design::sizeLightHeight};
    const auto glass = frame.reduced(design::strokeBorder);
    if (state == LightState::off)
    {
        g.setColour(toJuce(design::surfaceGroove));
        g.fillRoundedRectangle(frame, design::radiusControl);
        g.setColour(toJuce(design::lightOff));
        g.fillRect(glass);
        return;
    }
    const auto [body, core] = coloursOf(state);
    // The bright centre of an active light is almost white: its halo stays green
    g.setColour(toJuce(state == LightState::active ? design::lightOpen : body).withAlpha(design::materialLightGlow));
    if (state == LightState::active)
        g.fillRoundedRectangle(frame.expanded(design::spaceTight), design::spaceTight);
    g.fillRoundedRectangle(frame.expanded(design::strokeScaleCentre), design::strokeScaleCentre);
    g.setColour(toJuce(design::surfaceGroove));
    g.fillRoundedRectangle(frame, design::radiusControl);
    g.setColour(toJuce(body));
    g.fillRect(glass);
    g.setColour(toJuce(core));
    g.fillRect(glass.reduced(design::strokeBorder, 0).withHeight(design::strokeBorder));
}

} // namespace superjx::plugin::ui
