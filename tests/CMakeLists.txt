# One test program per layer (RQ-BLD-003, DEC-BLD-006)
add_executable(superjx_tests_structure
    structure/LayerIncludes.cpp
    structure/LayerIncludesTests.cpp)
target_compile_definitions(superjx_tests_structure PRIVATE SUPERJX_SOURCE_DIR="${PROJECT_SOURCE_DIR}/src")
target_link_libraries(superjx_tests_structure PRIVATE superjx_warnings Catch2::Catch2WithMain)
catch_discover_tests(superjx_tests_structure)

add_executable(superjx_tests_jx10
    jx10/ProtocolTests.cpp)
target_link_libraries(superjx_tests_jx10 PRIVATE superjx_jx10 superjx_warnings Catch2::Catch2WithMain)
catch_discover_tests(superjx_tests_jx10)
