// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/DependenciesView.hpp"

#include "design/Tokens.hpp"
#include "plugin/ui/Colours.hpp"

#include <algorithm>
#include <functional>
#include <numeric>
#include <utility>

namespace superjx::plugin::ui
{

namespace
{

/// Headings of the columns, in their order (RQ-GUI-023).
constexpr std::array<const char*, DependenciesView::columnCount> headings{"Component", "Version", "Licence", "Website"};
constexpr std::array fields{&ComponentEntry::name, &ComponentEntry::version, &ComponentEntry::licence, &ComponentEntry::website};
constexpr auto noValue = "-";

/// Whole units of a token (RQ-DSN-003).
constexpr int units(float length)
{
    return static_cast<int>(length);
}

constexpr int margin = units(design::spaceLoose);
constexpr int rowHeight = units(design::sizeTargetMinimum);

/// Draws one text in each column of a row (RQ-GUI-023).
void drawRow(juce::Graphics& g, juce::Rectangle<int> row, const std::array<int, DependenciesView::columnCount>& widths,
             const std::function<juce::String(std::size_t)>& textIn)
{
    for (std::size_t column = 0; column < widths.size(); ++column)
        g.drawText(textIn(column), row.removeFromLeft(widths[column]), juce::Justification::centredLeft, false);
}

} // namespace

// RQ-GUI-023, DEC-GUI-011: a column has the width of its longest text, and the window that of its columns
DependenciesView::DependenciesView(ComponentList components) : list(std::move(components)), table({}, this)
{
    setLookAndFeel(&look.get());
    const auto font = look->getPopupMenuFont();
    for (std::size_t column = 0; column < columnCount; ++column)
    {
        widths[column] = juce::GlyphArrangement::getStringWidthInt(font, headings[column]);
        for (int row = 0; row < rowCount(); ++row)
            widths[column] = std::max(widths[column], juce::GlyphArrangement::getStringWidthInt(font, cell(row, column)));
        widths[column] += margin;
    }

    table.setComponentID("components");
    table.setTitle("Components");
    table.setRowHeight(rowHeight);
    table.setColour(juce::ListBox::backgroundColourId, toJuce(design::surfacePanelDark));
    addChildComponent(table);
    table.setVisible(list.fault.isEmpty());

    const int width = std::max({units(design::layoutColumnWidth),
                                std::accumulate(widths.begin(), widths.end(), look->getDefaultScrollbarWidth()) + 2 * margin,
                                juce::GlyphArrangement::getStringWidthInt(font, list.fault) + 2 * margin});
    const int top = margin + rowHeight + units(design::spaceTight);
    const int height = std::min(units(design::layoutColumnWidth), top + std::max(rowCount(), 1) * rowHeight + margin);
    setSize(width, height);
    table.setBounds(margin, top, width - 2 * margin, height - top - margin);
}

// DEC-DSN-005: JUCE wants no component to refer to a LookAndFeel that goes.
DependenciesView::~DependenciesView()
{
    table.setModel(nullptr);
    setLookAndFeel(nullptr);
}

// RQ-GUI-023
int DependenciesView::rowCount() const noexcept
{
    return static_cast<int>(list.components.size());
}

// RQ-GUI-023
juce::String DependenciesView::cell(int row, std::size_t column) const
{
    const auto& text = list.components[static_cast<std::size_t>(row)].*fields[column];
    return text.isEmpty() ? juce::String(noValue) : text;
}

// RQ-GUI-023
int DependenciesView::columnWidth(std::size_t column) const
{
    return widths[column];
}

// RQ-GUI-023
juce::String DependenciesView::message() const
{
    return list.fault;
}

// RQ-GUI-023, DEC-GUI-011
void DependenciesView::paint(juce::Graphics& g)
{
    g.fillAll(toJuce(design::surfacePanelDark));
    g.setFont(look->getPopupMenuFont());
    auto area = getLocalBounds().reduced(margin);
    const auto top = area.removeFromTop(rowHeight);
    if (message().isNotEmpty())
    {
        g.setColour(toJuce(design::textPrimary));
        g.drawText(message(), top, juce::Justification::centredLeft, false);
        return;
    }
    g.setColour(toJuce(design::textDisabled));
    drawRow(g, top, widths, [](std::size_t column) { return juce::String(headings[column]); });
    g.setColour(toJuce(design::borderControl));
    g.fillRect(area.removeFromTop(units(design::strokeBorder)));
}

// RQ-GUI-023
int DependenciesView::getNumRows()
{
    return rowCount();
}

// RQ-GUI-023: a row is not chosen, it is only read
void DependenciesView::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool)
{
    if (!juce::isPositiveAndBelow(row, rowCount()))
        return;
    g.setColour(toJuce(design::textPrimary));
    g.setFont(look->getPopupMenuFont());
    drawRow(g, {width, height}, widths, [this, row](std::size_t column) { return cell(row, column); });
}

// RQ-GUI-023: for screen readers
juce::String DependenciesView::getNameForRow(int row)
{
    juce::StringArray texts;
    for (std::size_t column = 0; column < columnCount; ++column)
        texts.add(cell(row, column));
    return texts.joinIntoString(", ");
}

} // namespace superjx::plugin::ui
