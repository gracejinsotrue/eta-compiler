add_subdirectory(ast)
add_subdirectory(analyzers)
add_subdirectory(semantics)
add_subdirectory(frontend-utils)

target_link_libraries(semantics PUBLIC ast frontend-utils )
target_link_libraries(analyzers PUBLIC ast semantics frontend-utils)

add_library(libeta INTERFACE)

target_link_libraries(libeta INTERFACE analyzers semantics frontend-utils)
