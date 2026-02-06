#include "adapter.hpp"
#include <codecvt>
#include <cstdint>
#include <locale>
#include <string>

Token Adapter::next() { 
    TokenType t = static_cast<TokenType>(yylex());
    token.set_type(t); //Important
    return token;
}

Adapter::Adapter() : yyFlexLexer(), current_line_(1), current_column_(0) {}

Adapter::Adapter(std::istream &stream, std::ostream &output)
    : yyFlexLexer(stream, output), current_line_(1), current_column_(0) {}

const uint32_t Adapter::parse_codepoint(std::string lexeme) const {
    auto hex = lexeme.substr(3, lexeme.size() - 4);
    return std::stoul("0x" + hex, nullptr, 16);
}

const bool Adapter::is_valid_scalar(uint32_t codepoint) const {
    return codepoint <= 0x10FFFF &&
           !(codepoint >= 0xD800 && codepoint <= 0xDFFF);
}

const std::string Adapter::encode_utf8(uint32_t codepoint) const {
    std::u32string ustring{codepoint};
    // we pretend to not see the deprecated code
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wdeprecated-declarations"
    std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> converter;
    #pragma GCC diagnostic pop
    return converter.to_bytes(ustring);
}
