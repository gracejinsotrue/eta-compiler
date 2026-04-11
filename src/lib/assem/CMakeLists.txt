add_library(assem assembly.cpp frame.cpp emitter.cpp tiler.cpp trivial_reg_alloc.cpp)
target_include_directories(assem PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(assem PUBLIC ir)
