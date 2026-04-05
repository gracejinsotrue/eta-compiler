add_library(backend-utils def_use_visitor.cpp renamer.cpp substitutor.cpp)
target_include_directories(backend-utils INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(backend-utils PUBLIC ir)