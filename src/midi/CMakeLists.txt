# Ports, without knowledge of the synthesizer nor of JUCE (DEC-BLD-003, DEC-MID-001)
find_package(Threads REQUIRED)

add_library(superjx_midi STATIC
    SimulatedPorts.cpp)
target_include_directories(superjx_midi PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(superjx_midi
    PUBLIC Threads::Threads
    PRIVATE superjx_warnings)
