# MIDI devices of the system, given to the midi layer through JUCE (DEC-BLD-003, DEC-MID-002)
add_library(superjx_midi_juce STATIC
    JucePorts.cpp
    ListWatch.cpp
    Messages.cpp
    Reservation.cpp)

# The headers of juce_audio_devices only: its code is linked once, by the final program
target_include_directories(superjx_midi_juce SYSTEM PRIVATE
    $<TARGET_PROPERTY:juce::juce_audio_devices,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_definitions(superjx_midi_juce PRIVATE
    $<TARGET_PROPERTY:juce::juce_audio_devices,INTERFACE_COMPILE_DEFINITIONS>)
target_link_libraries(superjx_midi_juce
    PUBLIC superjx_midi
    PRIVATE superjx_warnings superjx_juce_options)
