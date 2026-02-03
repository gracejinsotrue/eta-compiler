cmake_minimum_required(VERSION 3.16)
project(
    EtaCompiler
    DESCRIPTION "CS4120 Eta Compiler Project"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
# set(CMAKE_CXX_FLAGS "-Wall -O3")
set(CMAKE_CXX_FLAGS "-Wall -g")

enable_testing()

add_library(CLI11 INTERFACE)
target_include_directories(
    CLI11
    INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/vendor/CLI11
)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/src/lib)
add_executable(etac ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
target_link_libraries(etac PRIVATE CLI11 libeta)

add_subdirectory(tests)
