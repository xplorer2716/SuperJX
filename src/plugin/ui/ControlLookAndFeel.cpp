// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/ControlLookAndFeel.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/Light.hpp"

namespace superjx::plugin::ui
{

namespace
{

using Rectangle = juce::Rectangle<float>;

/// Lines of the scale of a slider, and those that are longer (RQ-GUI-003, FACT-PHO-024).
constexpr int scaleLines = 11;
constexpr int middleLine = scaleLines / 2;
constexpr float halfway = 0.5F;

/// Colour of a text printed on the panel (RQ-DSN-005).
juce::Colour panelText(bool isEnabled)
{
    return toJuce(isEnabled ? design::textPrimary : design::textDisabled);
}

/// Gradient of a cap, from its upper left to its lower right corner (section 2.8 of FTR-DSN-001, FACT-PHO-017).
juce::ColourGradient capGradient(Rectangle cap)
{
    juce::ColourGradient gradient(toJuce(design::surfaceKeyLight), cap.getTopLeft(), toJuce(design::surfaceKeyDark),
                                  cap.getBottomRight(), false);
    gradient.addColour(halfway, toJuce(design::surfaceKey));
    return gradient;
}

/// Cap of a key or of a slider: dark edge, gradient, and an upper edge that answers to the pointer (RQ-DSN-005, RQ-DSN-013).
void drawCap(juce::Graphics& g, Rectangle cap, ControlState state)
{
    g.setColour(toJuce(design::surfaceKeyEdge));
    g.fillRoundedRectangle(cap, design::radiusControl);
    // The lower edge is twice as thick as the others
    const auto face = cap.reduced(design::strokeBorder).withTrimmedBottom(design::strokeBorder);
    if (state.isPressed)
        g.setColour(toJuce(design::surfaceKeyDark));
    else
        g.setGradientFill(capGradient(face));
    g.fillRect(face);
    const bool isLit = state.isEnabled && state.isOver;
    g.setColour(isLit ? toJuce(design::textPrimary)
                      : toJuce(design::borderHighlight).withAlpha(design::materialHighlight));
    g.fillRect(face.withHeight(design::strokeBorder));
}

/// Ring of the control that the keyboard operates, outside of an area (RQ-DSN-005, section 3 of FTR-DSN-001).
void drawFocus(juce::Graphics& g, Rectangle area)
{
    const auto middleOfRing = area.expanded(design::strokeFocus / 2);
    g.setColour(toJuce(design::textPrimary));
    g.drawRoundedRectangle(middleOfRing, design::radiusControl, design::strokeFocus);
}

/// Black frame with its lit edge below and on the right (RQ-DSN-013, FACT-PHO-017).
void drawFrame(juce::Graphics& g, Rectangle frame)
{
    g.setColour(toJuce(design::stepEdge).withAlpha(design::materialLip));
    g.fillRoundedRectangle(frame.translated(design::strokeBorder, design::strokeBorder), design::radiusControl);
    g.setColour(toJuce(design::stepFrame));
    g.fillRoundedRectangle(frame, design::radiusControl);
}

/// Part of the area of a key that its frame covers (section 4 of FTR-DSN-001).
Rectangle frameOf(Rectangle area, LightPlace light)
{
    switch (light)
    {
        case LightPlace::left:
            return area.withTrimmedLeft(design::sizeLightSpace).withTrimmedRight(design::sizeKeyMargin);
        case LightPlace::above:
            return area.withTrimmedTop(design::spaceLoose).reduced(design::strokeBorder, 0);
        case LightPlace::none:
            break;
    }
    return area;
}

/// Upper left corner of the light of a key (section 4 of FTR-DSN-001).
juce::Point<float> lightCorner(Rectangle area, LightPlace light)
{
    if (light == LightPlace::left)
        return {area.getX() + design::sizeKeyMargin, area.getCentreY() - design::sizeLightHeight / 2};
    return {area.getCentreX() - design::sizeLightWidth / 2,
            area.getY() + design::spaceLoose - design::spaceTight - design::sizeLightHeight};
}

/// Slot of a slider with its metal bottom (RQ-DSN-013, FACT-PHO-024).
void drawSlot(juce::Graphics& g, Rectangle control)
{
    const auto slot = control.withSizeKeepingCentre(design::sizeSlotWidth, control.getHeight());
    g.setColour(toJuce(design::borderControl).withAlpha(design::materialLip));
    g.fillRoundedRectangle(slot.translated(design::strokeBorder, design::strokeBorder), design::radiusControl);
    g.setColour(toJuce(design::sliderSlot));
    g.fillRoundedRectangle(slot, design::radiusControl);

    const auto rail = slot.withSizeKeepingCentre(design::sizeRailWidth, slot.getHeight() - 2 * design::spaceTight);
    const auto dark = toJuce(design::surfaceRailDark);
    auto gradient = juce::ColourGradient::horizontal(dark, rail.getX(), dark, rail.getRight());
    gradient.addColour(halfway, toJuce(design::sliderRail));
    g.setGradientFill(gradient);
    g.fillRect(rail);
}

/// Lines beside a slider, which go on to the edge where another slider follows (RQ-GUI-003, FACT-PHO-024).
void drawScale(juce::Graphics& g, Rectangle control, const SliderFigure& figure, juce::Colour colour)
{
    g.setColour(colour);
    const float pitch = (control.getHeight() - 2 * design::sizeSliderEnd) / static_cast<float>(scaleLines - 1);
    for (int line = 0; line < scaleLines; ++line)
    {
        const bool isLong = line % middleLine == 0;
        const float end = design::strokeBorder + (isLong ? 0 : design::sizeScaleInset);
        const float left = control.getX() + (figure.startsScale ? end : 0);
        const float right = control.getRight() - (figure.endsScale ? end : 0);
        const float thickness = line == middleLine && figure.isSigned ? design::strokeScaleCentre : design::strokeBorder;
        const float y = control.getY() + design::sizeSliderEnd + static_cast<float>(line) * pitch;
        g.fillRect(Rectangle{left, y - thickness / 2, right - left, thickness});
    }
}

/// Shape of a wave above its name, on a cap and in the current colour (RQ-GUI-020, section 4 of FTR-DSN-001).
void drawWave(juce::Graphics& g, Rectangle cap, std::span<const PlotPoint> wave, const juce::String& name,
              const juce::Font& font)
{
    const Rectangle box{cap.getCentreX() - design::sizeWaveWidth / 2, cap.getY() + design::sizeWaveTop, design::sizeWaveWidth,
                        design::sizeWaveHeight};
    juce::Path path;
    const auto placeOf = [&box](const PlotPoint& corner) { return box.getRelativePoint(corner.x, 1 - corner.y); };
    path.startNewSubPath(placeOf(wave.front()));
    for (const auto& corner : wave.subspan(1))
        path.lineTo(placeOf(corner));
    g.strokePath(path, juce::PathStrokeType(design::strokeWave));

    juce::GlyphArrangement text;
    text.addLineOfText(font, name, cap.getCentreX() - juce::GlyphArrangement::getStringWidth(font, name) / 2,
                       cap.getY() + design::sizeWaveName);
    text.draw(g);
}

/// Circle in the middle of an area (RQ-DSN-013).
Rectangle circleIn(Rectangle area, float diameter)
{
    return area.withSizeKeepingCentre(diameter, diameter);
}

/// Colours that go from the upper left to the lower right corner of an area (RQ-DSN-013).
juce::ColourGradient diagonal(Rectangle area, design::Colour first, design::Colour last)
{
    return {toJuce(first), area.getTopLeft(), toJuce(last), area.getBottomRight(), false};
}

/// Thin line across an area, except where its title is (RQ-GUI-002, FACT-PHO-016).
void fillAround(juce::Graphics& g, Rectangle area, Rectangle title)
{
    const auto line = area.withSizeKeepingCentre(area.getWidth(), design::strokeBorder);
    g.fillRect(line.withRight(title.getX()));
    g.fillRect(line.withLeft(title.getRight()));
}

} // namespace

// RQ-DSN-005, section 7.3 of FTR-DSN-001
ControlState ControlState::of(const juce::Component& component)
{
    return {component.isEnabled(), component.isMouseOver(true), component.isMouseButtonDown(true),
            component.hasKeyboardFocus(true)};
}

// RQ-DSN-003, RQ-GUI-014: the menus are drawn by JUCE, with the colours of the keys.
ControlLookAndFeel::ControlLookAndFeel()
{
    setColour(juce::PopupMenu::backgroundColourId, toJuce(design::surfaceKeyEdge));
    setColour(juce::PopupMenu::textColourId, toJuce(design::textPrimary));
    setColour(juce::PopupMenu::headerTextColourId, toJuce(design::accentFunction));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, toJuce(design::surfaceKeyLight));
    setColour(juce::PopupMenu::highlightedTextColourId, toJuce(design::textPrimary));
    setColour(juce::Label::textColourId, toJuce(design::textPrimary));
    setColour(juce::ComboBox::backgroundColourId, toJuce(design::surfaceKey));
    setColour(juce::ComboBox::textColourId, toJuce(design::textPrimary));
    setColour(juce::ComboBox::arrowColourId, toJuce(design::textPrimary));
    setColour(juce::ComboBox::outlineColourId, toJuce(design::surfaceGroove));
    setColour(juce::ComboBox::focusedOutlineColourId, toJuce(design::textPrimary));
    setColour(juce::TextButton::buttonColourId, toJuce(design::surfaceKey));
    setColour(juce::TextButton::textColourOffId, toJuce(design::textPrimary));
    setColour(juce::ScrollBar::thumbColourId, toJuce(design::borderControl));
}

