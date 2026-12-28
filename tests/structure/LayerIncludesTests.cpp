// SPDX-License-Identifier: AGPL-3.0-or-later
#include "LayerIncludes.hpp"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <iterator>

using superjx::tests::forbiddenIncludes;

namespace
{

/// Whole text of a file (RQ-BLD-004).
std::string textOf(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(stream), {}};
}

} // namespace

SCENARIO("A forbidden include is found", "[RQ-BLD-004][DEC-BLD-003]")
{
    GIVEN("a file of the jx10 layer")
    {
        THEN("standard headers, its own headers and juce_core are allowed")
        {
            CHECK(forbiddenIncludes("jx10", "#include <vector>\n#include \"jx10/Protocol.hpp\"\n"
                                            "#include <juce_core/juce_core.h>\n").empty());
        }
        THEN("an upper layer and a JUCE user interface module are refused")
        {
            CHECK(forbiddenIncludes("jx10", "#include \"editor/Session.hpp\"\n  # include <juce_gui_basics/juce_gui_basics.h>\n")
                  == std::vector<std::string>{"editor/Session.hpp", "juce_gui_basics/juce_gui_basics.h"});
        }
    }
    GIVEN("a file of the midi layer")
    {
        THEN("the synthesizer and JUCE are unknown to it")
        {
            CHECK(forbiddenIncludes("midi", "#include \"jx10/Protocol.hpp\"\n#include <juce_core/juce_core.h>\n").size() == 2);
        }
    }
    GIVEN("a file of the device adapter or of the plugin")
    {
        THEN("the JUCE modules are allowed")
        {
            CHECK(forbiddenIncludes("midi_juce", "#include <juce_audio_devices/juce_audio_devices.h>\n").empty());
            CHECK(forbiddenIncludes("plugin", "#include <juce_gui_basics/juce_gui_basics.h>\n").empty());
        }
    }
    GIVEN("a folder that is not a declared layer")
    {
        THEN("each of its includes of the project is refused")
        {
            CHECK(forbiddenIncludes("other", "#include \"jx10/Protocol.hpp\"\n").size() == 1);
        }
    }
}

SCENARIO("The source code respects the direction of the layers", "[RQ-BLD-004][DEC-BLD-003]")
{
    GIVEN("every C++ file of the source folder")
    {
        int files = 0;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(SUPERJX_SOURCE_DIR))
        {
            const auto extension = entry.path().extension();
            if (extension != ".cpp" && extension != ".hpp")
                continue;
            ++files;
            const auto relative = std::filesystem::relative(entry.path(), SUPERJX_SOURCE_DIR);
            INFO("file: " << relative.generic_string());
            CHECK(forbiddenIncludes(relative.begin()->string(), textOf(entry.path())) == std::vector<std::string>{});
        }
        THEN("at least one file was read")
        {
            CHECK(files > 0);
        }
    }
}
