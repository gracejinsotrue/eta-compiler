add_subdirectory(analyzers)
add_subdirectory(exceptions)

add_library(libeta INTERFACE)

target_link_libraries(libeta INTERFACE analyzers exceptions)
