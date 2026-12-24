# Design tokens as constants, without code nor JUCE (RQ-DSN-003, RQ-BLD-004, DEC-DSN-003, DEC-DSN-004)
set(SUPERJX_TOKENS "${PROJECT_SOURCE_DIR}/data/design-tokens.json")
set(SUPERJX_TOKEN_SCRIPT "${PROJECT_SOURCE_DIR}/cmake/DesignTokens.cmake")
set(SUPERJX_GENERATED "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(SUPERJX_TOKEN_HEADER "${SUPERJX_GENERATED}/design/Tokens.hpp")
set(SUPERJX_TOKEN_TABLE "${SUPERJX_GENERATED}/design/TokenTable.hpp")
add_custom_command(
    OUTPUT "${SUPERJX_TOKEN_HEADER}" "${SUPERJX_TOKEN_TABLE}"
    COMMAND "${CMAKE_COMMAND}" "-DINPUT=${SUPERJX_TOKENS}" "-DHEADER=${SUPERJX_TOKEN_HEADER}"
            "-DTABLE=${SUPERJX_TOKEN_TABLE}" -P "${SUPERJX_TOKEN_SCRIPT}"
    DEPENDS "${SUPERJX_TOKENS}" "${SUPERJX_TOKEN_SCRIPT}"
    VERBATIM)
add_custom_target(superjx_design_tokens DEPENDS "${SUPERJX_TOKEN_HEADER}" "${SUPERJX_TOKEN_TABLE}")

add_library(superjx_design INTERFACE)
target_include_directories(superjx_design INTERFACE "${PROJECT_SOURCE_DIR}/src" "${SUPERJX_GENERATED}")
add_dependencies(superjx_design superjx_design_tokens)

# For the tests of the script and of the header
set(SUPERJX_TOKEN_SCRIPT "${SUPERJX_TOKEN_SCRIPT}" PARENT_SCOPE)
set(SUPERJX_TOKEN_HEADER "${SUPERJX_TOKEN_HEADER}" PARENT_SCOPE)
