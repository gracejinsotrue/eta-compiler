add_subdirectory(ast)
add_subdirectory(analyzers)
add_subdirectory(semantics)
add_subdirectory(frontend-utils)
add_subdirectory(backend-utils)
add_subdirectory(ir)
add_subdirectory(canon)
add_subdirectory(graph)

add_library(libeta INTERFACE)

target_link_libraries(libeta INTERFACE analyzers semantics frontend-utils backend-utils ir canon graph)
