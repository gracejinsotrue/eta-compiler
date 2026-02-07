find_package(FLEX REQUIRED)
find_package(BISON REQUIRED)

set(LEXER_SPEC ${CMAKE_CURRENT_SOURCE_DIR}/eta-lexer.ll)
set(LEXER_OUT ${CMAKE_CURRENT_BINARY_DIR}/eta-lex.yy.cpp)
set(PARSER_SPEC ${CMAKE_CURRENT_SOURCE_DIR}/eta-parser.yy)
set(PARSER_OUT ${CMAKE_CURRENT_BINARY_DIR}/eta-parser.tab.cpp)
set(PARSER_HDR ${CMAKE_CURRENT_BINARY_DIR}/eta-parser.tab.hpp)

BISON_TARGET(
    parser 
    "${PARSER_SPEC}"
    "${PARSER_OUT}"
    DEFINES_FILE "${PARSER_HDR}"
    COMPILE_FLAGS "--language=c++"
    )

flex_target(
    lexer
    "${LEXER_SPEC}"
    "${LEXER_OUT}"
    COMPILE_FLAGS "--c++"
)

ADD_FLEX_BISON_DEPENDENCY(lexer parser)

add_library(eta-analyzers
    ${FLEX_lexer_OUTPUTS}
    ${BISON_parser_OUTPUTS}
)


target_include_directories(eta-analyzers PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
)

