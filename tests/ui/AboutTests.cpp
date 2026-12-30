// SPDX-License-Identifier: AGPL-3.0-or-later
#include "WindowBench.hpp"
#include "design/Tokens.hpp"
#include "plugin/Inventory.hpp"
#include "plugin/Version.hpp"
#include "plugin/ui/AboutView.hpp"
#include "plugin/ui/AboutWindow.hpp"
#include "plugin/ui/ApplicationContent.hpp"
#include "plugin/ui/DependenciesView.hpp"
#include "plugin/ui/Wordmark.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace design = superjx::design;
using namespace superjx;
using namespace superjx::plugin;
using namespace superjx::plugin::ui;
using superjx::tests::WindowBench;

namespace
{

constexpr auto aboutEntry = "About SuperJX...";
constexpr auto aboutTitle = "About SuperJX";
constexpr auto dependenciesTitle = "Dependencies";

/// Windows on the screen with a title (RQ-GUI-022).
std::vector<juce::Component*> windowsNamed(const juce::String& title)
{
    std::vector<juce::Component*> found;
    auto& desktop = juce::Desktop::getInstance();
    for (int index = 0; index < desktop.getNumComponents(); ++index)
        if (desktop.getComponent(index)->getName() == title)
            found.push_back(desktop.getComponent(index));
    return found;
}

/// Last entry of a menu (RQ-GUI-022).
juce::PopupMenu::Item lastOf(const juce::PopupMenu& menu)
{
    juce::PopupMenu::Item last;
    juce::PopupMenu::MenuItemIterator iterator(menu);
    while (iterator.next())
        last = iterator.getItem();
    return last;
}

/// Click on a component (RQ-GUI-022).
void click(juce::Component& component, juce::Point<float> place)
{
    const juce::MouseEvent event{juce::Desktop::getInstance().getMainMouseSource(), place, juce::ModifierKeys(), 0, 0, 0, 0, 0,
                                 &component, &component, {}, place, {}, 1, false};
    component.mouseUp(event);
}

/// Child with an identifier, of a type (RQ-GUI-022).
template <typename Type>
Type& child(const juce::Component& parent, const juce::String& identifier)
{
    auto* const found = dynamic_cast<Type*>(parent.findChildWithID(identifier));
    INFO("child " << identifier);
    REQUIRE(found != nullptr);
    return *found;
}

} // namespace

