# One test program per layer (RQ-BLD-003, DEC-BLD-006)

# Seconds after which a blocked test fails, since threads are tested (RQ-MID-012)
set(SUPERJX_TEST_TIMEOUT 60)

add_executable(superjx_tests_structure
    structure/Dependencies.cpp
    structure/DependenciesTests.cpp
    structure/IntegrationWorkflowTests.cpp
    structure/InventoryTests.cpp
    structure/LayerIncludes.cpp
    structure/LayerIncludesTests.cpp
    structure/StandaloneSourcesTests.cpp
    structure/VersionTests.cpp)
target_compile_definitions(superjx_tests_structure PRIVATE
    SUPERJX_ROOT_DIR="${PROJECT_SOURCE_DIR}"
    SUPERJX_SOURCE_DIR="${PROJECT_SOURCE_DIR}/src"
    $<TARGET_PROPERTY:juce::juce_core,INTERFACE_COMPILE_DEFINITIONS>)
# For its test only (RQ-BLD-011)
set_source_files_properties(structure/InventoryTests.cpp PROPERTIES COMPILE_DEFINITIONS
    "SUPERJX_INVENTORY=\"${SUPERJX_INVENTORY}\";SUPERJX_EXPECTED_VERSION_FULL=\"${SUPERJX_VERSION_FULL}\";SUPERJX_EXPECTED_TIMESTAMP=\"${SUPERJX_VERSION_TIMESTAMP}\"")
target_include_directories(superjx_tests_structure SYSTEM PRIVATE
    $<TARGET_PROPERTY:juce::juce_core,INTERFACE_INCLUDE_DIRECTORIES>)
target_link_libraries(superjx_tests_structure PRIVATE
    superjx_juce_core superjx_juce_options superjx_warnings Catch2::Catch2WithMain)
catch_discover_tests(superjx_tests_structure PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})

# The script that derives the version (RQ-BLD-009, DEC-BLD-007). On Windows, the Bash of Git: the one of the system starts Linux
find_package(Git REQUIRED)
if(WIN32)
    get_filename_component(SUPERJX_GIT_FOLDER "${GIT_EXECUTABLE}" DIRECTORY)
    find_program(SUPERJX_BASH bash REQUIRED NO_DEFAULT_PATH
        PATHS "${SUPERJX_GIT_FOLDER}/../bin" "${SUPERJX_GIT_FOLDER}/../../bin")
else()
    find_program(SUPERJX_BASH bash REQUIRED)
endif()
# Scripts of the local actions, each with its tests, which start nothing on GitHub (DEC-CIN-011)
function(superjx_add_script_test name tests script)
    add_test(NAME "${name}"
        COMMAND "${SUPERJX_BASH}" "${CMAKE_CURRENT_SOURCE_DIR}/workflows/${tests}" "${PROJECT_SOURCE_DIR}/.github/actions/${script}")
    set_tests_properties("${name}" PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})
endfunction()
superjx_add_script_test("Version script [RQ-BLD-009]" ResolveVersionTests.sh resolve-version/resolve-version.sh)
superjx_add_script_test("Archive script [RQ-CIN-010]" PackageDeploymentTests.sh package-deployment/package-deployment.sh)
superjx_add_script_test("Publication script [RQ-CIN-008][RQ-CIN-009][RQ-CIN-011][RQ-CIN-014]" PublishDeploymentTests.sh
    publish-deployment/publish-deployment.sh)

# The workflows are those that their script writes (RQ-CIN-001, DEC-CIN-010)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME "Generated workflows [DEC-CIN-010]"
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/workflows/generate_workflows.py" --check)
set_tests_properties("Generated workflows [DEC-CIN-010]" PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})

# Text, pictures and links of the user manual; its PDF is made by the deliveries
add_test(NAME "User manual [RQ-DOC-009][RQ-DOC-010]"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/manual/build_manual_tests.py")
set_tests_properties("User manual [RQ-DOC-009][RQ-DOC-010]" PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})

add_executable(superjx_tests_design
    design/Contrast.cpp
    design/ContrastTests.cpp
    design/LayoutTests.cpp
    design/RawValues.cpp
    design/RawValuesTests.cpp
    design/TokensTests.cpp)
target_compile_definitions(superjx_tests_design PRIVATE
    SUPERJX_DESIGN_DOCUMENT="${PROJECT_SOURCE_DIR}/agnos-process/1.requirements/FTR-DSN-001-design-system.md"
    SUPERJX_TOKEN_HEADER="${SUPERJX_TOKEN_HEADER}"
    SUPERJX_PLUGIN_SOURCE_DIR="${PROJECT_SOURCE_DIR}/src/plugin")
