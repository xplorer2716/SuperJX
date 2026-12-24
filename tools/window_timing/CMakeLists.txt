# Measure of the update time of the window, for the developers: neither distributed nor part of the plugin (TASK-GUI-007,
# RQ-GUI-016). It uses the library that the formats of the plugin share, as the tests of the window do.
add_executable(superjx_window_timing Main.cpp)
target_include_directories(superjx_window_timing SYSTEM PRIVATE $<TARGET_PROPERTY:SuperJX,INCLUDE_DIRECTORIES>)
target_compile_definitions(superjx_window_timing PRIVATE $<TARGET_PROPERTY:SuperJX,COMPILE_DEFINITIONS>)
target_link_libraries(superjx_window_timing PRIVATE
    superjx_design
    superjx_editor
    superjx_fontdata
    superjx_jx10
    SuperJX
    superjx_warnings)
