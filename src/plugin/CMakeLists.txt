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
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    ICON_BIG "${SUPERJX_ICON}"
    NEEDS_WINDOWS_MIDI_SERVICES FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

# Version of the build (RQ-BLD-009, RQ-BLD-010, DEC-BLD-008)
configure_file(Version.cpp.in "${CMAKE_CURRENT_BINARY_DIR}/Version.cpp" @ONLY)

set(SUPERJX_PLUGIN_SOURCES
    "${CMAKE_CURRENT_BINARY_DIR}/Version.cpp"
    ComponentList.cpp
    ControllerSettings.cpp
    HostMailbox.cpp
    HostNotes.cpp
    HostParameters.cpp
    Inventory.cpp
    JsonText.cpp
    MidiSettings.cpp
    Processor.cpp
    ProjectState.cpp
    SessionRelay.cpp
    ui/AboutView.cpp
    ui/AboutWindow.cpp
    ui/AlphaDial.cpp
    ui/HelpTip.cpp
    ui/Blur.cpp
    ui/Canvas.cpp
    ui/CharacterPainter.cpp
    ui/CommandStrip.cpp
    ui/ConnectionMenu.cpp
    ui/ConnectionPanel.cpp
    ui/ConnectionText.cpp
    ui/ControlLayout.cpp
    ui/ControlLookAndFeel.cpp
    ui/ControlSections.cpp
    ui/Controls.cpp
    ui/CopyMenu.cpp
    ui/DependenciesView.cpp
    ui/DisplayLayout.cpp
    ui/EditorWindow.cpp
    ui/EnvelopeDisplay.cpp
    ui/EnvelopeShape.cpp
    ui/InfoWindow.cpp
    ui/MainMenu.cpp
    ui/PlotDisplay.cpp
    ui/Fonts.cpp
    ui/Glass.cpp
    ui/Grain.cpp
    ui/Light.cpp
    ui/NameEntry.cpp
    ui/NumberMenu.cpp
    ui/Panel.cpp
    ui/ParameterControl.cpp
    ui/PatchArea.cpp
    ui/PixelImage.cpp
    ui/SegmentDisplay.cpp
    ui/SegmentShapes.cpp
    ui/SoundText.cpp
    ui/ToneColumn.cpp
    ui/WaveShapes.cpp
    ui/Wordmark.cpp)
target_sources(SuperJX PRIVATE ${SUPERJX_PLUGIN_SOURCES})
target_include_directories(SuperJX PRIVATE "${PROJECT_SOURCE_DIR}/src")

# Version block of the Windows files, one for both formats (RQ-BLD-010, DEC-BLD-009)
if(WIN32)
    string(REPLACE "." "," SUPERJX_VERSION_FIELDS "${SUPERJX_VERSION_NUMERIC}")
    set(SUPERJX_VERSION_RESOURCE "${CMAKE_CURRENT_BINARY_DIR}/Version.rc")
    configure_file(Version.rc.in "${SUPERJX_VERSION_RESOURCE}" @ONLY)
    target_compile_definitions(SuperJX PRIVATE JUCE_USER_DEFINED_RC_FILE="${SUPERJX_VERSION_RESOURCE}")
endif()

# The typeface and its licence, placed in the program unchanged (RQ-DSN-009, RQ-BLD-006, DEC-DSN-009)
juce_add_binary_data(superjx_fontdata
    HEADER_NAME FontData.h
    NAMESPACE superjx_fontdata
    SOURCES
    "${PROJECT_SOURCE_DIR}/${SUPERJX_Arimo_FOLDER}/Arimo[wght].ttf"
    "${PROJECT_SOURCE_DIR}/${SUPERJX_Arimo_FOLDER}/OFL.txt")
set_target_properties(superjx_fontdata PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

# The inventory of the third-party components made by the main build file (RQ-BLD-011, DEC-BLD-010)
juce_add_binary_data(superjx_inventorydata
    HEADER_NAME InventoryData.h
    NAMESPACE superjx_inventorydata
    SOURCES "${SUPERJX_INVENTORY}")
set_target_properties(superjx_inventorydata PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

# Application and window of the standalone program, which replace those of JUCE and their audio device (RQ-STA-016,
# RQ-STA-017, RQ-STA-018, DEC-STA-001, DEC-STA-005): compiled in this format only, so the VST3 plugin has none of this code
set(SUPERJX_STANDALONE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/SettingsFile.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/StandaloneApp.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ui/ApplicationContent.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ui/SettingsView.cpp")
target_sources(SuperJX_Standalone PRIVATE ${SUPERJX_STANDALONE_SOURCES})
target_compile_definitions(SuperJX_Standalone PRIVATE JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)

# On Linux, a file has no icon: the program gives it to its window (RQ-BLD-012, DEC-BLD-012)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    juce_add_binary_data(superjx_icondata
        HEADER_NAME IconData.h
        NAMESPACE superjx_icondata
        SOURCES "${SUPERJX_ICON}")
    target_link_libraries(SuperJX_Standalone PRIVATE superjx_icondata)
endif()

# The sources of the JUCE modules are compiled in this target: strict warnings go to our files only (DEC-BLD-004)
get_target_property(SUPERJX_WARNING_OPTIONS superjx_warnings INTERFACE_COMPILE_OPTIONS)
set_source_files_properties(${SUPERJX_PLUGIN_SOURCES} ${SUPERJX_STANDALONE_SOURCES}
    TARGET_DIRECTORY SuperJX SuperJX_Standalone
    PROPERTIES COMPILE_OPTIONS "${SUPERJX_WARNING_OPTIONS}")

target_compile_definitions(SuperJX PUBLIC
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=1)
target_link_libraries(SuperJX
    PRIVATE
        juce::juce_audio_utils
        superjx_design
        superjx_editor
        superjx_fontdata
        superjx_inventorydata
        superjx_midi_juce
    PUBLIC superjx_juce_options)
