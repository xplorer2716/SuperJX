// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/AboutView.hpp"

#include "design/Tokens.hpp"
#include "plugin/Version.hpp"
#include "plugin/ui/Colours.hpp"
#include "plugin/ui/Fonts.hpp"
#include "plugin/ui/Wordmark.hpp"

#include <algorithm>
#include <utility>

namespace superjx::plugin::ui
{

namespace
{

constexpr auto firmwareText = "for Vecoven 3.x firmware";
constexpr auto versionStart = "Version ";
constexpr auto copyrightText = "Copyright (c) 2026";
constexpr auto authorAddress = "https://github.com/xplorer2716";
constexpr auto projectAddress = "https://github.com/xplorer2716/SuperJX";
constexpr auto licenceAddress = "https://www.gnu.org/licenses/agpl-3.0.html";
constexpr auto dependenciesCaption = "Dependencies...";
constexpr auto noticeText =
    "SuperJX is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License "
    "as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version. "
    "It is distributed in the hope that it will be useful, but without any warranty.";

/// Whole units of a token (RQ-DSN-003).
constexpr int units(float length)
{
    return static_cast<int>(length);
}

constexpr int margin = units(design::spaceLoose);
constexpr int rowHeight = units(design::sizeTargetMinimum);

/// Width of a text, in whole units (RQ-GUI-022).
int widthOf(const juce::Font& font, const juce::String& text)
{
    return juce::GlyphArrangement::getStringWidthInt(font, text);
}

} // namespace

// RQ-GUI-022
AboutView::Link::Link(const juce::String& address) : HyperlinkButton(address, juce::URL(address)) {}

// RQ-GUI-022, RQ-DSN-005: told by the line, not by the colour alone
void AboutView::Link::paintButton(juce::Graphics& g, bool isOver, bool isDown)
{
    g.setColour(toJuce(isDown ? design::textPrimary : design::accentToneB));
    g.setFont(getLookAndFeel().getPopupMenuFont());
    g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centredLeft, false);
    if (isOver || hasKeyboardFocus(false))
        g.fillRect(getLocalBounds().removeFromBottom(units(design::strokeFocus)));
}

// RQ-GUI-022, RQ-BLD-010, DEC-GUI-011
AboutView::AboutView(std::function<void()> closeWindow, std::function<void()> showDependencies)
    : close(std::move(closeWindow)), author(authorAddress), project(projectAddress), licence(licenceAddress)
{
    setLookAndFeel(&look.get());
    const juce::SharedResourcePointer<Fonts> fonts;
    addText(firmware, "firmware", firmwareText);
    firmware.setFont(fonts->wordmarkNote());
    addText(version, "version", juce::String(versionStart) + fullVersion());
    addText(copyright, "copyright", copyrightText);
    addLink(author, "author");
    addLink(project, "project");
    dependencies.setComponentID("dependencies");
    dependencies.setButtonText(dependenciesCaption);
    dependencies.onClick = std::move(showDependencies);
    addAndMakeVisible(dependencies);
    addText(notice, "notice", noticeText);
    notice.setJustificationType(juce::Justification::topLeft);
    addLink(licence, "licence");
    placeParts();
}

// DEC-DSN-005: JUCE wants no component to refer to a LookAndFeel that goes.
AboutView::~AboutView()
{
    setLookAndFeel(nullptr);
}

// RQ-GUI-022, RQ-DSN-013, DEC-GUI-011
void AboutView::paint(juce::Graphics& g)
{
    g.fillAll(toJuce(design::surfacePanelDark));
    drawWordmark(g, {design::spaceLoose, design::spaceLoose});
    g.setColour(toJuce(design::borderControl));
    g.fillRect(getLocalBounds().reduced(margin, 0).withY(lineTop).withHeight(units(design::strokeBorder)));
}

// RQ-GUI-022: the texts let the clicks through
void AboutView::mouseUp(const juce::MouseEvent& event)
{
    if (event.eventComponent == this && getLocalBounds().contains(event.getPosition()))
        close();
}

// RQ-GUI-022, RQ-DSN-009
void AboutView::addText(juce::Label& label, const char* identifier, const juce::String& text)
{
    constexpr float neverReduced = 1.0F;
    label.setComponentID(identifier);
    label.setText(text, juce::dontSendNotification);
    label.setFont(look->getPopupMenuFont());
    label.setBorderSize({});
    label.setMinimumHorizontalScale(neverReduced);
    label.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(label);
}

// RQ-GUI-022
void AboutView::addLink(Link& link, const char* identifier)
{
    link.setComponentID(identifier);
    addAndMakeVisible(link);
}

// RQ-GUI-022, RQ-DSN-012: every width is that of its text, and the height of the window that of its parts
void AboutView::placeParts()
{
    const auto font = look->getPopupMenuFont();
    const int width = units(design::layoutColumnWidth) - 2 * margin;
    int top = margin + units(design::layoutWordmarkLineOffset - design::layoutWordmarkOffset) + units(design::spaceTight);
    firmware.setBounds(margin, top, widthOf(firmware.getFont(), firmware.getText()) + units(design::spaceTight),
                       units(design::spaceLoose));
    top = firmware.getBottom() + units(design::spaceDefault);
    const auto place = [&](juce::Component& part, const juce::String& text, int left)
    { part.setBounds(left, top, widthOf(font, text) + units(design::spaceTight), rowHeight); };

    place(version, version.getText(), margin);
    top += rowHeight;
    place(copyright, copyright.getText(), margin);
    place(author, authorAddress, copyright.getRight());
    top += rowHeight;
    place(project, projectAddress, margin);
    top += rowHeight + units(design::spaceDefault);
    dependencies.setBounds(margin, top, std::max(units(design::sizeControlHeight), widthOf(font, dependenciesCaption) + 2 * margin),
                           rowHeight);
    lineTop = top + rowHeight + margin;
    top = lineTop + margin;

    juce::AttributedString text(noticeText);
    text.setFont(font);
    juce::TextLayout lines;
    lines.createLayout(text, static_cast<float>(width));
    notice.setBounds(margin, top, width, juce::roundToInt(lines.getHeight()) + units(design::spaceTight));
    top = notice.getBottom() + units(design::spaceTight);
    place(licence, licenceAddress, margin);
    setSize(units(design::layoutColumnWidth), licence.getBottom() + margin);
}

} // namespace superjx::plugin::ui
