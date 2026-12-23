# Check on a real JX-10, for the developers: neither distributed nor part of the plugin (TASK-MID-007, RQ-MID-001 to RQ-MID-003)

# Everything that can be tested without a device nor JUCE: it uses the layers below the device adapter only (RQ-BLD-004)
add_library(superjx_hardware_check_steps STATIC
    Describe.cpp
    HardwareCheck.cpp
    Journal.cpp
    RecordingPorts.cpp
    StreamTerminal.cpp)
target_include_directories(superjx_hardware_check_steps PUBLIC "${PROJECT_SOURCE_DIR}/tools")
target_link_libraries(superjx_hardware_check_steps
    PUBLIC superjx_editor
    PRIVATE superjx_warnings)

if(SUPERJX_BUILD_PLUGIN)
    juce_add_console_app(superjx_hardware_check NEEDS_WINDOWS_MIDI_SERVICES FALSE)
    target_sources(superjx_hardware_check PRIVATE Main.cpp)

    # The sources of the JUCE modules are compiled in this target: strict warnings go to our file only (DEC-BLD-004)
    get_target_property(SUPERJX_WARNING_OPTIONS superjx_warnings INTERFACE_COMPILE_OPTIONS)
    set_source_files_properties(Main.cpp PROPERTIES COMPILE_OPTIONS "${SUPERJX_WARNING_OPTIONS}")

    # The message thread runs the JUCE loop for short times between two looks at the console (DEC-MID-002, DEC-MID-006).
    # This option only adds the function that does it.
    target_compile_definitions(superjx_hardware_check PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(superjx_hardware_check PRIVATE
        juce::juce_audio_devices
        superjx_hardware_check_steps
        superjx_juce_options
        superjx_midi_juce)
endif()
