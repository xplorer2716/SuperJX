// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "plugin/ComponentList.hpp"
#include "plugin/ui/ControlLookAndFeel.hpp"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <cstddef>

namespace superjx::plugin::ui
{

/// Content of the window of the third-party components: one row for each, or the reason why there is none.
class DependenciesView final : public juce::Component, private juce::ListBoxModel
{
public:
    /// Component, version, licence, website.
    static constexpr std::size_t columnCount = 4;

    explicit DependenciesView(ComponentList components);
    ~DependenciesView() override;

    [[nodiscard]] int rowCount() const noexcept;

    /// Text of a cell; a dash if the component has no value there.
    [[nodiscard]] juce::String cell(int row, std::size_t column) const;
    [[nodiscard]] int columnWidth(std::size_t column) const;

    /// Why there is no list; empty if there is one.
    [[nodiscard]] juce::String message() const;

    void paint(juce::Graphics& g) override;

private:
    // ListBoxModel
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool isSelected) override;
    juce::String getNameForRow(int row) override;

    const ComponentList list;
    juce::SharedResourcePointer<ControlLookAndFeel> look;
    std::array<int, columnCount> widths{};
    juce::ListBox table;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DependenciesView)
};

} // namespace superjx::plugin::ui
