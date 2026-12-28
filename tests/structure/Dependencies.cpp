// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Dependencies.hpp"

#include <regex>
#include <sstream>

namespace superjx::tests
{

namespace
{

/// Value of a variable that a CMake file sets, without a leading v (RQ-BLD-011, DEC-BLD-010).
std::string valueOf(const std::string& cmake, const std::string& variable)
{
    std::smatch match;
    return std::regex_search(cmake, match, std::regex{R"(set\()" + variable + R"(\s+v?([^\s)]+)\))"}) ? match[1].str() : "";
}

/// First column of the tables of a dependency list, with what a pattern finds in the rest of the row: the rows start after the
/// line of dashes that ends the header (RQ-BLD-006).
std::map<std::string, std::string> rowsOf(const std::string& markdown, const std::regex& row)
{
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

} // namespace

// RQ-BLD-006, RQ-BLD-011, DEC-BLD-001, DEC-BLD-010
std::map<std::string, std::string> downloadedDependencies(const std::string& cmake)
{
    static const std::regex declaration{R"(FetchContent_Declare\((\w+)[^)]*GIT_TAG\s+(?:\$\{(\w+)\}|v?([^\s)]+)))"};
    std::map<std::string, std::string> found;
    for (std::sregex_iterator match{cmake.begin(), cmake.end(), declaration}, end; match != end; ++match)
        found[(*match)[1]] = (*match)[2].matched ? valueOf(cmake, (*match)[2]) : (*match)[3].str();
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

// RQ-BLD-006
std::map<std::string, std::string> listedDependencies(const std::string& markdown)
{
    static const std::regex row{R"(^\|\s*([^|]*[^|\s])\s*\|\s*([^|]*[^|\s])\s*\|)"};
    return rowsOf(markdown, row);
}

// RQ-BLD-011
std::map<std::string, std::string> listedLicences(const std::string& markdown)
{
    static const std::regex row{R"(^\|\s*([^|]*[^|\s])\s*\|[^|]*\|\s*([^|\s]+)[^|]*\|)"};
    return rowsOf(markdown, row);
}

} // namespace superjx::tests
