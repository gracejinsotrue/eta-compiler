cmake_minimum_required(VERSION 3.16)
project(
    EtaCompiler
    DESCRIPTION "CS4120 Eta Compiler Project"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_FLAGS "-Wall -g")

add_library(CLI11 INTERFACE)
target_include_directories(
    CLI11
    INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/vendor/CLI11
)

find_package(JNI)

# load libeta
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/src/lib)
# define etac binary
add_executable(etac ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
# define any preprocessor replacements that are annoying to do in code
target_compile_definitions(etac PRIVATE ETA_STDLIB_DIR="${CMAKE_CURRENT_SOURCE_DIR}/eta-stdlib")
target_compile_definitions(etac PRIVATE ETA_JAVA_INTERPRETER="${CMAKE_CURRENT_SOURCE_DIR}/vendor/java-interpreter/pa4_student_build")
# link CLI11 and libeta to etac
target_link_libraries(etac PRIVATE CLI11 JNI::JNI libeta)

add_subdirectory(tests EXCLUDE_FROM_ALL)
add_custom_target(build-tests DEPENDS all_tests)

include(tools.cmake)