SCENARIO("The About window tells the version, the author, the address and the licence", "[RQ-GUI-022][RQ-BLD-010]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    GIVEN("its content")
    {
        int closings = 0;
        int lists = 0;
        AboutView view([&closings] { ++closings; }, [&lists] { ++lists; });
        THEN("the version is the full form")
        {
            CHECK(child<juce::Label>(view, "version").getText() == juce::String("Version ") + fullVersion());
        }
        THEN("each address opens in the browser")
        {
            for (const auto& [identifier, address] :
                 {std::pair{"author", "https://github.com/xplorer2716"}, {"project", "https://github.com/xplorer2716/SuperJX"},
                  {"licence", "https://www.gnu.org/licenses/agpl-3.0.html"}})
            {
                const auto& link = child<juce::HyperlinkButton>(view, identifier);
                CHECK(link.getURL().toString(true) == address);
                CHECK(link.getButtonText() == address);
            }
        }
        THEN("the notice names the licence")
        {
            CHECK(child<juce::Label>(view, "notice").getText().contains("GNU Affero General Public License"));
        }
        THEN("no text is cut nor squeezed")
        {
            for (auto* const part : view.getChildren())
            {
                INFO("part " << part->getComponentID());
                CHECK(view.getLocalBounds().contains(part->getBounds()));
                CHECK(part->getHeight() >= static_cast<int>(design::typeMenu));
                if (const auto* label = dynamic_cast<juce::Label*>(part))
                {
                    CHECK(label->getMinimumHorizontalScale() == 1.0F);
                    juce::AttributedString text(label->getText());
                    text.setFont(label->getFont());
                    juce::TextLayout layout;
                    const auto room = label->getBorderSize().subtractedFrom(label->getLocalBounds());
                    layout.createLayout(text, static_cast<float>(room.getWidth()));
                    CHECK(layout.getHeight() <= static_cast<float>(room.getHeight()));
                    CHECK(layout.getWidth() <= static_cast<float>(room.getWidth()));
                }
                else if (const auto* button = dynamic_cast<juce::Button*>(part))
                {
                    const auto font = view.getLookAndFeel().getPopupMenuFont();
                    CHECK(juce::GlyphArrangement::getStringWidth(font, button->getButtonText())
                          <= static_cast<float>(button->getWidth()));
                }
            }
        }
        THEN("the firmware is named below the wordmark, smaller than the line above it")
        {
            auto& firmware = child<juce::Label>(view, "firmware");
            CHECK(firmware.getText() == "for Vecoven 3.x firmware");
            CHECK(firmware.getFont().getHeightInPoints() == design::typeWordmarkNote);
            CHECK(design::typeWordmarkNote < design::typeLabel);
            CHECK(firmware.getBottom() <= child<juce::Label>(view, "version").getY());
        }
        THEN("no part covers another")
        {
            const auto& parts = view.getChildren();
            for (int one = 0; one < parts.size(); ++one)
                for (int other = one + 1; other < parts.size(); ++other)
                    CHECK_FALSE(parts[one]->getBounds().intersects(parts[other]->getBounds()));
        }
        THEN("the wordmark is that of the editor window")
        {
            const auto shown = view.createComponentSnapshot(view.getLocalBounds());
            juce::Image expected(juce::Image::ARGB, shown.getWidth(), shown.getHeight(), true);
            {
                juce::Graphics g(expected);
                g.fillAll(shown.getPixelAt(0, 0));
                drawWordmark(g, {design::spaceLoose, design::spaceLoose});
            }
            int different = 0;
            const int bottom = child<juce::Label>(view, "firmware").getY();
            for (int y = 0; y < bottom; ++y)
                for (int x = 0; x < shown.getWidth(); ++x)
                    different += shown.getPixelAt(x, y) == expected.getPixelAt(x, y) ? 0 : 1;
            CHECK(different == 0);
        }
        WHEN("its background is clicked")
        {
            click(view, {1, 1});
            THEN("it asks to be closed")
            {
                CHECK(closings == 1);
            }
        }
        WHEN("the key of the components is pressed")
        {
            child<juce::TextButton>(view, "dependencies").onClick();
            THEN("their list is asked for")
            {
                CHECK(lists == 1);
                CHECK(closings == 0);
            }
        }
    }
}

SCENARIO("Both menus open one About window", "[RQ-GUI-022][RQ-GUI-014][RQ-STA-016][DEC-GUI-008][DEC-GUI-009]")
{
    GIVEN("the window of the plugin")
    {
        WindowBench bench;
        const auto entry = lastOf(bench.canvas().connection().menu());
        THEN("the menu of the connection state ends with the entry")
        {
            CHECK(entry.text == aboutEntry);
            CHECK(windowsNamed(aboutTitle).empty());
        }
        WHEN("it is chosen twice")
        {
            REQUIRE(entry.action);
            entry.action();
            const auto first = windowsNamed(aboutTitle);
            entry.action();
            THEN("there is one window, above that of the host, and it blocks nothing")
            {
                REQUIRE(first.size() == 1);
                CHECK(windowsNamed(aboutTitle) == first);
                CHECK(first.front()->isVisible());
                CHECK(first.front()->isAlwaysOnTop());
                CHECK_FALSE(first.front()->isCurrentlyModal());
            }
            AND_WHEN("the window of the plugin is closed")
            {
                bench.window->showAbout();
                bench.window.reset();
                THEN("it closes too")
                {
                    CHECK(windowsNamed(aboutTitle).empty());
                }
            }
            AND_WHEN("Escape is pressed")
            {
                CHECK(first.front()->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)));
                WindowBench::runPending();
                THEN("it closes")
                {
                    CHECK(windowsNamed(aboutTitle).empty());
                }
            }
            AND_WHEN("its close button is used")
            {
                dynamic_cast<juce::DocumentWindow&>(*first.front()).closeButtonPressed();
                WindowBench::runPending();
                THEN("it closes")
                {
                    CHECK(windowsNamed(aboutTitle).empty());
                }
            }
        }
    }
    GIVEN("the application")
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        Processor processor;
        ApplicationContent content(processor, [] { return juce::Rectangle<int>(); });
        const auto names = content.menu().getMenuBarNames();
        THEN("its last menu is Help, with the entry alone")
        {
            CHECK(names[names.size() - 1] == "Help");
            const auto help = content.menu().getMenuForIndex(names.size() - 1, "Help");
            CHECK(help.getNumItems() == 1);
            CHECK(lastOf(help).text == aboutEntry);
        }
        WHEN("it is chosen")
        {
            const auto entry = lastOf(content.menu().getMenuForIndex(names.size() - 1, "Help"));
            REQUIRE(entry.action);
            entry.action();
            THEN("the window is shown")
            {
                CHECK(windowsNamed(aboutTitle).size() == 1);
            }
        }
    }
}

