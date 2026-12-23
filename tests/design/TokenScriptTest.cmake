# One case of the script that makes the token headers (RQ-DSN-002 to RQ-DSN-004, DEC-DSN-002, DEC-DSN-003).
# Use: cmake -DSCRIPT=<DesignTokens.cmake> -DWORK_DIR=<folder> -DCASE=<case> -P TokenScriptTest.cmake
cmake_minimum_required(VERSION 3.25)

set(VALID [[{
  "global": {
    "colour.grey.100": {"type": "colour", "value": "#0A141E"},
    "size.8": {"type": "number", "value": 8},
    "ratio.half": {"type": "number", "value": 0.5, "note": "a note is allowed"}
  },
  "semantic": {
    "text.primary": {"ref": "colour.grey.100", "note": "a note is allowed"},
    "space.default": {"ref": "size.8"},
    "material.shadow": {"ref": "ratio.half"}
  },
  "component": {
    "section.titleLine": {"ref": "text.primary"}
  }
}]])

# Runs the script on a text: RESULT, MESSAGES on one line, HEADER and TABLE (RQ-DSN-004)
function(run_script text)
    set(folder "${WORK_DIR}/${CASE}")
    file(REMOVE_RECURSE "${folder}")
    file(WRITE "${folder}/tokens.json" "${text}")
    execute_process(
        COMMAND "${CMAKE_COMMAND}" "-DINPUT=${folder}/tokens.json" "-DHEADER=${folder}/Tokens.hpp"
                "-DTABLE=${folder}/TokenTable.hpp" -P "${SCRIPT}"
        RESULT_VARIABLE result ERROR_VARIABLE messages OUTPUT_QUIET)
    string(REGEX REPLACE "[ \r\n]+" " " messages "${messages}")
    set(RESULT "${result}" PARENT_SCOPE)
    set(MESSAGES "${messages}" PARENT_SCOPE)
    foreach(name IN ITEMS Tokens TokenTable)
        set(${name} "" PARENT_SCOPE)
        if(EXISTS "${folder}/${name}.hpp")
            file(READ "${folder}/${name}.hpp" content)
            set(${name} "${content}" PARENT_SCOPE)
        endif()
    endforeach()
endfunction()

# Fails unless the text holds the part (RQ-DSN-003)
function(expect_part text part)
    string(FIND "${text}" "${part}" place)
    if(place EQUAL -1)
        message(FATAL_ERROR "\"${part}\" is not in:\n${text}")
    endif()
endfunction()

# Fails unless the script refuses the valid text once changed, names the tokens and writes nothing (RQ-DSN-004)
function(expect_refusal before after)
    string(FIND "${VALID}" "${before}" place)
    if(place EQUAL -1)
        message(FATAL_ERROR "The case changes nothing: ${before}")
    endif()
    string(REPLACE "${before}" "${after}" text "${VALID}")
    run_script("${text}")
    if(RESULT EQUAL 0)
        message(FATAL_ERROR "The script accepted: ${after}")
    endif()
    foreach(part IN LISTS ARGN)
        expect_part("${MESSAGES}" "${part}")
    endforeach()
    if(NOT Tokens STREQUAL "" OR NOT TokenTable STREQUAL "")
        message(FATAL_ERROR "A header was written")
    endif()
endfunction()

if(CASE STREQUAL "valid")
    run_script("${VALID}")
    if(NOT RESULT EQUAL 0)
        message(FATAL_ERROR "The script failed: ${MESSAGES}")
    endif()
    expect_part("${Tokens}" "inline constexpr Colour textPrimary{0x0A, 0x14, 0x1E};")
    expect_part("${Tokens}" "inline constexpr float spaceDefault = 8.0f;")
    expect_part("${Tokens}" "inline constexpr float materialShadow = 0.5f;")
    expect_part("${Tokens}" "inline constexpr Colour sectionTitleLine{0x0A, 0x14, 0x1E};")
    expect_part("${TokenTable}" "{\"section.titleLine\", sectionTitleLine}")
    if(Tokens MATCHES "[Gg]rey|size8|[Hh]alf")
        message(FATAL_ERROR "A global token is in the header:\n${Tokens}")
    endif()
