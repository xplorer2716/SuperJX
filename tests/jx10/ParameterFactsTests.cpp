// SPDX-License-Identifier: AGPL-3.0-or-later
#include "jx10/ParameterSet.hpp"

#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <string>

using namespace superjx::jx10;

namespace
{

/// Numbers written in the source documents, by SysEx level or control number (RQ-PRM-002, RQ-PRM-003).
struct DocumentedNumbers
{
    std::map<int, std::string> tone;
    std::map<int, std::string> patch;
    std::map<std::string, int> controls;
};

/// Reads the rows of the manual (FACT-VEC) and of the NRPN sheet (FACT-NRS) in the fact index.
DocumentedNumbers documentedNumbers()
{
    static const std::regex row{R"re("title": "INDIVIDUAL (TONE|PATCH) PARAMETERS \(IPR\) > ([0-9A-F]{2})H ([^"]+)")re"};
    static const std::regex control{R"re("id": "FACT-NRS.*"title": "([^"]+)", "text": "CONTROL CHANGE DEC=(\d+);)re"};
    DocumentedNumbers numbers;
    std::ifstream index(SUPERJX_FACT_INDEX);
    for (std::string line; std::getline(index, line);)
    {
        std::smatch match;
        if (std::regex_search(line, match, row))
            (match[1] == "TONE" ? numbers.tone : numbers.patch)[std::stoi(match[2], nullptr, 16)] = match[3];
        else if (std::regex_search(line, match, control))
            numbers.controls[match[1]] = std::stoi(match[2]);
    }
    return numbers;
}

} // namespace

SCENARIO("The described numbers are those of the source documents", "[RQ-PRM-002][RQ-PRM-003]")
{
    GIVEN("the rows of the fact index")
    {
        const auto documented = documentedNumbers();
        const auto& set = ParameterSet::vecoven3();

        THEN("every described parameter is documented, and the reverse")
        {
            std::size_t found = 0;
            for (const auto& entry : set.parameters())
            {
                INFO(entry.id);
                const auto& rows = entry.level == Level::tone ? documented.tone : documented.patch;
                CHECK(rows.contains(entry.sysexNumber));
                found += rows.count(entry.sysexNumber);
            }
            CHECK(found == 44 + 33);
            CHECK(documented.tone.size() == 44);
            CHECK(documented.patch.size() == 33);
        }
        THEN("the control numbers are the 44 of the NRPN sheet")
        {
            std::set<int> expected;
            for (const auto& [name, number] : documented.controls)
                expected.insert(number);
            std::set<int> described;
            for (const auto& entry : set.parameters())
                if (entry.controlNumber)
                    described.insert(*entry.controlNumber);
            CHECK(expected.size() == 44);
            CHECK(described == expected);
        }
    }
}
