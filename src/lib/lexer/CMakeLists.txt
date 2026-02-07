find_package(FLEX REQUIRED)
find_package(BISON REQUIRED)

set(LEXER_SPEC ${CMAKE_CURRENT_SOURCE_DIR}/lexer.ll)
set(LEXER_SRC ${CMAKE_CURRENT_BINARY_DIR}/lex.yy.cpp)
set(PARSER_SPEC ${CMAKE_CURRENT_SOURCE_DIR}/parser.yy)

BISON_TARGET(
    parser 
    "${PARSER_SPEC}"
    ${CMAKE_CURRENT_BINARY_DIR}/my_parser.tab.cpp
    DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/my_parser.tab.hpp
    COMPILE_FLAGS "--language=c++"
    )

flex_target(
    lexer
    "${LEXER_SPEC}"
    "${LEXER_SRC}"
    COMPILE_FLAGS "--c++"
)

ADD_FLEX_BISON_DEPENDENCY(lexer parser)

add_library(analyzers
    ${FLEX_lexer_OUTPUTS}
    ${BISON_parser_OUTPUTS}
)


target_include_directories(analyzers PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
)