SCENARIO("The About window opens the list of the components", "[RQ-GUI-023][DEC-GUI-008]")
{
    GIVEN("the About window")
    {
        WindowBench bench;
        bench.window->showAbout();
        auto* const about = dynamic_cast<AboutWindow*>(windowsNamed(aboutTitle).front());
        REQUIRE(about != nullptr);
        WHEN("the list is asked for twice")
        {
            about->showDependencies();
            about->showDependencies();
            THEN("there is one window")
            {
                CHECK(windowsNamed(dependenciesTitle).size() == 1);
            }
            AND_WHEN("the window of the plugin is closed")
            {
                bench.window.reset();
                THEN("all are closed")
                {
                    CHECK(windowsNamed(dependenciesTitle).empty());
                    CHECK(windowsNamed(aboutTitle).empty());
                }
            }
            AND_WHEN("Escape is pressed in the list")
            {
                CHECK(windowsNamed(dependenciesTitle).front()->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)));
                WindowBench::runPending();
                THEN("the list alone is closed")
                {
                    CHECK(windowsNamed(dependenciesTitle).empty());
                    CHECK(windowsNamed(aboutTitle).size() == 1);
                }
            }
        }
    }
}

SCENARIO("The list shows each component in four columns", "[RQ-GUI-023]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    GIVEN("the components of the build")
    {
        const auto list = componentsOf(inventoryText());
        const DependenciesView view(list);
        THEN("each has its row, whose texts have the room they need")
        {
            CHECK(view.rowCount() == static_cast<int>(list.components.size()));
            CHECK(view.message().isEmpty());
            const auto font = view.getLookAndFeel().getPopupMenuFont();
            for (int row = 0; row < view.rowCount(); ++row)
                for (std::size_t column = 0; column < DependenciesView::columnCount; ++column)
                {
                    INFO(view.cell(row, column));
                    CHECK(juce::GlyphArrangement::getStringWidth(font, view.cell(row, column))
                          <= static_cast<float>(view.columnWidth(column)));
                }
        }
    }
    GIVEN("a component without a website")
    {
        const DependenciesView view(ComponentList{{{"Lone", "1", "MIT", ""}}, {}});
        THEN("its cell has a dash")
        {
            CHECK(view.cell(0, DependenciesView::columnCount - 1) == "-");
        }
    }
    GIVEN("more components than the window can show")
    {
        const DependenciesView view(ComponentList{std::vector<ComponentEntry>(200, ComponentEntry{"Name", "1", "MIT", ""}), {}});
        THEN("the list scrolls")
        {
            const auto& table = child<juce::ListBox>(view, "components");
            CHECK(view.getHeight() <= static_cast<int>(design::layoutColumnWidth));
            CHECK(table.getVerticalScrollBar().isVisible());
        }
    }
    GIVEN("an inventory that cannot be read")
    {
        const DependenciesView view(ComponentList{{}, "The list cannot be read"});
        THEN("the window says so, without any list")
        {
            CHECK(view.message() == "The list cannot be read");
            CHECK_FALSE(child<juce::ListBox>(view, "components").isVisible());
        }
    }
}
