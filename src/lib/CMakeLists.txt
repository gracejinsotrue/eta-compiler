add_subdirectory(ast)
add_subdirectory(analyzers)
add_subdirectory(semantics)

target_link_libraries(semantics PUBLIC ast)
target_link_libraries(analyzers PUBLIC ast semantics)

add_library(libeta INTERFACE)

target_link_libraries(libeta INTERFACE analyzers semantics)