target_link_libraries(superjx_tests_design PRIVATE superjx_design superjx_warnings Catch2::Catch2WithMain)
catch_discover_tests(superjx_tests_design PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})

# The script that makes the token headers, on valid and wrong files (RQ-DSN-004, DEC-DSN-003)
foreach(case IN ITEMS valid changed-value unknown-reference component-to-global component-to-component
        semantic-to-semantic raw-value value-beside-reference malformed-colour malformed-number unknown-type
        malformed-name same-constant duplicate-name duplicate-field duplicate-tier number-out-of-range
        unknown-tier tier-not-object not-json)
    add_test(NAME "Token script: ${case} [RQ-DSN-004]"
        COMMAND "${CMAKE_COMMAND}" "-DSCRIPT=${SUPERJX_TOKEN_SCRIPT}" "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/token-script"
                -DCASE=${case} -P "${CMAKE_CURRENT_SOURCE_DIR}/design/TokenScriptTest.cmake")
    set_tests_properties("Token script: ${case} [RQ-DSN-004]" PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})
endforeach()

# Code of juce_core for the tests of the lower layers, compiled without our strict warnings
add_library(superjx_juce_core STATIC)
target_link_libraries(superjx_juce_core PRIVATE juce::juce_core superjx_juce_options)

add_executable(superjx_tests_jx10
    jx10/ParameterFactsTests.cpp
    jx10/ParameterSetTests.cpp
    jx10/ProtocolTests.cpp
    jx10/SoundDataTests.cpp
    jx10/SysExTests.cpp)
target_compile_definitions(superjx_tests_jx10 PRIVATE
    SUPERJX_FACT_INDEX="${PROJECT_SOURCE_DIR}/agnos-process/0.facts/_index/facts.jsonl"
    SUPERJX_HARDWARE_FOLDER="${PROJECT_SOURCE_DIR}/agnos-process/0.facts/hardware"
    SUPERJX_PATCH_FOLDER="${PROJECT_SOURCE_DIR}/agnos-process/0.facts/patches")
target_link_libraries(superjx_tests_jx10 PRIVATE superjx_jx10 superjx_juce_core superjx_warnings Catch2::Catch2WithMain)
catch_discover_tests(superjx_tests_jx10 PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})

add_executable(superjx_tests_midi
    midi/SendQueueTests.cpp
    midi/SendingThreadTests.cpp
    midi/SimulatedPortsTests.cpp)
target_link_libraries(superjx_tests_midi PRIVATE superjx_midi superjx_warnings Catch2::Catch2WithMain)
catch_discover_tests(superjx_tests_midi PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})

add_executable(superjx_tests_editor
    editor/ChangeTests.cpp
    editor/ControllerAssignmentTests.cpp
    editor/ControllerChangesTests.cpp
    editor/ControllerPortTests.cpp
    editor/EditorSessionTests.cpp
    editor/EncoderTests.cpp
    editor/HostChangesTests.cpp
    editor/HostPlayingTests.cpp
    editor/NrpnReaderTests.cpp
    editor/NrpnReceptionTests.cpp
    editor/PatchEditingTests.cpp
    editor/PlayedMessagesTests.cpp
    editor/ProgramSelectionTests.cpp
    editor/SessionCoreTests.cpp
    editor/SoundChoicesTests.cpp
    editor/SoundMessages.cpp
    editor/ToneEditingTests.cpp
    editor/WholeSoundTests.cpp)
target_link_libraries(superjx_tests_editor PRIVATE superjx_editor superjx_juce_core superjx_warnings Catch2::Catch2WithMain)
catch_discover_tests(superjx_tests_editor PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})

# Steps of the check on a real JX-10, with simulated ports (RQ-MID-012)
add_executable(superjx_tests_hardware_check
    editor/SoundMessages.cpp
    hardware_check/CheckBench.cpp
    hardware_check/DescribeTests.cpp
    hardware_check/HardwareCheckTests.cpp
    hardware_check/JournalTests.cpp
    hardware_check/StreamTerminalTests.cpp)
target_include_directories(superjx_tests_hardware_check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(superjx_tests_hardware_check PRIVATE
    superjx_hardware_check_steps superjx_juce_core superjx_warnings Catch2::Catch2WithMain)
catch_discover_tests(superjx_tests_hardware_check PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})

