add_library(ir translator.cpp)
add_dependencies(ir ast)
target_include_directories(semantics PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(semantics PRIVATE ast)
