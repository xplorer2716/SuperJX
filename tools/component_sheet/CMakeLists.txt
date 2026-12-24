# Images of every component in every state, for the review of the look by the owner: neither distributed nor part of the plugin
# (TASK-DSN-007). It uses the library that the formats of the plugin share, as the tests of the window do.
add_executable(superjx_component_sheet Main.cpp)
target_include_directories(superjx_component_sheet SYSTEM PRIVATE $<TARGET_PROPERTY:SuperJX,INCLUDE_DIRECTORIES>)
target_compile_definitions(superjx_component_sheet PRIVATE $<TARGET_PROPERTY:SuperJX,COMPILE_DEFINITIONS>)
target_link_libraries(superjx_component_sheet PRIVATE
    superjx_design
    superjx_editor
    superjx_fontdata
    superjx_jx10
    SuperJX
    superjx_warnings)

# It must go on running, although nobody uses it every day
if(SUPERJX_BUILD_TESTS)
    add_test(NAME component_sheet COMMAND superjx_component_sheet "${CMAKE_CURRENT_BINARY_DIR}")
endif()