if(SUPERJX_BUILD_PLUGIN)
    # Code of juce_audio_devices for the tests of the device adapter, compiled without our strict warnings
    add_library(superjx_juce_audio_devices STATIC)
    target_link_libraries(superjx_juce_audio_devices PRIVATE juce::juce_audio_devices superjx_juce_options)

    add_executable(superjx_tests_midi_juce
        midi_juce/JucePortsTests.cpp
        midi_juce/ListWatchTests.cpp
        midi_juce/MessagesTests.cpp
        midi_juce/ReservationTests.cpp)
    target_include_directories(superjx_tests_midi_juce SYSTEM PRIVATE
        $<TARGET_PROPERTY:juce::juce_audio_devices,INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(superjx_tests_midi_juce PRIVATE
        $<TARGET_PROPERTY:juce::juce_audio_devices,INTERFACE_COMPILE_DEFINITIONS>)
    target_link_libraries(superjx_tests_midi_juce PRIVATE
        superjx_midi_juce superjx_juce_audio_devices superjx_juce_options superjx_warnings Catch2::Catch2WithMain)
    catch_discover_tests(superjx_tests_midi_juce PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})

    # The plugin is tested through the library that its formats share
    add_executable(superjx_tests_plugin
        PendingMessages.cpp
        editor/SoundMessages.cpp
        plugin/ControllerSettingsTests.cpp
        plugin/HostAutomationTests.cpp
        plugin/HostNotesTests.cpp
        plugin/HostParametersTests.cpp
        plugin/HostReportTests.cpp
        plugin/InventoryTests.cpp
        plugin/ProcessorTests.cpp
        plugin/ProjectSendingTests.cpp
        plugin/ProjectStateTests.cpp
        plugin/SessionRelayTests.cpp
        plugin/VersionTests.cpp)
    target_include_directories(superjx_tests_plugin PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_include_directories(superjx_tests_plugin SYSTEM PRIVATE $<TARGET_PROPERTY:SuperJX,INCLUDE_DIRECTORIES>)
    target_compile_definitions(superjx_tests_plugin PRIVATE
        $<TARGET_PROPERTY:SuperJX,COMPILE_DEFINITIONS>
        SUPERJX_HOST_PARAMETERS="${CMAKE_CURRENT_SOURCE_DIR}/plugin/host_parameters.txt"
        SUPERJX_INVENTORY="${SUPERJX_INVENTORY}")
    # For its test only (RQ-BLD-009)
    set_source_files_properties(plugin/VersionTests.cpp PROPERTIES COMPILE_DEFINITIONS
        "SUPERJX_EXPECTED_VERSION_NUMERIC=\"${SUPERJX_VERSION_NUMERIC}\";SUPERJX_EXPECTED_VERSION_FULL=\"${SUPERJX_VERSION_FULL}\"")
    target_link_libraries(superjx_tests_plugin PRIVATE
        SuperJX superjx_editor superjx_warnings Catch2::Catch2WithMain)
    catch_discover_tests(superjx_tests_plugin PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})

    # User interface of the plugin, tested through the same library and drawn into images, without a screen (RQ-BLD-003)
    add_executable(superjx_tests_ui
        PendingMessages.cpp
        editor/SoundMessages.cpp
        ui/AboutTests.cpp
        ui/AlphaDialTests.cpp
        ui/HelpTipTests.cpp
        ui/CommandStripTests.cpp
        ui/ComponentListTests.cpp
        ui/ConnectionPanelTests.cpp
        ui/ControlLayoutTests.cpp
        ui/ControlsTests.cpp
        ui/EditorWindowTests.cpp
        ui/EnvelopeDisplayTests.cpp
        ui/MainMenuTests.cpp
        ui/FontsTests.cpp
        ui/JuceLifetime.cpp
        ui/NameEntryTests.cpp
        ui/NumberMenuTests.cpp
        ui/DisplaysTests.cpp
        ui/PatchAreaTests.cpp
        ui/SegmentDisplayTests.cpp
        ui/SettingsTests.cpp
        ui/SettingsViewTests.cpp
        ui/ToneColumnTests.cpp
        ui/WindowBench.cpp
        ui/WordmarkTests.cpp
        # Code of the standalone program, which the shared library does not have (RQ-STA-018, DEC-STA-005)
        "${PROJECT_SOURCE_DIR}/src/plugin/SettingsFile.cpp"
        "${PROJECT_SOURCE_DIR}/src/plugin/ui/ApplicationContent.cpp"
        "${PROJECT_SOURCE_DIR}/src/plugin/ui/SettingsView.cpp")
    target_include_directories(superjx_tests_ui PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_include_directories(superjx_tests_ui SYSTEM PRIVATE $<TARGET_PROPERTY:SuperJX,INCLUDE_DIRECTORIES>)
    target_compile_definitions(superjx_tests_ui PRIVATE
        $<TARGET_PROPERTY:SuperJX,COMPILE_DEFINITIONS>
        SUPERJX_ARIMO_PATH="${PROJECT_SOURCE_DIR}/${SUPERJX_Arimo_FOLDER}")
    target_link_libraries(superjx_tests_ui PRIVATE
        superjx_design
        superjx_editor
        superjx_fontdata
        superjx_jx10
        SuperJX
        superjx_warnings
        Catch2::Catch2WithMain)
    if(APPLE)
        target_link_libraries(superjx_tests_plugin PRIVATE "-framework CoreFoundation")
        target_link_libraries(superjx_tests_ui PRIVATE "-framework CoreFoundation")
    endif()
    catch_discover_tests(superjx_tests_ui PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})

    # Program of Steinberg that checks a VST3 plugin, in a build of its own (RQ-DAW-016, DEC-DAW-011)
    include(ExternalProject)
    set(SUPERJX_VALIDATOR_FOLDER "${CMAKE_CURRENT_BINARY_DIR}/vst3-validator")
    ExternalProject_Add(superjx_vst3_validator
        SOURCE_DIR "${vst3validator_SOURCE_DIR}"
        BINARY_DIR "${SUPERJX_VALIDATOR_FOLDER}"
        CMAKE_ARGS
            -DCMAKE_BUILD_TYPE=Release
            -DSMTG_ENABLE_VSTGUI_SUPPORT=OFF
            -DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF
            -DSMTG_ENABLE_VST3_HOSTING_EXAMPLES=OFF
            -DSMTG_RUN_VST_VALIDATOR=OFF
        BUILD_COMMAND "${CMAKE_COMMAND}" --build "${SUPERJX_VALIDATOR_FOLDER}" --config Release --target validator
        INSTALL_COMMAND "")

    add_test(NAME "VST3 validator [RQ-DAW-016]"
        COMMAND "${SUPERJX_VALIDATOR_FOLDER}/bin/Release/validator${CMAKE_EXECUTABLE_SUFFIX}"
                "$<TARGET_GENEX_EVAL:SuperJX_VST3,$<TARGET_PROPERTY:SuperJX_VST3,JUCE_PLUGIN_ARTEFACT_FILE>>")
    set_tests_properties("VST3 validator [RQ-DAW-016]" PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})

    # Version fields of both deliverables, and libraries that they need (RQ-BLD-010, RQ-BLD-013, DEC-BLD-009, DEC-BLD-011)
    if(WIN32)
        get_filename_component(SUPERJX_LINKER_FOLDER "${CMAKE_LINKER}" DIRECTORY)
        find_program(SUPERJX_DUMPBIN dumpbin REQUIRED HINTS "${SUPERJX_LINKER_FOLDER}")
        foreach(format IN ITEMS VST3 Standalone)
            add_test(NAME "Windows version: ${format} [RQ-BLD-010]"
                COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/plugin/WindowsVersionTest.ps1"
                        -File "$<TARGET_FILE:SuperJX_${format}>"
                        -Numeric "${SUPERJX_VERSION_NUMERIC}" -Full "${SUPERJX_VERSION_FULL}")
            set_tests_properties("Windows version: ${format} [RQ-BLD-010]" PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})
            add_test(NAME "Windows imports: ${format} [RQ-BLD-013]"
                COMMAND "${CMAKE_COMMAND}" "-DDUMPBIN=${SUPERJX_DUMPBIN}" "-DFILE=$<TARGET_FILE:SuperJX_${format}>"
                        -P "${CMAKE_CURRENT_SOURCE_DIR}/plugin/WindowsImportsTest.cmake")
            set_tests_properties("Windows imports: ${format} [RQ-BLD-013]" PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})
        endforeach()
        add_test(NAME "Windows icon [RQ-BLD-012]"
            COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/plugin/WindowsIconTest.ps1"
                    -File "$<TARGET_FILE:SuperJX_Standalone>" -Drawing "${SUPERJX_ICON}")
        set_tests_properties("Windows icon [RQ-BLD-012]" PROPERTIES TIMEOUT ${SUPERJX_TEST_TIMEOUT})
    endif()
endif()
