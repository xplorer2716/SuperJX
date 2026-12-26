# Sound being edited and its exchange with the synthesizer, without JUCE (DEC-BLD-003, DEC-MID-004 to DEC-MID-007)
add_library(superjx_editor STATIC
    Change.cpp
    EditorSession.cpp
    Encoder.cpp
    NrpnReader.cpp
    SessionCore.cpp
    SoundChoices.cpp)
target_include_directories(superjx_editor PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(superjx_editor
    PUBLIC superjx_jx10 superjx_midi
    PRIVATE superjx_warnings)
