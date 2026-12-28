// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/AboutWindow.hpp"

#include "plugin/Inventory.hpp"
#include "plugin/ui/AboutView.hpp"
#include "plugin/ui/DependenciesView.hpp"

namespace superjx::plugin::ui
{

namespace
{

constexpr auto aboutTitle = "About SuperJX";
constexpr auto dependenciesTitle = "Dependencies";

} // namespace

// RQ-GUI-022, DEC-GUI-008
AboutWindow::AboutWindow(juce::Component& beside, const std::function<void()>& closeWindow)
    : InfoWindow(aboutTitle, std::make_unique<AboutView>(closeWindow, [this] { showDependencies(); }), beside, closeWindow)
{
}

// RQ-GUI-023, DEC-GUI-008
void AboutWindow::showDependencies()
{
    if (dependencies == nullptr)
        dependencies = std::make_unique<InfoWindow>(dependenciesTitle,
                                                    std::make_unique<DependenciesView>(componentsOf(inventoryText())), *this,
                                                    [this] { callLater(*this, [this] { dependencies.reset(); }); });
    dependencies->toFront(true);
}

} // namespace superjx::plugin::ui
