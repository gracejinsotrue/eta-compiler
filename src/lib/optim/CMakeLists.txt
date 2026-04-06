add_library(optim copy_prop_visitor.cpp dead_code_eliminator.cpp)
target_include_directories(optim PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(optim PUBLIC backend-utils ir graph canon ssa)
