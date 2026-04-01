add_library(ssa ssa_converter.cpp)
target_include_directories(ssa PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(ssa PUBLIC graph)
