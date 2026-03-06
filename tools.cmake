file(
    GLOB_RECURSE
    ALL_CXX_SOURCE_FILES
    src/*.[ch]pp
)

find_program(CLANG_FORMAT "clang-format")
if (CLANG_FORMAT)
    add_custom_target(
        clang-format
        COMMAND ${CLANG_FORMAT}
        -style=file
        -i
        ${ALL_CXX_SOURCE_FILES}
    )
endif()
