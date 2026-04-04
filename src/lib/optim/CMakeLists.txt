add_library(optim optim.cpp substitutor.cpp)
target_include_directories(optim PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(optim PUBLIC ir graph canon ssa)
