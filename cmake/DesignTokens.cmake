# Resolves the references of the design token file and writes two C++ headers (RQ-DSN-002 to RQ-DSN-004, DEC-DSN-003).
# Use: cmake -DINPUT=<file.json> -DHEADER=<Tokens.hpp> -DTABLE=<TokenTable.hpp> -P DesignTokens.cmake
cmake_minimum_required(VERSION 3.25)

set(COLOUR_FORMAT "^#([0-9A-F][0-9A-F])([0-9A-F][0-9A-F])([0-9A-F][0-9A-F])$")
set(GLOBAL_NAME_FORMAT "^[a-z]+(\\.[a-zA-Z0-9-]+)+$")
set(NUMBER_FORMAT "^-?[0-9]+(\\.[0-9]+)?$")
set(TIERS global semantic component)
set(ROLE_NAME_FORMAT "^[a-z][a-zA-Z0-9]*(\\.[a-z][a-zA-Z0-9]*)+$")
get_filename_component(FILE_NAME "${INPUT}" NAME)
file(READ "${INPUT}" JSON_TEXT)

# Fails when a name of tier or token, or a field of a token, is written twice: CMake would keep the last one (RQ-DSN-004)
function(check_duplicates)
    set(space "[ \t\r\n]*")
    string(REGEX MATCHALL "\"[a-zA-Z0-9.-]+\"${space}:${space}{" keys "${JSON_TEXT}")
    set(known "")
    foreach(key IN LISTS keys)
        string(REGEX REPLACE "\"([^\"]+)\".*" "\\1" name "${key}")
        if(name IN_LIST known)
            message(FATAL_ERROR "${FILE_NAME}: \"${name}\" is written twice")
        endif()
        list(APPEND known "${name}")
    endforeach()
    foreach(field IN ITEMS type value ref note)
        if(JSON_TEXT MATCHES "\"([^\"]+)\"${space}:${space}{[^{}]*\"${field}\"${space}:[^{}]*\"${field}\"${space}:")
            message(FATAL_ERROR "${FILE_NAME}: token \"${CMAKE_MATCH_1}\" has the field \"${field}\" twice")
        endif()
    endforeach()
endfunction()

# Fails unless the file holds the three tiers only, each one an object with tokens (RQ-DSN-002, RQ-DSN-004)
function(check_tiers)
    string(JSON count ERROR_VARIABLE error LENGTH "${JSON_TEXT}")
    if(error)
        message(FATAL_ERROR "${FILE_NAME}: ${error}")
    endif()
    foreach(tier IN LISTS TIERS)
        string(JSON kind ERROR_VARIABLE error TYPE "${JSON_TEXT}" ${tier})
        string(JSON size ERROR_VARIABLE error LENGTH "${JSON_TEXT}" ${tier})
        if(NOT kind STREQUAL "OBJECT" OR size EQUAL 0)
            message(FATAL_ERROR "${FILE_NAME}: the tier \"${tier}\" must be an object with tokens")
        endif()
    endforeach()
    math(EXPR last "${count} - 1")
    foreach(index RANGE ${last})
        string(JSON name MEMBER "${JSON_TEXT}" ${index})
        if(NOT name IN_LIST TIERS)
            message(FATAL_ERROR "${FILE_NAME}: unknown tier \"${name}\"")
        endif()
    endforeach()
endfunction()

# Reads one tier and the names of its tokens: <tier>_JSON and <tier>_NAMES (RQ-DSN-002)
function(read_tier tier name_format)
    string(JSON tokens GET "${JSON_TEXT}" ${tier})
    string(JSON count LENGTH "${tokens}")
    set(names "")
    math(EXPR last "${count} - 1")
    foreach(index RANGE ${last})
        string(JSON name MEMBER "${tokens}" ${index})
        if(NOT name MATCHES "${name_format}")
            message(FATAL_ERROR "${FILE_NAME}: malformed name of ${tier} token \"${name}\"")
        endif()
        list(APPEND names "${name}")
    endforeach()
    set(${tier}_JSON "${tokens}" PARENT_SCOPE)
    set(${tier}_NAMES "${names}" PARENT_SCOPE)
endfunction()

# Fails when a token has a field that its tier does not allow, such as a value above the global tier (RQ-DSN-004)
function(check_fields tier name token)
    string(JSON count ERROR_VARIABLE error LENGTH "${token}")
    if(error OR count EQUAL 0)
        message(FATAL_ERROR "${FILE_NAME}: ${tier} token \"${name}\" is not an object with fields")
    endif()
    math(EXPR last "${count} - 1")
    foreach(index RANGE ${last})
        string(JSON field MEMBER "${token}" ${index})
        if(NOT field IN_LIST ARGN)
            message(FATAL_ERROR "${FILE_NAME}: ${tier} token \"${name}\" may not have the field \"${field}\"")
        endif()
    endforeach()
endfunction()

