add_library(ssa ssa_cfg.cpp)
target_include_directories(ssa PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(ssa PUBLIC graph canon ir)
