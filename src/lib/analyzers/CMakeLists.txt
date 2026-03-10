find_package(FLEX REQUIRED)
find_package(BISON REQUIRED)

# (MAC computers) Find the Flex C++ header FlexLexer.h, 
# which is not always in the same place as the flex executable.
if(NOT FLEX_INCLUDE_DIR)
    find_path(
        FLEX_INCLUDE_DIR
        NAMES FlexLexer.h
        HINTS
            /opt/homebrew/opt/flex/include
            /usr/local/opt/flex/include
            /opt/homebrew/include
            /usr/local/include
    )
endif()

if(NOT FLEX_INCLUDE_DIR)
    message(
        FATAL_ERROR
        "Flex C++ header FlexLexer.h was not found. Install flex and reconfigure, "
        "or pass -DFLEX_INCLUDE_DIR=/path/to/flex/include "
        "(and optionally -DFLEX_EXECUTABLE=/path/to/flex)."
    )
endif()

set(LEXER_SPEC ${CMAKE_CURRENT_SOURCE_DIR}/lexer.lex)
set(LEXER_OUT ${CMAKE_CURRENT_BINARY_DIR}/lex.yy.cpp)
set(PARSER_SPEC ${CMAKE_CURRENT_SOURCE_DIR}/parser.yy)
set(PARSER_OUT ${CMAKE_CURRENT_BINARY_DIR}/parser.tab.cpp)
set(PARSER_HDR ${CMAKE_CURRENT_BINARY_DIR}/parser.tab.hpp)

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

add_library(analyzers
    lexer.cpp
    ${FLEX_lexer_OUTPUTS}
    ${BISON_parser_OUTPUTS}
)

target_include_directories(analyzers PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
    ${FLEX_INCLUDE_DIR}
)

target_link_libraries(analyzers PUBLIC ast semantics frontend-utils)
