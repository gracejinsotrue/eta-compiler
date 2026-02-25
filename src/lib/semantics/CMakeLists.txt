add_library(semantics context.cpp type.cpp typechecker.cpp)
add_dependencies(semantics analyzers)
target_include_directories(semantics PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(semantics
    PRIVATE analyzers
    PRIVATE frontend-utils
)