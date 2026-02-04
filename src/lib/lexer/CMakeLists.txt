find_package(FLEX REQUIRED)

set(LEXER_SPEC ${CMAKE_CURRENT_SOURCE_DIR}/lexer.lex)
set(LEXER_SRC ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp)
set(LEXER_HDR ${CMAKE_CURRENT_BINARY_DIR}/lexer.h)

flex_target(
    lexer
    "${LEXER_SPEC}"
    "${LEXER_SRC}"
    DEFINES_FILE "${LEXER_HDR}"
)

add_library(lexer 
    adapter.cpp 
    lexer_utils.cpp
    ${FLEX_lexer_OUTPUTS} 
)

target_include_directories(lexer PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
)
