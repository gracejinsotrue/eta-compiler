add_library(ir ir.cpp translator2.cpp constant_folder.cpp quadruple.cpp)
target_include_directories(ir PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(ir PUBLIC ast canon frontend-utils backend-utils)