// RQ-GUI-003, RQ-DSN-005, RQ-DSN-013, DEC-DSN-005
void ControlLookAndFeel::drawSlider(juce::Graphics& g, Rectangle area, const SliderFigure& figure, float proportion,
                                    ControlState state) const
{
    drawCaption(g, figure.caption, area.withHeight(design::spaceLoose), state.isEnabled);
    const auto control = area.withTrimmedTop(design::spaceLoose);
    drawScale(g, control, figure, toJuce(state.isEnabled ? design::sliderScale : design::textDisabled));
    drawSlot(g, control);

    const auto cap = sliderCap(area, proportion);
    if (!state.isPressed)
    {
        g.setColour(toJuce(design::surfaceGroove).withAlpha(design::materialShadow));
        g.fillRoundedRectangle(cap.translated(design::strokeScaleCentre, design::spaceTight), design::radiusControl);
    }
    drawCap(g, cap, state);
    g.setColour(toJuce(state.isEnabled ? design::sliderDot : design::lightOff));
    g.fillEllipse(circleIn(cap, design::sizeSliderDot));
    if (state.isFocused)
        drawFocus(g, control.reduced(design::strokeFocus));
}

// RQ-GUI-003, RQ-GUI-006, RQ-GUI-020, RQ-DSN-005, RQ-DSN-006, RQ-DSN-013, DEC-DSN-005
void ControlLookAndFeel::drawKey(juce::Graphics& g, Rectangle area, const KeyFigure& figure, ControlState state) const
{
    const auto frame = frameOf(area, figure.light);
    if (figure.light != LightPlace::left)
        drawFrame(g, frame);
    if (figure.light != LightPlace::none)
        drawLight(g, lightCorner(area, figure.light),
                  figure.isLit && state.isEnabled ? LightState::on : LightState::off);

    const auto cap = frame.reduced(design::sizeKeyMargin);
    drawCap(g, cap, state);
    if (state.isFocused)
        drawFocus(g, cap);

    g.setColour(toJuce(state.isEnabled ? figure.accent : design::textDisabledKey));
    if (!figure.wave.empty())
    {
        drawWave(g, cap, figure.wave, figure.text, fonts->caption(design::typeCaptionMinimum));
        return;
    }
    const auto room = cap.reduced(design::strokeBorder, 0);
    if (figure.isCommand)
        g.setFont(fonts->labelStrong());
    else
        g.setFont(fonts->caption(fonts->captionSizeFitting(figure.text, room.getWidth()).value_or(design::typeCaptionMinimum)));
    if (figure.afterArrow.isEmpty())
    {
        g.drawText(figure.text, room, juce::Justification::centred, false);
        return;
    }
    // The arrow is as wide and as high as the space between two controls
    const auto arrow = circleIn(cap, design::spaceDefault);
    g.drawText(figure.text, room.withRight(arrow.getX() - design::spaceTight), juce::Justification::centredRight, false);
    g.drawText(figure.afterArrow, room.withLeft(arrow.getRight() + design::spaceTight), juce::Justification::centredLeft,
               false);
    juce::Path path;
    const float base = figure.isArrowLeft ? arrow.getRight() : arrow.getX();
    const float tip = figure.isArrowLeft ? arrow.getX() : arrow.getRight();
    path.addTriangle({base, arrow.getY()}, {tip, arrow.getCentreY()}, {base, arrow.getBottom()});
    g.fillPath(path);
}

