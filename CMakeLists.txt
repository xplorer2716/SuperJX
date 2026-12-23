# SuperJX - editor and librarian for the Roland JX-10
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# Root build (RQ-BLD-001, RQ-BLD-003 to RQ-BLD-005, ADR-BLD-001).
cmake_minimum_required(VERSION 3.25)
project(SuperJX VERSION 0.1.0 LANGUAGES C CXX)

# Generators with a single configuration need one
get_property(SUPERJX_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT SUPERJX_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build configuration" FORCE)
endif()

option(SUPERJX_BUILD_TESTS "Build the tests" ON)

# DEC-BLD-004
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MSVC compiles the files of a project one by one unless told otherwise
if(MSVC)
    add_compile_options(/MP)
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
if(SUPERJX_BUILD_TESTS)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.16.1
        GIT_SHALLOW TRUE
        SYSTEM)
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH "${Catch2_SOURCE_DIR}/extras")
    include(CTest)
    include(Catch)
endif()

# Layers, lowest first (RQ-BLD-004, DEC-BLD-003)
add_subdirectory(src/jx10)

if(SUPERJX_BUILD_TESTS)
    add_subdirectory(tests)
endif()
