// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Dependencies.hpp"

#include <regex>
#include <sstream>

namespace superjx::tests
{

// RQ-BLD-006, DEC-BLD-001
std::map<std::string, std::string> downloadedDependencies(const std::string& cmake)
{
    static const std::regex declaration{R"(FetchContent_Declare\((\w+)[^)]*GIT_TAG\s+v?([^\s)]+))"};
    std::map<std::string, std::string> found;
    for (std::sregex_iterator match{cmake.begin(), cmake.end(), declaration}, end; match != end; ++match)
        found[(*match)[1]] = (*match)[2];
    return found;
}

// RQ-BLD-006, DEC-DSN-009
std::map<std::string, std::string> vendoredDependencies(const std::string& cmake)
{
    static const std::regex declaration{R"(set\(SUPERJX_(\w+)_REVISION\s+([0-9a-f]+)\))"};
    std::map<std::string, std::string> found;
    for (std::sregex_iterator match{cmake.begin(), cmake.end(), declaration}, end; match != end; ++match)
        found[(*match)[1]] = (*match)[2];
    return found;
}

// RQ-BLD-006: the rows start after the line of dashes that ends the header.
std::map<std::string, std::string> listedDependencies(const std::string& markdown)
{
    static const std::regex row{R"(^\|\s*([^|]*[^|\s])\s*\|\s*([^|]*[^|\s])\s*\|)"};
    std::map<std::string, std::string> found;
    std::istringstream lines(markdown);
    bool isInRows = false;
    for (std::string line; std::getline(lines, line);)
    {
        std::smatch match;
        if (line.starts_with("|--"))
            isInRows = true;
        else if (!line.starts_with("|"))
            isInRows = false;
        else if (isInRows && std::regex_search(line, match, row))
            found[match[1]] = match[2];
    }
    return found;
}

} // namespace superjx::tests