// RQ-DSN-013, FACT-PHO-017
void ControlLookAndFeel::drawKeyFrame(juce::Graphics& g, Rectangle column) const
{
    drawFrame(g, frameOf(column, LightPlace::left));
}

// RQ-GUI-003, RQ-DSN-005, RQ-DSN-009
void ControlLookAndFeel::drawCaption(juce::Graphics& g, const juce::String& text, Rectangle area, bool isEnabled) const
{
    g.setColour(panelText(isEnabled));
    g.setFont(fonts->caption());
    // A caption can be a little wider than its slider, so it is not cut
    const auto line = area.withTrimmedBottom(design::spaceTight).expanded(design::spaceTight, 0);
    g.drawText(text, line, juce::Justification::centredBottom, false);
}

// RQ-GUI-002, RQ-DSN-005, FACT-PHO-016
void ControlLookAndFeel::drawSectionTitle(juce::Graphics& g, const juce::String& title, Rectangle area, bool isEnabled) const
{
    const auto font = fonts->label();
    const float width = juce::GlyphArrangement::getStringWidth(font, title);
    const auto text = area.withSizeKeepingCentre(width + design::spaceDefault, design::typeTitle);
    g.setColour(toJuce(isEnabled ? design::sectionTitle : design::textDisabled));
    g.setFont(font);
    g.drawText(title, text, juce::Justification::centred, false);
    if (text.getX() <= area.getX())
        return;
    g.setColour(toJuce(isEnabled ? design::sectionLine : design::textDisabled));
    fillAround(g, area, text);
}

