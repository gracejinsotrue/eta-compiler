cmake_minimum_required(VERSION 3.16)
project(
    EtaCompiler
    DESCRIPTION "CS4120 Eta Compiler Project"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
# set(CMAKE_CXX_FLAGS "-Wall -O3")
set(CMAKE_CXX_FLAGS "-Wall -g")

# --- Testing Setup ---
enable_testing()

add_library(CLI11 INTERFACE)
target_include_directories(CLI11 INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/nrr36/vendor/CLI11
)

add_subdirectory(nrr36/src/lib)
add_executable(etac nrr36/src/main.cpp)
target_link_libraries(etac PRIVATE CLI11 libeta)

# --- Add Unit Tests ---
# Create an executable for the unit tests
add_executable(lexer_unit_tests tests/lexer_test.cpp)

# Link against the lexer library (libeta)
target_link_libraries(lexer_unit_tests PRIVATE libeta)

# Register the test with CTest
add_test(NAME LexerInMemoryTests COMMAND lexer_unit_tests)