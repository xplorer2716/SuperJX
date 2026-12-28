// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

#include <string_view>
#include <vector>

namespace superjx::plugin
{

/// Third-party component of the program. A field without a value is empty, except the name.
struct ComponentEntry
{
    juce::String name;
    juce::String version;
    juce::String licence;
    juce::String website;
};

/// Components by alphabetical order, or why they are not known.
struct ComponentList
{
    std::vector<ComponentEntry> components;
    juce::String fault; ///< Empty if there are components.
};

/// Reads an inventory in SPDX JSON. What the document describes, SuperJX itself, is left out.
[[nodiscard]] ComponentList componentsOf(std::string_view inventory);

} // namespace superjx::plugin
