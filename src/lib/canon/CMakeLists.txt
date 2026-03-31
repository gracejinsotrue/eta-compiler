add_library(canon linearizer.cpp basicblock.cpp ir_reorder.cpp)
target_include_directories(canon PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(canon PUBLIC ir backend-utils)
