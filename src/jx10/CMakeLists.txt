# Knowledge of the JX-10: parameters and messages, without any port (DEC-BLD-003)
add_library(superjx_jx10 STATIC
    Protocol.cpp)
target_include_directories(superjx_jx10 PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(superjx_jx10 PRIVATE superjx_warnings)