// RQ-DSN-006, RQ-DSN-014, RQ-GUI-007
void ControlLookAndFeel::drawPartTitle(juce::Graphics& g, const juce::String& word, const juce::String& letter, Rectangle area,
                                       design::Colour accent) const
{
    const auto font = fonts->label();
    const float width = juce::GlyphArrangement::getStringWidth(font, word) + design::strokeBorder;
    const auto content = area.withSizeKeepingCentre(width + design::spaceTight + design::sizePartPlate, design::sizePartPlate);
    const auto plate = content.withLeft(content.getRight() - design::sizePartPlate);
    g.setFont(font);
    g.setColour(toJuce(design::sectionTitle));
    g.drawText(word, content.withWidth(width), juce::Justification::centredLeft, false);
    g.setColour(toJuce(design::surfacePlate));
    g.fillRoundedRectangle(plate, design::radiusControl);
    g.setColour(toJuce(accent));
    g.drawText(letter, plate, juce::Justification::centred, false);
    fillAround(g, area, content.expanded(design::spaceTight, 0));
}

// RQ-DSN-006, RQ-DSN-014
void ControlLookAndFeel::drawLetter(juce::Graphics& g, const juce::String& letter, Rectangle plate, design::Colour accent) const
{
    g.setColour(toJuce(design::surfacePlate));
    g.fillRoundedRectangle(plate, design::radiusControl);
    g.setFont(fonts->title());
    g.setColour(toJuce(accent));
    g.drawText(letter, plate, juce::Justification::centred, false);
}

// RQ-GUI-017, RQ-DSN-005, RQ-DSN-013, FACT-PHO-023
void ControlLookAndFeel::drawDial(juce::Graphics& g, Rectangle area, float angle, ControlState state) const
{
    const auto ring = circleIn(area, design::sizeDialDiameter);
    if (!state.isPressed)
    {
        g.setColour(toJuce(design::surfaceGroove).withAlpha(design::materialShadow));
        g.fillEllipse(ring.translated(design::strokeScaleCentre, design::spaceTight));
    }
    g.setGradientFill(diagonal(ring, design::dialRing, design::surfaceKeyEdge));
    g.fillEllipse(ring);
    g.setColour(toJuce(design::surfaceGroove));
    g.fillEllipse(circleIn(area, design::sizeDialGroove));

    const auto disc = circleIn(area, design::sizeDialDisc);
    if (state.isPressed)
        g.setColour(toJuce(design::surfaceKeyDark));
    else
        g.setGradientFill(diagonal(disc, design::dialDisc, design::surfaceKeyEdge));
    g.fillEllipse(disc);
    const bool isLit = state.isEnabled && state.isOver;
    g.setColour(isLit ? toJuce(design::textPrimary)
                      : toJuce(design::borderHighlight).withAlpha(design::materialHighlight));
    g.drawEllipse(disc, design::strokeBorder);

    const auto place = juce::Point<float>{design::sizeDialDimpleAcross, design::sizeDialDimpleDown}.transformedBy(
        juce::AffineTransform::rotation(angle));
    const auto dimple = circleIn(disc + place, design::sizeDialDimple);
    g.setGradientFill(diagonal(dimple, design::surfaceGroove, state.isEnabled ? design::dialDimple : design::lightOff));
    g.fillEllipse(dimple);
    if (state.isFocused)
    {
        g.setColour(toJuce(design::textPrimary));
        g.drawEllipse(ring.expanded(design::strokeFocus / 2), design::strokeFocus);
    }
}

