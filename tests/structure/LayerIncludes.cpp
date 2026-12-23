// SPDX-License-Identifier: AGPL-3.0-or-later
#include "LayerIncludes.hpp"

#include <map>
#include <regex>
#include <set>

namespace superjx::tests
{

namespace
{

/// What a layer may include: folders of the project, and JUCE modules (RQ-BLD-004, DEC-BLD-003).
struct Rule
{
    std::set<std::string, std::less<>> layers;
    std::set<std::string, std::less<>> juceModules;
    bool everyJuceModule = false;
};

const std::map<std::string, Rule, std::less<>> rules{
    {"design", {{"design"}, {}}},
    {"jx10", {{"jx10"}, {"juce_core"}}},
    {"midi", {{"midi"}, {}}},
    {"editor", {{"editor", "jx10", "midi"}, {}}},
    {"midi_juce", {{"midi_juce", "midi"}, {}, true}},
    {"plugin", {{"plugin", "design", "editor", "jx10", "midi", "midi_juce"}, {}, true}},
};

/// Tells whether a rule accepts the folder that starts an include path (RQ-BLD-004).
bool isAllowed(const Rule& rule, const std::string& folder)
{
    if (folder.starts_with("juce_"))
        return rule.everyJuceModule || rule.juceModules.contains(folder);
    return rule.layers.contains(folder);
}

} // namespace

// RQ-BLD-004, DEC-BLD-003: an include without folder is a standard header or a file of the same folder.
std::vector<std::string> forbiddenIncludes(std::string_view layer, const std::string& text)
{
    static const std::regex include{R"((?:^|\n)[ \t]*#[ \t]*include[ \t]*[<"](([^/>"\n]+)/[^>"\n]+)[>"])"};
    const auto found = rules.find(layer);
    const Rule rule = found == rules.end() ? Rule{} : found->second;
    std::vector<std::string> forbidden;
    for (std::sregex_iterator match{text.begin(), text.end(), include}, end; match != end; ++match)
        if (!isAllowed(rule, (*match)[2].str()))
            forbidden.push_back((*match)[1].str());
    return forbidden;
}

} // namespace superjx::tests
