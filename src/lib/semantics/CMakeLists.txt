add_library(semantics context.cpp type.cpp typechecker.cpp)

target_include_directories(semantics PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
