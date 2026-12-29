// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ConnectionPanel.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/ConnectionMenu.hpp"
#include "plugin/ui/ConnectionText.hpp"

#include <algorithm>
#include <chrono>
#include <utility>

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
constexpr auto channelStart = "CH ";
constexpr auto portsHelp = "Click to choose the MIDI ports, the control channel and the delay, or to send the whole sound.";
constexpr auto transportHelp = "Messages sent to the JX-10. SYSEX carries everything. NRPN carries the Tones only.";
constexpr auto failedText = "FAILED";
constexpr int readingsPerSecond = 25;
/// Time during which a light stays bright after a message (RQ-STA-014).
constexpr std::chrono::milliseconds activityTime{120};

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

// RQ-GUI-012, RQ-GUI-014, RQ-GUI-018, RQ-STA-014, RQ-STA-018, DEC-STA-016, section 2.3 of FTR-DSN-001: what passed before is not shown
ConnectionPanel::ConnectionPanel(SessionRelay& sessionRelay)
    : relay(sessionRelay), sysExKey(keyFigure(sysExLabel)), nrpnKey(keyFigure(nrpnLabel))
{
    setBounds(units(design::canvasWidth - design::spaceLoose - design::layoutConnectionWidth), 0,
              units(design::layoutConnectionWidth), units(design::layoutHeaderHeight - design::strokeGrooveEdge));
    for (const auto direction : {PortDirection::input, PortDirection::output, PortDirection::controller})
        if (direction != PortDirection::controller || relay.offersController())
            lines.push_back({direction, {}, {}, relay.session().messageCount(direction)});

    auto keys = keyColumn();
    addKey(sysExKey, Transport::sysEx, keys.removeFromTop(units(design::sizeKeyPitch)));
    addKey(nrpnKey, Transport::nrpn, keys);
    refresh();
    startTimerHz(readingsPerSecond);
}

// RQ-GUI-012, RQ-GUI-018
void ConnectionPanel::refresh()
{
    const auto& session = relay.session();
    for (auto& each : lines)
    {
        each.state = relay.portState(each.direction);
        if (each.state.status == PortStatus::failed)
            each.end = failedText;
        else
            each.end = each.direction == PortDirection::input ? channelStart + juce::String(session.channel()) : juce::String();
    }
    sysExKey.setLit(session.transport() == Transport::sysEx);
    nrpnKey.setLit(session.transport() == Transport::nrpn);
    repaint();
}

// RQ-STA-014, DEC-STA-016
void ConnectionPanel::updateActivity(midi::TimePoint now)
{
    for (auto& each : lines)
    {
        const auto light = lightOf(each.direction);
        const auto count = relay.session().messageCount(each.direction);
        if (std::exchange(each.messages, count) != count)
            each.brightAt = now;
        else if (each.brightAt && now - *each.brightAt >= activityTime)
            each.brightAt.reset();
        if (lightOf(each.direction) != light)
            repaint(areaOf(each).withRight(design::layoutPortLabelInset).expanded(design::spaceTight).getSmallestIntegerContainer());
    }
}

// RQ-STA-014, DEC-STA-016
void ConnectionPanel::timerCallback()
{
    updateActivity(midi::Clock::now());
}

// RQ-GUI-012
juce::String ConnectionPanel::line(PortDirection direction) const
{
    const auto* const found = find(direction);
    if (found == nullptr)
        return {};
    return (captionOf(direction) + " " + shownName(direction) + " " + found->end).trimEnd();
}

// RQ-GUI-012
juce::String ConnectionPanel::shownName(PortDirection direction) const
{
    const auto* const found = find(direction);
    return found == nullptr ? juce::String()
                            : cutToWidth(portText(direction, found->state), fonts->label(), roomOf(*found).getWidth());
}

// RQ-GUI-012
juce::Rectangle<float> ConnectionPanel::nameRoom(PortDirection direction) const
{
    const auto* const found = find(direction);
    return found == nullptr ? juce::Rectangle<float>() : roomOf(*found);
}

// RQ-GUI-012, RQ-STA-014, section 4 of FTR-DSN-001
LightState ConnectionPanel::lightOf(PortDirection direction) const
{
    const auto* const found = find(direction);
    if (found == nullptr || found->state.status == PortStatus::notChosen)
        return LightState::off;
    if (found->state.status == PortStatus::failed)
        return LightState::failure;
    return found->brightAt ? LightState::active : LightState::open;
}

// RQ-GUI-014, RQ-DSN-012
juce::Rectangle<int> ConnectionPanel::menuArea() const
{
    return areaOf(lines.front()).getUnion(areaOf(lines.back())).toNearestInt();
}

// RQ-GUI-018
KeyButton& ConnectionPanel::transportKey(Transport transport) noexcept
{
    return transport == Transport::sysEx ? sysExKey : nrpnKey;
}

