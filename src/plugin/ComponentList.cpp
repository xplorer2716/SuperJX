// SPDX-License-Identifier: AGPL-3.0-or-later
// Reader of the inventory (RQ-GUI-023, DEC-GUI-010), adapted from SbomReader.cpp of Xplorer (FACT-XPR-476).
#include "plugin/ComponentList.hpp"

#include <algorithm>

namespace superjx::plugin
{

namespace
{

constexpr auto notJson = "The list of the components cannot be read: it is not a JSON text.";
constexpr auto notInventory = "The list of the components cannot be read: it is not an SPDX inventory.";
constexpr auto noComponent = "The list of the components is empty.";
/// What SPDX writes for a field without a value (RQ-GUI-023).
constexpr auto notStated = "NOASSERTION";
constexpr auto none = "NONE";

/// Text of a field; empty if it is missing or has no value (RQ-GUI-023).
juce::String textOf(const juce::var& object, const char* field)
{
    const auto text = object[field].toString().trim();
    return text == notStated || text == none ? juce::String() : text;
}

/// Tells whether a component is the subject of the document, SuperJX itself (RQ-GUI-023).
bool isSubject(const juce::var& document, const juce::var& package)
{
    const auto* subjects = document["documentDescribes"].getArray();
    return subjects != nullptr && subjects->contains(package["SPDXID"]);
}

} // namespace

// RQ-GUI-023, DEC-GUI-010
ComponentList componentsOf(std::string_view inventory)
{
    juce::var document;
    const auto text = juce::String::fromUTF8(inventory.data(), static_cast<int>(inventory.size()));
    if (text.isEmpty() || juce::JSON::parse(text, document).failed())
        return {{}, notJson};
    const auto* packages = document["packages"].getArray();
    if (packages == nullptr || textOf(document, "spdxVersion").isEmpty())
        return {{}, notInventory};

    ComponentList list;
    for (const auto& package : *packages)
        if (const auto name = textOf(package, "name"); name.isNotEmpty() && !isSubject(document, package))
            list.components.push_back({name, textOf(package, "versionInfo"), textOf(package, "licenseConcluded"),
                                       textOf(package, "homepage")});
    if (list.components.empty())
        list.fault = noComponent;
    std::ranges::sort(list.components, [](const ComponentEntry& one, const ComponentEntry& other)
                      { return one.name.compareIgnoreCase(other.name) < 0; });
    return list;
}

} // namespace superjx::plugin
