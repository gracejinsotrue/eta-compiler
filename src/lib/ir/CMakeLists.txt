add_library(ir ir.cpp translator2.cpp canonicalizer.cpp constant_folder.cpp ir_reorder.cpp)
target_include_directories(ir PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(ir PUBLIC ast frontend-utils backend-utils)
