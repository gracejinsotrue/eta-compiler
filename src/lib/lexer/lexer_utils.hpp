#ifndef LEXER_UTILS_HPP
#define LEXER_UTILS_HPP

#include <string>
#include <string_view>
#include <cstdint>

// Parses a Unicode codepoint from a Unicode literal lexeme of the form \x{XXXXXX}
uint32_t parse_codepoint(std::string_view lexeme);

// Checks if a Unicode codepoint is a valid scalar value
bool is_valid_scalar(uint32_t codepoint);

// Encodes a Unicode codepoint into a UTF-8 string
std::string encode_utf8(uint32_t codepoint);


#endif