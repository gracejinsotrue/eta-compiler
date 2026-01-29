cmake_minimum_required(VERSION 3.16)
project(
    EtaCompiler
    DESCRIPTION "CS4120 Eta Compiler Project"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
# set(CMAKE_CXX_FLAGS "-Wall -O3")
set(CMAKE_CXX_FLAGS "-Wall -g")

add_library(CLI11 INTERFACE)
target_include_directories(CLI11 INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/external/CLI11
)

add_subdirectory(src/lib)
add_executable(etac src/main.cpp)
target_link_libraries(etac PRIVATE CLI11 libeta)