elseif(CASE STREQUAL "changed-value")
    string(REPLACE "#0A141E" "#FF0080" text "${VALID}")
    run_script("${text}")
    expect_part("${Tokens}" "inline constexpr Colour textPrimary{0xFF, 0x00, 0x80};")
    expect_part("${Tokens}" "inline constexpr Colour sectionTitleLine{0xFF, 0x00, 0x80};")
elseif(CASE STREQUAL "unknown-reference")
    expect_refusal([["ref": "size.8"]] [["ref": "size.9"]] "space.default" "size.9" "unknown")
elseif(CASE STREQUAL "component-to-global")
    expect_refusal([["ref": "text.primary"]] [["ref": "colour.grey.100"]] "section.titleLine" "colour.grey.100" "global")
elseif(CASE STREQUAL "component-to-component")
    expect_refusal([["ref": "text.primary"}]] [["ref": "text.primary"}, "a.b": {"ref": "section.titleLine"}]]
        "a.b" "section.titleLine" "component")
elseif(CASE STREQUAL "semantic-to-semantic")
    expect_refusal([["ref": "size.8"]] [["ref": "material.shadow"]] "space.default" "material.shadow" "semantic")
elseif(CASE STREQUAL "raw-value")
    expect_refusal([[{"ref": "size.8"}]] [[{"value": 8}]] "space.default" "value")
elseif(CASE STREQUAL "value-beside-reference")
    expect_refusal([[{"ref": "size.8"}]] [[{"ref": "size.8", "value": 8}]] "space.default" "value")
elseif(CASE STREQUAL "malformed-colour")
    expect_refusal("#0A141E" "#0A141" "colour.grey.100" "#0A141")
elseif(CASE STREQUAL "malformed-number")
    expect_refusal([["value": 8]] [["value": "8"]] "size.8")
elseif(CASE STREQUAL "unknown-type")
    expect_refusal([["type": "number", "value": 8]] [["type": "length", "value": 8]] "size.8" "length")
elseif(CASE STREQUAL "malformed-name")
    expect_refusal([["space.default"]] [["space default"]] "space default")
elseif(CASE STREQUAL "same-constant")
    expect_refusal([["ref": "text.primary"}]] [["ref": "text.primary"}, "section.title.line": {"ref": "text.primary"}]]
        "section.title.line" "sectionTitleLine")
elseif(CASE STREQUAL "duplicate-name")
    expect_refusal([["space.default": {]] [["space.default": {"ref": "ratio.half"}, "space.default": {]] "space.default" "twice")
elseif(CASE STREQUAL "duplicate-field")
    expect_refusal([["ref": "size.8"]] [["ref": "ratio.half", "ref": "size.8"]] "space.default" "ref" "twice")
elseif(CASE STREQUAL "duplicate-tier")
    expect_refusal([["component": {]] [["component": {}, "component": {]] "component" "twice")
elseif(CASE STREQUAL "number-out-of-range")
    expect_refusal([["value": 8]] [["value": 1e39]] "size.8" "malformed number")
elseif(CASE STREQUAL "unknown-tier")
    expect_refusal([["component": {]] [["componnent": {"a.b": {"ref": "text.primary"}}, "component": {]] "componnent")
elseif(CASE STREQUAL "tier-not-object")
    expect_refusal([["semantic": {]] [["semantic": [1], "other": {]] "semantic")
elseif(CASE STREQUAL "not-json")
    expect_refusal([["global": {]] [["global" {]] "tokens.json")
else()
    message(FATAL_ERROR "Unknown case: ${CASE}")
endif()
