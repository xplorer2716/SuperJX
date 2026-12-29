# SuperJX - editor and librarian for the Roland JX-10
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# Root build (RQ-BLD-001, RQ-BLD-003 to RQ-BLD-005, ADR-BLD-001).
cmake_minimum_required(VERSION 3.25)

# Version, derived from the commit by .github/actions/resolve-version and given on the command line: no file holds one. A
# build by hand keeps these values (RQ-BLD-009, DEC-BLD-008)
set(SUPERJX_VERSION_NUMERIC "0.0.0.0" CACHE STRING "Version in four numbers")
set(SUPERJX_VERSION_FULL "0.0.0.0-local" CACHE STRING "Version with its stage")
set(SUPERJX_VERSION_TIMESTAMP "1970-01-01T00:00:00Z" CACHE STRING "Date of the commit in UTC, ISO 8601")
project(SuperJX VERSION ${SUPERJX_VERSION_NUMERIC} LANGUAGES C CXX)
message(STATUS "SuperJX ${SUPERJX_VERSION_FULL} (${SUPERJX_VERSION_NUMERIC})")

# Generators with a single configuration need one
get_property(SUPERJX_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT SUPERJX_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build configuration" FORCE)
endif()

option(SUPERJX_BUILD_TESTS "Build the tests" ON)
option(SUPERJX_BUILD_PLUGIN "Build the VST3 plugin and the standalone program" OFF)

# DEC-BLD-004
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The C++ runtime of Microsoft is placed in the files on Windows, so that there is none to install. Set before the
# dependencies are obtained: a file cannot be linked with both kinds (RQ-BLD-013, DEC-BLD-011)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# MSVC compiles the files of a project one by one unless told otherwise
if(MSVC)
    add_compile_options(/MP)
endif()

# On Linux, a VST3 plugin is a shared library: all its code must be position-independent
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# The linker of GNU reads each archive once, in order, while the code of JUCE is linked once, before the layers that need it
# (DEC-BLD-003): as a group, the archives are read until nothing is missing. The other linkers do it by themselves.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    foreach(rule IN ITEMS CMAKE_CXX_LINK_EXECUTABLE CMAKE_CXX_CREATE_SHARED_MODULE)
        string(REPLACE "<LINK_LIBRARIES>" "-Wl,--start-group <LINK_LIBRARIES> -Wl,--end-group" ${rule} "${${rule}}")
    endforeach()
endif()

# Strict warnings, for the code of SuperJX only (RQ-BLD-005, DEC-BLD-004)
add_library(superjx_warnings INTERFACE)
if(MSVC)
    target_compile_options(superjx_warnings INTERFACE /W4 /WX /permissive- /utf-8)
else()
    target_compile_options(superjx_warnings INTERFACE -Wall -Wextra -Wpedantic -Werror)
endif()

# Dependencies at fixed tags (RQ-BLD-001, DEC-BLD-001, DEC-BLD-006)
include(FetchContent)

# Their versions, in this place only, for the downloads and for the inventory (RQ-BLD-011, DEC-BLD-010)
set(SUPERJX_JUCE_TAG 9.0.7)
set(SUPERJX_Catch2_TAG v3.16.1)
set(SUPERJX_VST3Validator_TAG v3.8.0_build_66)

# Without the plugin, only the modules of JUCE are configured, not its tools (RQ-BLD-003, DEC-BLD-002)
if(NOT SUPERJX_BUILD_PLUGIN)
    set(JUCE_MODULES_ONLY ON)
endif()
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG ${SUPERJX_JUCE_TAG}
    GIT_SHALLOW TRUE
    SYSTEM
    EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(JUCE)

# Files of other projects kept in the repository, unchanged: their revision (RQ-BLD-006, DEC-DSN-009)
# Arimo and its licence, from the folder ofl/arimo of https://github.com/google/fonts
set(SUPERJX_Arimo_REVISION 903d46673260c1f4c7f7ef67f5190fb03eab5042)
set(SUPERJX_Arimo_FOLDER third_party/arimo)

# Icon of the program, for the three systems (RQ-BLD-012, DEC-BLD-012)
set(SUPERJX_ICON "${PROJECT_SOURCE_DIR}/src/plugin/icon/superjx.png")

# Inventory of the components, placed in the plugin and in the program (RQ-BLD-011, DEC-BLD-010)
foreach(component IN ITEMS JUCE Catch2 VST3Validator)
    string(REGEX REPLACE "^v" "" SUPERJX_${component}_VERSION "${SUPERJX_${component}_TAG}")
endforeach()
set(SUPERJX_INVENTORY "${PROJECT_BINARY_DIR}/superjx.spdx.json")
configure_file(src/plugin/Inventory.spdx.json.in "${SUPERJX_INVENTORY}" @ONLY NEWLINE_STYLE UNIX)

# Same JUCE options wherever its headers are read: no web access, no browser, no audio file codec
add_library(superjx_juce_options INTERFACE)
target_compile_definitions(superjx_juce_options INTERFACE
    JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_FLAC=0
    JUCE_USE_OGGVORBIS=0
    JUCE_USE_OPUS=0)

if(SUPERJX_BUILD_TESTS)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG ${SUPERJX_Catch2_TAG}
        GIT_SHALLOW TRUE
        SYSTEM)
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH "${Catch2_SOURCE_DIR}/extras")
    include(CTest)
    include(Catch)

    # Only its sources, for its program `validator` (RQ-DAW-016, DEC-DAW-011): the folder that it names does not exist, so that
    # its build files, which change global settings, are not read here
    if(SUPERJX_BUILD_PLUGIN)
        FetchContent_Declare(VST3Validator
            GIT_REPOSITORY https://github.com/steinbergmedia/vst3sdk.git
            GIT_TAG ${SUPERJX_VST3Validator_TAG}
            GIT_SHALLOW TRUE
            GIT_SUBMODULES base cmake pluginterfaces public.sdk
            SOURCE_SUBDIR superjx-none)
        FetchContent_MakeAvailable(VST3Validator)
    endif()
endif()

# Layers, lowest first (RQ-BLD-004, DEC-BLD-003)
add_subdirectory(src/design)
add_subdirectory(src/jx10)
add_subdirectory(src/midi)
add_subdirectory(src/editor)
if(SUPERJX_BUILD_PLUGIN)
    add_subdirectory(src/midi_juce)
    add_subdirectory(src/plugin)
endif()
add_subdirectory(tools/hardware_check)
if(SUPERJX_BUILD_PLUGIN)
    add_subdirectory(tools/component_sheet)
    add_subdirectory(tools/manual_pictures)
    add_subdirectory(tools/window_timing)
endif()

if(SUPERJX_BUILD_TESTS)
    add_subdirectory(tests)
endif()
