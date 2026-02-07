add_subdirectory(lexer)

add_library(libeta INTERFACE)

target_link_libraries(libeta INTERFACE analyzers)
