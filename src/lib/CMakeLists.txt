add_subdirectory(eta-analyzer)

add_library(libeta INTERFACE)

target_link_libraries(libeta INTERFACE eta-analyzers)
