add_library(assem assembly.cpp frame.cpp tile.cpp tiler.cpp emitter.cpp)
target_include_directories(assem PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(assem PUBLIC ir)
