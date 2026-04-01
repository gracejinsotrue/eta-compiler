add_library(graph node.cpp graph.cpp def_use_visitor.cpp blockflowgraph.cpp)
target_include_directories(graph PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(graph PUBLIC ir)