// RQ-GUI-012, RQ-STA-014, RQ-DSN-005, RQ-DSN-013
void ConnectionPanel::paint(juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    look->drawSectionTitle(g, panelTitle,
                           area.withY(design::layoutHeaderTitleOffset - design::typeLabel / 2).withHeight(design::typeLabel),
                           true);
    for (const auto& each : lines)
    {
        const auto row = areaOf(each);
        drawLight(g, {row.getX() + design::spaceTight, row.getCentreY() - design::sizeLightHeight / 2}, lightOf(each.direction));
        g.setColour(toJuce(design::textPrimary));
        g.setFont(fonts->caption());
        g.drawText(captionOf(each.direction), row.withLeft(design::layoutPortLabelInset).withRight(design::layoutPortNameInset),
                   juce::Justification::centredLeft, false);
        g.setFont(fonts->label());
        g.drawText(shownName(each.direction), roomOf(each), juce::Justification::centredLeft, false);
        g.drawText(each.end, row.withTrimmedRight(design::spaceTight), juce::Justification::centredRight, false);
    }
    if (isPointerOver)
    {
        g.setColour(toJuce(design::textPrimary));
        constexpr float halfEdge = design::strokeBorder / 2;
        g.drawRoundedRectangle(menuArea().toFloat().reduced(halfEdge), design::radiusControl, design::strokeBorder);
    }
    const auto keys = keyColumn().toFloat();
    look->drawCaption(g, transportCaption, captionOfKeys(), true);
    look->drawKeyFrame(g, keys);
}

// RQ-GUI-014, RQ-DSN-005
void ConnectionPanel::mouseMove(const juce::MouseEvent& event)
{
    setPointerOver(menuArea().contains(event.getPosition()));
}

// RQ-GUI-014, RQ-DSN-005
void ConnectionPanel::mouseExit(const juce::MouseEvent&)
{
    setPointerOver(false);
}

// RQ-GUI-014
void ConnectionPanel::mouseUp(const juce::MouseEvent& event)
{
    if (menuArea().contains(event.getPosition()) && menuArea().contains(event.getMouseDownPosition()))
        openMenu();
}

// RQ-DSN-005
void ConnectionPanel::setPointerOver(bool isOver)
{
    if (std::exchange(isPointerOver, isOver) != isOver)
        repaint(menuArea());
}

// RQ-GUI-012
const ConnectionPanel::Line* ConnectionPanel::find(PortDirection direction) const
{
    const auto found = std::ranges::find(lines, direction, &Line::direction);
    return found == lines.end() ? nullptr : &*found;
}

// RQ-GUI-012, section 2.3 of FTR-DSN-001: up to the keys of the transport
juce::Rectangle<float> ConnectionPanel::areaOf(const Line& line) const
{
    const auto row = static_cast<float>(&line - lines.data());
    const float right = static_cast<float>(getWidth()) - design::sizeTransportWidth - design::spaceDefault;
    return {0, design::layoutStateOffset + row * design::sizePortPitch, right, design::sizePortPitch};
}

// RQ-GUI-012: the end of the line is never covered
juce::Rectangle<float> ConnectionPanel::roomOf(const Line& line) const
{
    auto room = areaOf(line).withLeft(design::layoutPortNameInset).withTrimmedRight(design::spaceTight);
    if (line.end.isNotEmpty())
        room = room.withTrimmedRight(juce::GlyphArrangement::getStringWidth(fonts->label(), line.end) + design::spaceDefault);
    return room;
}

// RQ-GUI-018, RQ-GUI-024
juce::Rectangle<float> ConnectionPanel::captionOfKeys() const
{
    const auto keys = keyColumn().toFloat().withTrimmedLeft(design::sizeLightSpace);
    return keys.withY(keys.getY() - design::spaceLoose).withHeight(design::spaceLoose);
}

// RQ-GUI-024, RQ-GUI-015
juce::String ConnectionPanel::helpAt(juce::Point<int> place) const
{
    if (menuArea().contains(place))
        return portsHelp;
    return captionOfKeys().contains(place.toFloat()) ? transportHelp : "";
}

// RQ-GUI-014
void ConnectionPanel::openMenu()
{
    menu().showMenuAsync(menuOptions());
}

// RQ-GUI-014, RQ-GUI-022, DEC-GUI-009
juce::PopupMenu ConnectionPanel::menu()
{
    auto settings = connectionMenu(relay);
    settings.addSeparator();
    addAboutEntry(settings, onAbout);
    return settings;
}

// RQ-GUI-014, DEC-GUI-005: nothing is applied if the window goes while the menu is open. The component comes before the area, which it
// also sets: without it, JUCE does not know which click closes the menu, nor, in a plugin run by another process, that it has the focus.
juce::PopupMenu::Options ConnectionPanel::menuOptions()
{
    return juce::PopupMenu::Options{}
        .withTargetComponent(*this)
        .withTargetScreenArea(localAreaToGlobal(menuArea()))
        .withParentComponent(getParentComponent())
        .withDeletionCheck(*this)
        .withStandardItemHeight(units(design::sizeTargetMinimum));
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
