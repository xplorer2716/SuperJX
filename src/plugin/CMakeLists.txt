# What the user installs: VST3 plugin and standalone program (RQ-BLD-002, DEC-BLD-002, DEC-DAW-001, DEC-DAW-002)

# These identifiers are permanent once a version is published: hosts find the plugin in projects by its codes
juce_add_plugin(SuperJX
    PRODUCT_NAME "SuperJX"
    COMPANY_NAME "Xplorer"
    BUNDLE_ID "io.github.xplorer2716.superjx"
    PLUGIN_MANUFACTURER_CODE Xplr
    PLUGIN_CODE Sjxe
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Instrument External
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    NEEDS_WINDOWS_MIDI_SERVICES FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

set(SUPERJX_PLUGIN_SOURCES Processor.cpp)
target_sources(SuperJX PRIVATE ${SUPERJX_PLUGIN_SOURCES})
target_include_directories(SuperJX PRIVATE "${PROJECT_SOURCE_DIR}/src")

# The sources of the JUCE modules are compiled in this target: strict warnings go to our files only (DEC-BLD-004)
get_target_property(SUPERJX_WARNING_OPTIONS superjx_warnings INTERFACE_COMPILE_OPTIONS)
set_source_files_properties(${SUPERJX_PLUGIN_SOURCES} PROPERTIES COMPILE_OPTIONS "${SUPERJX_WARNING_OPTIONS}")

target_compile_definitions(SuperJX PUBLIC
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=0)
target_link_libraries(SuperJX
    PRIVATE juce::juce_audio_utils superjx_midi_juce
    PUBLIC superjx_juce_options)
