find_package(FLEX REQUIRED)

set(LEXER_SPEC lexer.lex)
set(LEXER_SRC ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp)
set(LEXER_HDR ${CMAKE_CURRENT_BINARY_DIR}/lexer.h)

add_custom_command(
    OUTPUT ${LEXER_SRC} ${LEXER_HDR}
    COMMAND ${FLEX_EXECUTABLE}
            --outfile=${LEXER_SRC}
            --header-file=${LEXER_HDR}
            ${CMAKE_CURRENT_SOURCE_DIR}/${LEXER_SPEC}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${LEXER_SPEC}
    COMMENT "running flex on ${LEXER_SPEC}"
)

add_library(lexer lexer.cpp)

target_include_directories(lexer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
