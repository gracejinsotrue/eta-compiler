add_subdirectory(analyzer)

add_library(libeta INTERFACE)

target_link_libraries(libeta INTERFACE analyzers)
