add_library(assem INTERFACE frame.cpp)
target_include_directories(assem INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(assem INTERFACE ir)
