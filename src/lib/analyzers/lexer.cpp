#include "lexer.hpp"

namespace eta {
void Lexer::copy_location() {
    *yylloc_ = location_t{{current_line_, current_column_},
                          {current_line_, current_column_ + yyleng - 1}};
}

inline void Lexer::copy_value(const std::size_t leftTrim,
                              const std::size_t rightTrim, const bool trimCr) {
    std::size_t endPos = yyleng - rightTrim;
    if (trimCr && endPos != 0 && yytext[endPos - 1] == '\r') {
        --endPos;
    };
    yylval_->emplace<std::string>(yytext + leftTrim, yytext + endPos);
    // *yylval_ = std::string(yytext + leftTrim, yytext + endPos);
}

// TODO: add token type as string.
BisonParser::token::token_kind_type
Lexer::dump_token(BisonParser::token::token_kind_type token_type,
                  const std::string &text) {
    if (dump) {
        yyout << current_line_ << ":" << current_column_ << " " << text
              << std::endl;
    }
    return token_type;
}

} // namespace eta