// RQ-GUI-003, FACT-PHO-024
Rectangle ControlLookAndFeel::sliderCap(Rectangle area, float proportion)
{
    const auto path = area.withTrimmedTop(design::spaceLoose).reduced(0, design::sizeSliderEnd);
    const juce::Point<float> centre{path.getCentreX(), path.getBottom() - proportion * path.getHeight()};
    return Rectangle{design::sizeSliderCap, design::sizeSliderCap}.withCentre(centre);
}

// RQ-GUI-003: the pointer and the middle of the cap are at the same height.
juce::Slider::SliderLayout ControlLookAndFeel::getSliderLayout(juce::Slider& slider)
{
    const auto control = slider.getLocalBounds().withTrimmedTop(static_cast<int>(design::spaceLoose));
    juce::Slider::SliderLayout layout;
    layout.sliderBounds = control.reduced(0, static_cast<int>(design::sizeSliderEnd));
    return layout;
}

// RQ-DSN-009, RQ-DSN-015, RQ-GUI-014
juce::Font ControlLookAndFeel::getPopupMenuFont()
{
    return fonts->menu();
}

// RQ-STA-016, RQ-DSN-005
void ControlLookAndFeel::getIdealPopupMenuItemSize(const juce::String& text, bool isSeparator, int standardMenuItemHeight,
                                                   int& idealWidth, int& idealHeight)
{
    const int height = standardMenuItemHeight > 0 ? standardMenuItemHeight : static_cast<int>(design::sizeTargetMinimum);
    LookAndFeel_V4::getIdealPopupMenuItemSize(text, isSeparator, height, idealWidth, idealHeight);
}

// RQ-STA-013, RQ-DSN-009, RQ-DSN-015
juce::Font ControlLookAndFeel::getComboBoxFont(juce::ComboBox&)
{
    return fonts->menu();
}

// RQ-STA-013, RQ-DSN-009, RQ-DSN-015
juce::Font ControlLookAndFeel::getTextButtonFont(juce::TextButton&, int)
{
    return fonts->menu();
}

// RQ-STA-016, DEC-STA-003
int ControlLookAndFeel::getDefaultMenuBarHeight()
{
    return static_cast<int>(design::sizeTargetMinimum);
}

// RQ-STA-016, RQ-DSN-009, RQ-DSN-015
juce::Font ControlLookAndFeel::getMenuBarFont(juce::MenuBarComponent&, int, const juce::String&)
{
    return fonts->menu();
}

// RQ-STA-016
int ControlLookAndFeel::getMenuBarItemWidth(juce::MenuBarComponent&, int, const juce::String& itemText)
{
    return juce::roundToInt(juce::GlyphArrangement::getStringWidth(fonts->menu(), itemText) + 2 * design::spaceDefault);
}

// RQ-STA-016, DEC-STA-003
void ControlLookAndFeel::drawMenuBarBackground(juce::Graphics& g, int, int, bool, juce::MenuBarComponent&)
{
    g.fillAll(toJuce(design::surfacePanel));
}

// RQ-STA-016, RQ-DSN-005: the states of the menus of the window.
void ControlLookAndFeel::drawMenuBarItem(juce::Graphics& g, int width, int height, int, const juce::String& itemText,
                                         bool isMouseOverItem, bool isMenuOpen, bool, juce::MenuBarComponent& menuBar)
{
    const bool isEnabled = menuBar.isEnabled();
    if (isEnabled && (isMouseOverItem || isMenuOpen))
        g.fillAll(toJuce(design::surfaceKeyLight));
    g.setColour(panelText(isEnabled));
    g.setFont(fonts->menu());
    g.drawText(itemText, juce::Rectangle<int>(width, height), juce::Justification::centred, false);
}

} // namespace superjx::plugin::ui
