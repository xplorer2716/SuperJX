// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/ui/CopyMenu.hpp"

#include "plugin/ui/SoundText.hpp"

namespace superjx::plugin::ui
{

namespace
{

constexpr auto refuseLabel = "Cancel";

/// Letter of a Tone (RQ-GUI-006).
juce::String letterOf(editor::Target tone)
{
    return juce::String{std::string{labelOf(tone, false)}};
}

} // namespace

// RQ-GUI-006, RQ-GUI-015, RQ-TON-002, DEC-GUI-005
juce::PopupMenu copyMenu(SessionRelay& relay, editor::Target source)
{
    const auto from = letterOf(source);
    const auto to = letterOf(editor::otherTone(source));
    juce::PopupMenu menu;
    menu.addSectionHeader("Replace Tone " + to + " with Tone " + from + "?");
    menu.addItem("Replace Tone " + to, [&relay, source] { static_cast<void>(relay.session().copyTone(source)); });
    menu.addItem(refuseLabel, [] {});
    return menu;
}

} // namespace superjx::plugin::ui
