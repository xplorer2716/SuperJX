# Pictures of the MIDI ports for the user manual (RQ-DOC-009, TASK-DOC-011): neither distributed nor part of the plugin. It uses the
# library that the formats of the plugin share, and the window of the settings of the standalone program.
add_executable(superjx_manual_pictures
    Main.cpp
    "${PROJECT_SOURCE_DIR}/src/plugin/ui/SettingsView.cpp")
target_include_directories(superjx_manual_pictures SYSTEM PRIVATE $<TARGET_PROPERTY:SuperJX,INCLUDE_DIRECTORIES>)
target_compile_definitions(superjx_manual_pictures PRIVATE $<TARGET_PROPERTY:SuperJX,COMPILE_DEFINITIONS>)
target_link_libraries(superjx_manual_pictures PRIVATE
    superjx_design
    superjx_editor
    superjx_fontdata
    superjx_jx10
    SuperJX
    superjx_warnings)

# It must go on running, although nobody uses it every day
if(SUPERJX_BUILD_TESTS)
    add_test(NAME manual_pictures COMMAND superjx_manual_pictures "${CMAKE_CURRENT_BINARY_DIR}")
endif()
