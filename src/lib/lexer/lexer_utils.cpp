#include "lexer_utils.hpp"
#include <format>

uint32_t parse_codepoint(std::string_view lexeme) {
    auto hex = lexeme.substr(3, lexeme.size() - 4); 
    uint32_t codepoint = 0;
    for (char c : hex) {
        codepoint <<= 4;
        if ('0' <= c && c <= '9') codepoint |= c - '0';
        else if ('a' <= c && c <= 'f') codepoint |= c - 'a' + 10;
        else if ('A' <= c && c <= 'F') codepoint |= c - 'A' + 10;
    }
    return codepoint;
}

bool is_valid_scalar(uint32_t codepoint) {
    return codepoint <= 0x10FFFF && !(codepoint >= 0xD800 && codepoint <= 0xDFFF);
}

std::string encode_utf8(uint32_t codepoint) {
    std::string out;
    if (codepoint <= 0x7F) {
        out.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
    return out;
}