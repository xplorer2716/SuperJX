// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/SegmentDisplay.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/Glass.hpp"
#include "plugin/ui/Grain.hpp"
#include "plugin/ui/PixelImage.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace superjx::plugin::ui
{

namespace
{

// Corners of the reflection on the main glass, as fractions of its width: those of the mockup (RQ-DSN-013, section 2.8 of
// FTR-DSN-001)
constexpr float reflectionTopStart = 0.60F;
constexpr float reflectionTopEnd = 0.86F;
constexpr float reflectionBottomStart = 0.48F;
constexpr float reflectionBottomEnd = 0.74F;

/// Fills a shape with four corners (RQ-DSN-013).
void fillCorners(juce::Graphics& g, design::Colour colour, juce::Point<float> first, juce::Point<float> second,
                 juce::Point<float> third, juce::Point<float> fourth)
{
    juce::Path path;
    path.addQuadrilateral(first.x, first.y, second.x, second.y, third.x, third.y, fourth.x, fourth.y);
    g.setColour(toJuce(colour));
    g.fillPath(path);
}

} // namespace

// RQ-DSN-007, RQ-GUI-008, RQ-GUI-012: the size is that of section 2.7 of FTR-DSN-001.
SegmentDisplay::SegmentDisplay(DisplayKind kind) : measures(measuresOf(kind))
{
    setSize(juce::roundToInt(measures.width()), juce::roundToInt(measures.height()));
}

// RQ-GUI-008, RQ-GUI-016: the same text again asks for no drawing.
void SegmentDisplay::setLine(int line, const juce::String& text)
{
    jassert(line >= 0 && line < measures.rows);
    if (lines[line] == text)
        return;
    while (lines.size() <= line)
        lines.add({});
    lines.set(line, text);
    characters = {};
    repaint();
}

// RQ-GUI-008, RQ-GUI-012
juce::String SegmentDisplay::line(int line) const
{
    return lines[line];
}

// RQ-SYC-001, RQ-GUI-016: the same number again asks for no drawing.
void SegmentDisplay::setNumber(const juce::String& text)
{
    if (programNumber == text)
        return;
    programNumber = text;
    characters = {};
    repaint();
}

// RQ-SYC-001
const juce::String& SegmentDisplay::number() const noexcept
{
    return programNumber;
}

// RQ-SYC-002, RQ-SYC-003
void SegmentDisplay::allowNumberChoice(std::function<void()> whenClicked)
{
    onNumberClick = std::move(whenClicked);
}

// RQ-SYC-002, RQ-SYC-003, RQ-DSN-012: the cells of the number, in the whole height that its line has.
juce::Rectangle<int> SegmentDisplay::numberArea() const
{
    const float side = measures.bevel + measures.strip + measures.padding;
    const float width = static_cast<float>(measures.numberColumns) * measures.cellWidth;
    return juce::Rectangle<float>{measures.width() - side - width, 0, width, measures.height() / static_cast<float>(measures.rows)}
        .toNearestInt();
}

// RQ-GUI-011, RQ-GUI-024
juce::Rectangle<int> SegmentDisplay::nameArea() const
{
    const auto number = numberArea();
    return number.withLeft(0).withRight(number.getX());
}

// RQ-SYC-001
juce::String SegmentDisplay::shownLine(int line) const
{
    return shownLines()[line];
}

// RQ-DSN-007, RQ-GUI-016, FACT-PHO-064
void SegmentDisplay::setEditMark(int line, int column, bool isMarked)
{
    jassert(line >= 0 && line < measures.rows && column >= 0 && column < measures.columns);
    const juce::Point<int> cell{column, line};
    const auto found = std::ranges::find(editMarks, cell);
    if ((found != editMarks.end()) == isMarked)
        return;
    if (isMarked)
        editMarks.push_back(cell);
    else
        editMarks.erase(found);
    characters = {};
    repaint();
}

// RQ-GUI-011, RQ-GUI-013, DEC-GUI-006
void SegmentDisplay::allowEntry(std::size_t greatestLength, std::function<void(const std::string&)> whenEntered)
{
    greatestNameLength = greatestLength;
    onNameEntered = std::move(whenEntered);
    if (greatestNameLength == 0)
        giveUpEntry();
}

// RQ-GUI-011
void SegmentDisplay::giveUpEntry()
{
    endEntry(false);
}

// RQ-GUI-011
const std::optional<NameEntry>& SegmentDisplay::entry() const noexcept
{
    return nameEntry;
}

// RQ-DSN-013, DEC-DSN-010: light from the upper left (section 2.4 of FTR-DSN-001).
void SegmentDisplay::paintSurroundings(juce::Graphics& g) const
{
    if (isRaised())
    {
        constexpr int reach = static_cast<int>(design::spaceDefault);
        const juce::Point<int> shift{static_cast<int>(design::strokeBorder), static_cast<int>(design::spaceTight)};
        juce::DropShadow(toJuce(design::surfaceGroove).withAlpha(design::materialShadow), reach, shift)
            .drawForRectangle(g, getBounds());
        return;
    }
    drawLineBelow(g, getBounds().toFloat());
}

// RQ-DSN-007, RQ-DSN-013
void SegmentDisplay::paint(juce::Graphics& g)
{
    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    if (isRaised())
        paintRaisedFrame(g, scale);
    else
        paintFlatFrame(g);
    paintCharacters(g, scale);
    if (isPointerOnNumber && isEnabled())
        paintBar(g, scale, measures.columns - measures.numberColumns, measures.numberColumns);
    if (!nameEntry)
        return;
    paintCursor(g, scale);
    constexpr float middleOfRing = design::strokeFocus / 2;
    const auto ring = getLocalBounds().toFloat().reduced(middleOfRing); // the ring of the keyboard, on the frame
    g.setColour(toJuce(design::textPrimary));
    g.drawRoundedRectangle(ring, design::radiusControl, design::strokeFocus);
}

// RQ-DSN-014
void SegmentDisplay::mouseEnter(const juce::MouseEvent&)
{
    setPointerOver(true);
}

// RQ-DSN-014
void SegmentDisplay::mouseExit(const juce::MouseEvent&)
{
    setPointerOver(false);
    setPointerOnNumber(false);
}

// RQ-SYC-002, RQ-SYC-003, RQ-DSN-014
void SegmentDisplay::mouseMove(const juce::MouseEvent& event)
{
    setPointerOnNumber(isOnNumber(event.position));
}

// RQ-SYC-002, RQ-SYC-003
void SegmentDisplay::mouseUp(const juce::MouseEvent& event)
{
    if (isEnabled() && isOnNumber(event.position) && isOnNumber(event.mouseDownPosition))
        onNumberClick();
}

// RQ-GUI-011, RQ-SYC-002
void SegmentDisplay::mouseDoubleClick(const juce::MouseEvent& event)
{
    const float firstLineEnd = measures.height() / static_cast<float>(measures.rows);
    if (event.position.y < firstLineEnd && !isOnNumber(event.position))
        startEntry();
}

// RQ-GUI-011, DEC-GUI-006: the keys that type nothing are kept too, so that the host does not act on them during the entry.
bool SegmentDisplay::keyPressed(const juce::KeyPress& key)
{
    if (!nameEntry)
        return false;
    const auto code = key.getKeyCode();
    if (code == juce::KeyPress::returnKey)
        endEntry(true);
    else if (code == juce::KeyPress::escapeKey)
        giveUpEntry();
    else
    {
        if (code == juce::KeyPress::backspaceKey)
            nameEntry->eraseBefore();
        else if (code == juce::KeyPress::deleteKey)
            nameEntry->eraseAfter();
        else if (code == juce::KeyPress::leftKey)
            nameEntry->moveLeft();
        else if (code == juce::KeyPress::rightKey)
            nameEntry->moveRight();
        else if (code == juce::KeyPress::homeKey)
            nameEntry->moveToStart();
        else if (code == juce::KeyPress::endKey)
            nameEntry->moveToEnd();
        else
            nameEntry->type(static_cast<char32_t>(key.getTextCharacter()));
        showEntry();
    }
    return true;
}

// RQ-GUI-011
void SegmentDisplay::focusLost(FocusChangeType)
{
    giveUpEntry();
}

// RQ-DSN-005, RQ-GUI-013
void SegmentDisplay::enablementChanged()
{
    if (!isEnabled())
        giveUpEntry();
    characters = {};
    repaint();
}

// RQ-DSN-013
bool SegmentDisplay::isRaised() const
{
    return measures.bevel > 0;
}

// RQ-DSN-007, RQ-DSN-013: what the characters light, without the frame.
juce::Rectangle<float> SegmentDisplay::glassArea() const
{
    const auto bounds = getLocalBounds().toFloat();
    return isRaised() ? bounds.reduced(measures.bevel + measures.strip, measures.bevel) : bounds.reduced(design::strokeBorder);
}

// RQ-DSN-013, FACT-PHO-013: four bevels, two strips, and a glass with a faint reflection.
void SegmentDisplay::paintRaisedFrame(juce::Graphics& g, float scale)
{
    const auto frame = getLocalBounds().toFloat();
    const auto inside = frame.reduced(measures.bevel);
    g.setColour(toJuce(design::surfaceBezelBottom)); // bevels of the right and of the bottom
    g.fillRect(frame);
    fillCorners(g, design::surfaceBezelTop, frame.getTopLeft(), frame.getTopRight(), inside.getTopRight(),
                inside.getTopLeft());
    fillCorners(g, design::surfaceBezelSide, frame.getTopLeft(), inside.getTopLeft(), inside.getBottomLeft(),
                frame.getBottomLeft());
    g.setColour(toJuce(design::borderHighlight).withAlpha(design::materialHighlight));
    g.fillRect(frame.withHeight(design::strokeBorder));

    paintStrip(g, inside.withWidth(measures.strip), scale);
    paintStrip(g, inside.withLeft(inside.getRight() - measures.strip), scale);
    const auto glass = glassArea();
    fillGlass(g, glass, 0);
    const auto pixels = (glass * scale).getSmallestIntegerContainer();
    if (texture.getWidth() != pixels.getWidth() || texture.getHeight() != pixels.getHeight())
        texture = glassTexture(pixels.getWidth(), pixels.getHeight(), scale);
    {
        const juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(glass.toNearestInt());
        drawPixels(g, texture, glass.getPosition() * scale, scale);
    }

    const auto across = [&glass](float share) { return glass.getX() + share * glass.getWidth(); };
    juce::Path band;
    band.addQuadrilateral(across(reflectionTopStart), glass.getY(), across(reflectionTopEnd), glass.getY(),
                          across(reflectionBottomEnd), glass.getBottom(), across(reflectionBottomStart), glass.getBottom());
    g.setColour(toJuce(design::textPrimary).withAlpha(design::materialReflection));
    g.fillPath(band);

    drawLineBelow(g, inside);
}

// RQ-DSN-013, RQ-DSN-014: an edge without relief, that answers to the pointer.
void SegmentDisplay::paintFlatFrame(juce::Graphics& g) const
{
    drawFlatGlass(g, getLocalBounds().toFloat(), isPointerOver && isEnabled());
}

// RQ-DSN-013, FACT-PHO-013: the gradient goes from one corner to the other, whatever the proportions of the strip.
void SegmentDisplay::paintStrip(juce::Graphics& g, juce::Rectangle<float> area, float scale)
{
    juce::ColourGradient gradient(toJuce(design::surfaceStripLight), 0, 0, toJuce(design::surfaceStripDark), 1, 1, false);
    constexpr double halfway = 0.5;
    gradient.addColour(halfway, toJuce(design::surfaceStrip));
    juce::FillType fill(gradient);
    fill.transform = juce::AffineTransform::scale(area.getWidth(), area.getHeight()).translated(area.getPosition());
    g.setFillType(fill);
    g.fillRect(area);

    const int width = static_cast<int>(std::ceil(area.getWidth() * scale));
    const int height = static_cast<int>(std::ceil(area.getHeight() * scale));
    if (grain.getWidth() != width || grain.getHeight() != height)
        grain = grainImage(width, height, design::materialStripGrain);
    const juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(area.toNearestInt());
    drawPixels(g, grain, area.getPosition() * scale, scale);
}

// RQ-DSN-007, RQ-DSN-005, RQ-DSN-008: an unavailable display has no light, so its characters have the colour of an
// unavailable caption and no glow (section 3 of FTR-DSN-001).
void SegmentDisplay::paintCharacters(juce::Graphics& g, float scale)
{
    const auto grid = gridAt(measures, scale);
    if (characters.isNull() || !juce::approximatelyEqual(charactersScale, scale))
    {
        const auto phosphor = toJuce(design::displayPhosphor);
        const auto light = [&](float level) { return phosphor.withAlpha(isEnabled() ? level : 0); };
        const SegmentColours colours{phosphor.withAlpha(design::displayUnlit)
                                         .overlaidWith(toJuce(design::displayUnlitSegment).withAlpha(design::displayUnlitVeil)),
                                     light(design::displayHazeLevel), light(design::displayGlowLevel),
                                     toJuce(isEnabled() ? design::displayPhosphorCore : design::textDisabled)};
        characters = painter.paint(shownLines(), editMarks, measures, grid, colours);
        charactersScale = scale;
    }
    const int margin = CharacterPainter::marginFor(grid.cellWidth);
    const juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(glassArea().toNearestInt()); // the haze lights neither the frame nor the edge
    drawPixels(g, characters, juce::Point<int>(grid.left - margin, grid.top - margin).toFloat(), scale);
}

// RQ-GUI-011, RQ-DSN-005: a bar at the bottom of the cell of the next character, on its last one when the name is full.
void SegmentDisplay::paintCursor(juce::Graphics& g, float scale) const
{
    paintBar(g, scale, static_cast<int>(std::min(nameEntry->cursor(), greatestNameLength - 1)), 1);
}

// RQ-GUI-011, RQ-SYC-002, RQ-DSN-005, RQ-DSN-014: at the bottom of some cells of the first line.
void SegmentDisplay::paintBar(juce::Graphics& g, float scale, int firstColumn, int count) const
{
    const auto grid = gridAt(measures, scale);
    const float thickness = design::displaySegmentStroke * static_cast<float>(grid.cellWidth);
    const juce::Rectangle<int> cell{grid.left + firstColumn * grid.cellWidth, grid.top, count * grid.cellWidth, grid.cellHeight};
    const auto bar = cell.toFloat().withTop(static_cast<float>(cell.getBottom()) - thickness);
    g.setColour(toJuce(design::displayPhosphorCore));
    g.fillRect(bar / scale);
}

// RQ-GUI-011, DEC-GUI-006
void SegmentDisplay::startEntry()
{
    if (nameEntry || greatestNameLength == 0 || !isEnabled())
        return;
    nameEntry.emplace(lines[0].toStdString(), greatestNameLength);
    setWantsKeyboardFocus(true);
    grabKeyboardFocus();
    showEntry();
}

// RQ-GUI-011: the entry is closed first, since what follows can change the line or move the keyboard.
void SegmentDisplay::endEntry(bool isAccepted)
{
    if (!nameEntry)
        return;
    const auto name = std::exchange(nameEntry, std::nullopt)->text();
    setWantsKeyboardFocus(false);
    giveAwayKeyboardFocus();
    showEntry();
    if (isAccepted && onNameEntered)
        onNameEntered(name);
}

// RQ-GUI-011
void SegmentDisplay::showEntry()
{
    characters = {};
    repaint();
}

// RQ-GUI-011, RQ-SYC-001, DEC-GUI-006: the characters typed keep the place and the segments of the name, and the number its own.
juce::StringArray SegmentDisplay::shownLines() const
{
    auto shown = lines;
    if (nameEntry)
        shown.set(0, nameEntry->text());
    if (programNumber.isNotEmpty())
    {
        const int columnsOfName = measures.columns - measures.numberColumns;
        shown.set(0, shown[0].substring(0, columnsOfName).paddedRight(' ', columnsOfName)
                         + programNumber.paddedLeft(' ', measures.numberColumns));
    }
    return shown;
}

// RQ-DSN-014: the main display does not react.
void SegmentDisplay::setPointerOver(bool isOver)
{
    isPointerOver = isOver;
    if (!isRaised())
        repaint();
}

// RQ-SYC-002, RQ-SYC-003
bool SegmentDisplay::isOnNumber(juce::Point<float> place) const
{
    return onNumberClick && numberArea().toFloat().contains(place);
}

// RQ-DSN-014
void SegmentDisplay::setPointerOnNumber(bool isOn)
{
    if (std::exchange(isPointerOnNumber, isOn) != isOn)
        repaint();
}

} // namespace superjx::plugin::ui