# Type and C++ value of a global token: global_TYPE_<name> and global_VALUE_<name> (RQ-DSN-004)
function(resolve_global name)
    string(JSON token GET "${global_JSON}" "${name}")
    check_fields(global "${name}" "${token}" type value note)
    string(JSON type ERROR_VARIABLE error GET "${token}" type)
    string(JSON value ERROR_VARIABLE error GET "${token}" value)
    string(JSON kind ERROR_VARIABLE error TYPE "${token}" value)
    if(type STREQUAL "colour")
        if(NOT kind STREQUAL "STRING" OR NOT value MATCHES "${COLOUR_FORMAT}")
            message(FATAL_ERROR "${FILE_NAME}: global token \"${name}\" has a malformed colour: ${value}")
        endif()
        set(value "{0x${CMAKE_MATCH_1}, 0x${CMAKE_MATCH_2}, 0x${CMAKE_MATCH_3}}")
    elseif(type STREQUAL "number")
        if(NOT kind STREQUAL "NUMBER" OR NOT value MATCHES "${NUMBER_FORMAT}")
            message(FATAL_ERROR "${FILE_NAME}: global token \"${name}\" has a malformed number: ${value}")
        endif()
        if(NOT value MATCHES "[.]")
            string(APPEND value ".0")
        endif()
        set(value " = ${value}f")
    else()
        message(FATAL_ERROR "${FILE_NAME}: global token \"${name}\" has an unknown type: ${type}")
    endif()
    set(global_TYPE_${name} "${type}" PARENT_SCOPE)
    set(global_VALUE_${name} "${value}" PARENT_SCOPE)
endfunction()

# Type and value of a token above the global tier, taken from the tier just below (RQ-DSN-002, RQ-DSN-004)
function(resolve_reference tier below name)
    string(JSON token GET "${${tier}_JSON}" "${name}")
    check_fields(${tier} "${name}" "${token}" ref note)
    string(JSON ref ERROR_VARIABLE error GET "${token}" ref)
    if(error)
        message(FATAL_ERROR "${FILE_NAME}: ${tier} token \"${name}\" has no field \"ref\"")
    endif()
    if(NOT ref IN_LIST ${below}_NAMES)
        foreach(other IN LISTS TIERS)
            if(ref IN_LIST ${other}_NAMES)
                message(FATAL_ERROR "${FILE_NAME}: ${tier} token \"${name}\" refers to \"${ref}\", a ${other} token; \
it must refer to a ${below} one")
            endif()
        endforeach()
        message(FATAL_ERROR "${FILE_NAME}: ${tier} token \"${name}\" refers to \"${ref}\", which is unknown")
    endif()
    set(${tier}_TYPE_${name} "${${below}_TYPE_${ref}}" PARENT_SCOPE)
    set(${tier}_VALUE_${name} "${${below}_VALUE_${ref}}" PARENT_SCOPE)
endfunction()

# Name of the C++ constant of a token: surface.keyLight gives surfaceKeyLight (RQ-DSN-003)
function(constant_name name result)
    string(REPLACE "." ";" words "${name}")
    list(POP_FRONT words constant)
    foreach(word IN LISTS words)
        string(SUBSTRING "${word}" 0 1 initial)
        string(SUBSTRING "${word}" 1 -1 rest)
        string(TOUPPER "${initial}" initial)
        string(APPEND constant "${initial}${rest}")
    endforeach()
    set(${result} "${constant}" PARENT_SCOPE)
endfunction()

check_tiers()
check_duplicates()
read_tier(global "${GLOBAL_NAME_FORMAT}")
read_tier(semantic "${ROLE_NAME_FORMAT}")
read_tier(component "${ROLE_NAME_FORMAT}")
foreach(name IN LISTS global_NAMES)
    resolve_global("${name}")
endforeach()
foreach(name IN LISTS semantic_NAMES)
    resolve_reference(semantic global "${name}")
endforeach()
foreach(name IN LISTS component_NAMES)
    resolve_reference(component semantic "${name}")
endforeach()

set(CONSTANTS "")
set(COLOUR_ROWS "")
set(COLOUR_COUNT 0)
set(NUMBER_ROWS "")
set(NUMBER_COUNT 0)
foreach(tier IN ITEMS semantic component)
    foreach(name IN LISTS ${tier}_NAMES)
        constant_name("${name}" constant)
        if(DEFINED OWNER_${constant})
            message(FATAL_ERROR "${FILE_NAME}: ${tier} token \"${name}\" gives the constant ${constant}, \
as \"${OWNER_${constant}}\" does")
        endif()
        set(OWNER_${constant} "${name}")
        if(${tier}_TYPE_${name} STREQUAL "colour")
            string(APPEND CONSTANTS "inline constexpr Colour ${constant}${${tier}_VALUE_${name}};\n")
            string(APPEND COLOUR_ROWS "    NamedColour{\"${name}\", ${constant}},\n")
            math(EXPR COLOUR_COUNT "${COLOUR_COUNT} + 1")
        else()
            string(APPEND CONSTANTS "inline constexpr float ${constant}${${tier}_VALUE_${name}};\n")
            string(APPEND NUMBER_ROWS "    NamedNumber{\"${name}\", ${constant}},\n")
            math(EXPR NUMBER_COUNT "${NUMBER_COUNT} + 1")
        endif()
    endforeach()
endforeach()

file(WRITE "${HEADER}" "// Made from ${FILE_NAME} by DesignTokens.cmake (RQ-DSN-003, DEC-DSN-003). Do not edit.
#pragma once

#include \"design/Colour.hpp\"

namespace superjx::design
{

${CONSTANTS}
} // namespace superjx::design
")
file(WRITE "${TABLE}" "// Made from ${FILE_NAME} by DesignTokens.cmake (RQ-DSN-003, DEC-DSN-003). Do not edit.
// Names of the tokens with their constants, for the tests: the user interface uses the constants.
#pragma once

#include \"design/Tokens.hpp\"

#include <array>
#include <string_view>
#include <utility>

namespace superjx::design
{

using NamedColour = std::pair<std::string_view, Colour>;
using NamedNumber = std::pair<std::string_view, float>;

inline constexpr std::array<NamedColour, ${COLOUR_COUNT}> colourTokens{
${COLOUR_ROWS}};

inline constexpr std::array<NamedNumber, ${NUMBER_COUNT}> numberTokens{
${NUMBER_ROWS}};

} // namespace superjx::design
")
