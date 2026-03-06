#include "lexer.hpp"
#include "location_t.hpp"
#include <format>

namespace eta {
void Lexer::copy_location() {
    yylloc_->file_id = file_id_;
    yylloc_->start.line = start_line_;
    yylloc_->start.column = start_column_;
    yylloc_->end.line = end_line_;
    yylloc_->end.column = end_column_;
}

void Lexer::copy_value(const std::size_t leftTrim, const std::size_t rightTrim,
                       const bool trimCr) {
    std::size_t endPos = yyleng - rightTrim;
    if (trimCr && endPos != 0 && yytext[endPos - 1] == '\r') {
        --endPos;
    };
    yylval_->emplace<std::string>(yytext + leftTrim, yytext + endPos);
    // *yylval_ = std::string(yytext + leftTrim, yytext + endPos);
}

BisonParser::token::token_kind_type
Lexer::dump_token(BisonParser::token::token_kind_type token_type,
                  const std::string &text) {
    display_text_ = text;
    if (dump) {
        std::string token_string = type_to_string(token_type);
        if (token_string.empty()) {
            yyout << std::format("{}:{} {}", start_line_, start_column_, text)
                  << std::endl;
        } else {
            yyout << std::format("{}:{} {} {}", start_line_, start_column_,
                                 token_string, text)
                  << std::endl;
        }
    }
    return token_type;
}

} // namespace eta
