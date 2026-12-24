// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ConnectionPanel.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/ConnectionMenu.hpp"
#include "plugin/ui/ConnectionText.hpp"
#include "plugin/ui/Light.hpp"

namespace superjx::plugin::ui
{

namespace
{

using editor::PortDirection;
using editor::Transport;

constexpr auto panelTitle = "MIDI";
constexpr auto transportCaption = "TRANSPORT";
constexpr auto sysExLabel = "SYSEX";
constexpr auto nrpnLabel = "NRPN";
constexpr int inputRow = 0;
constexpr int outputRow = 1;

/// Light of a port (RQ-GUI-012, section 4 of FTR-DSN-001).
LightState lightOf(PortStatus status)
{
    switch (status)
    {
        case PortStatus::open:
            return LightState::open;
        case PortStatus::failed:
            return LightState::failure;
        case PortStatus::notChosen:
            break;
    }
    return LightState::off;
}

/// Whole units of a token (RQ-DSN-008).
constexpr int units(float length)
{
    return static_cast<int>(length);
}

/// Key of a transport, in the colour of the functions (RQ-GUI-018).
KeyFigure keyFigure(const char* label)
{
    return {label, {}, design::accentFunction, LightPlace::left};
}

} // namespace

// RQ-GUI-012, RQ-GUI-014, RQ-GUI-018, section 2.3 of FTR-DSN-001
ConnectionPanel::ConnectionPanel(SessionRelay& sessionRelay)
    : relay(sessionRelay), sysExKey(keyFigure(sysExLabel)), nrpnKey(keyFigure(nrpnLabel))
{
    setBounds(units(design::canvasWidth - design::spaceLoose - design::layoutConnectionWidth), 0,
              units(design::layoutConnectionWidth), units(design::layoutHeaderHeight - design::strokeGrooveEdge));
    // The lights are on the left of the display
    display.setTopLeftPosition(units(design::spaceLoose + design::spaceTight), units(design::layoutStateOffset));
    display.addMouseListener(this, false);
    addAndMakeVisible(display);

    auto keys = keyColumn();
    addKey(sysExKey, Transport::sysEx, keys.removeFromTop(units(design::sizeKeyPitch)));
    addKey(nrpnKey, Transport::nrpn, keys);
    refresh();
}

// RQ-GUI-012, RQ-GUI-018
void ConnectionPanel::refresh()
{
    const auto& session = relay.session();
    display.setLine(inputRow, inputLine(relay.portState(PortDirection::input), session.channel()));
    display.setLine(outputRow, outputLine(relay.portState(PortDirection::output)));
    sysExKey.setLit(session.transport() == Transport::sysEx);
    nrpnKey.setLit(session.transport() == Transport::nrpn);
    repaint();
}

// RQ-GUI-012
const SegmentDisplay& ConnectionPanel::stateDisplay() const noexcept
{
    return display;
}

// RQ-GUI-018
KeyButton& ConnectionPanel::transportKey(Transport transport) noexcept
{
    return transport == Transport::sysEx ? sysExKey : nrpnKey;
}

// RQ-GUI-012, RQ-DSN-005, RQ-DSN-013
void ConnectionPanel::paint(juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    look->drawSectionTitle(g, panelTitle,
                           area.withY(design::layoutHeaderTitleOffset - design::typeLabel / 2).withHeight(design::typeLabel),
                           true);
    display.paintSurroundings(g);
    for (const auto& [direction, row] : {std::pair{PortDirection::input, inputRow}, {PortDirection::output, outputRow}})
    {
        const float fromMiddle = (static_cast<float>(row) - static_cast<float>(outputRow) / 2) * design::displayStateLinePitch;
        const float y = display.getBounds().toFloat().getCentreY() + fromMiddle - design::sizeLightHeight / 2;
        drawLight(g, {area.getX() + design::spaceTight, y}, lightOf(relay.portState(direction).status));
    }
    const auto keys = keyColumn().toFloat();
    look->drawCaption(g, transportCaption,
                      keys.withTrimmedLeft(design::sizeLightSpace)
                          .withY(keys.getY() - design::spaceLoose)
                          .withHeight(design::spaceLoose),
                      true);
    look->drawKeyFrame(g, keys);
}

// RQ-GUI-014: this object listens to its display.
void ConnectionPanel::mouseUp(const juce::MouseEvent& event)
{
    if (event.eventComponent == &display && display.contains(event.position))
        openMenu();
}

// RQ-GUI-014, DEC-GUI-005: nothing is applied if the window goes while the menu is open.
void ConnectionPanel::openMenu()
{
    connectionMenu(relay).showMenuAsync(juce::PopupMenu::Options{}
                                            .withTargetComponent(display)
                                            .withParentComponent(getParentComponent())
                                            .withDeletionCheck(*this)
                                            .withStandardItemHeight(units(design::sizeTargetMinimum)));
}

// RQ-GUI-018
void ConnectionPanel::addKey(KeyButton& key, Transport transport, juce::Rectangle<int> area)
{
    key.setBounds(area);
    key.onClick = [this, transport] { relay.chooseTransport(transport); };
    addAndMakeVisible(key);
}

// RQ-GUI-018, section 2.3 of FTR-DSN-001
juce::Rectangle<int> ConnectionPanel::keyColumn() const
{
    return {getWidth() - units(design::sizeTransportWidth), units(design::layoutStateOffset + design::spaceTight),
            units(design::sizeTransportWidth), 2 * units(design::sizeKeyPitch)};
}

} // namespace superjx::plugin::ui
