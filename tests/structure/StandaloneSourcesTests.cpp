// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <iterator>
#include <string>

SCENARIO("The sources of the application are not among those of the plugin", "[RQ-STA-018][RQ-STA-013][DEC-STA-005]")
{
    GIVEN("the list of the sources that every format shares")
    {
        std::ifstream file{std::string{SUPERJX_SOURCE_DIR} + "/plugin/CMakeLists.txt"};
        const std::string text{std::istreambuf_iterator<char>{file}, {}};
        const auto start = text.find("set(SUPERJX_PLUGIN_SOURCES");
        REQUIRE(start != std::string::npos);
        const auto shared = text.substr(start, text.find(')', start) - start);
        const auto own = text.substr(text.find("set(SUPERJX_STANDALONE_SOURCES"));
        THEN("it has neither the application, nor its file, nor the window of the controller input")
        {
            for (const std::string source : {"StandaloneApp.cpp", "SettingsFile.cpp", "ui/ApplicationContent.cpp", "ui/SettingsView.cpp"})
            {
                INFO("source " << source);
                CHECK(shared.find(source) == std::string::npos);
                CHECK(own.find(source) != std::string::npos);
            }
        }
    }
}
