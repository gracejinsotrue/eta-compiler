add_library(canon linearizer.cpp ir_reorder.cpp basicblock.cpp)
target_include_directories(canon PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(canon PUBLIC ir backend-utils)
