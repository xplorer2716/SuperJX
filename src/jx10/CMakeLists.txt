# Knowledge of the JX-10: parameters and messages, without any port (DEC-BLD-003)

# The parameter descriptions are placed in the library (DEC-PRM-002)
set(SUPERJX_DESCRIPTIONS "${PROJECT_SOURCE_DIR}/data/jx10-vecoven3.json")
set(SUPERJX_EMBEDDED "${CMAKE_CURRENT_BINARY_DIR}/EmbeddedDescriptions.cpp")
add_custom_command(
    OUTPUT "${SUPERJX_EMBEDDED}"
    COMMAND "${CMAKE_COMMAND}" "-DINPUT=${SUPERJX_DESCRIPTIONS}" "-DOUTPUT=${SUPERJX_EMBEDDED}" -DSYMBOL=vecoven3Json
            -P "${PROJECT_SOURCE_DIR}/cmake/EmbedFile.cmake"
    DEPENDS "${SUPERJX_DESCRIPTIONS}" "${PROJECT_SOURCE_DIR}/cmake/EmbedFile.cmake"
    VERBATIM)

add_library(superjx_jx10 STATIC
    ParameterSet.cpp
    Protocol.cpp
    SysEx.cpp
    "${SUPERJX_EMBEDDED}")
target_include_directories(superjx_jx10 PUBLIC "${PROJECT_SOURCE_DIR}/src")

# The headers of juce_core only: its code is linked once, by the final program
target_include_directories(superjx_jx10 SYSTEM PRIVATE $<TARGET_PROPERTY:juce::juce_core,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_definitions(superjx_jx10 PRIVATE $<TARGET_PROPERTY:juce::juce_core,INTERFACE_COMPILE_DEFINITIONS>)
target_link_libraries(superjx_jx10 PRIVATE superjx_warnings superjx_juce_options)
