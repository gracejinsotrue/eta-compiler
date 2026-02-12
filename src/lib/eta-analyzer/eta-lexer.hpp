#pragma once

#include "eta-parser.tab.hpp"
#include <cstring>
#include <memory>
#include <string>
#include <iostream>
#include <format>
#if !defined(yyFlexLexerOnce)
#define yyFlexLexer yy_eta_FlexLexer
#include <FlexLexer.h>
#undef yyFlexLexer
#endif
#include "location_t.hpp"

namespace eta {
constexpr const std::string type_to_string(EtaBisonParser::token::token_kind_type type) {
    using Token = EtaBisonParser::token;
    switch(type){
        case Token::IDENTIFIER: return "id";
        case Token::STRING: return "string";
        case Token::CHAR: return "character";
        case Token::INTEGER: return "integer";
        default: return "";
    }
}

class EtaLexer : public yy_eta_FlexLexer {
  private:
    int current_line_ = 1;
    int current_column_ = 1;
    int start_line_ = 1;
    int start_column_ = 1;
    int end_line_ = 1;
    int end_column_ = 1;
    bool dump = false;

    std::string display_text_; //used for test cases

    /**
     * Pointers to the parser's internal variables, yylval and yylloc.
     */
    EtaBisonParser::semantic_type *yylval_ = nullptr;
    location_t *yylloc_ = nullptr;

  public:
    EtaLexer(std::istream &in, std::ostream& out, const bool dump, const bool debug) : yy_eta_FlexLexer(&in, &out), dump(dump) {
        yy_eta_FlexLexer::set_debug(debug);
    }

    using yy_eta_FlexLexer::yylex;
    /**
     * Returns the token type, represented as an int.
     * Modifies yylval_ and yylloc_ via side effect of
     * copy_value() and copy_location().
     *
     * See the lexer specification (lexer.ll) to see exactly
     * where and what modifications occur.
     *
     * Importantly, [lval] and [lloc] are filled by the parser,
     * and the first thing yylex does is to set its members
     * yylval_ and yylloc_ to [lval] and [lloc]. In other words,
     * yylval_ and yylloc_ are pointers to the parser's internal variable.
     */
    int yylex(EtaBisonParser::semantic_type *const lval,
              location_t *const lloc);


    std::string get_display_text(){ return display_text_; }

  private:
    
    /* Writes the token into the output stream of this lexer. 
    * Returns the token.
    */
    EtaBisonParser::token::token_kind_type dump_token( EtaBisonParser::token::token_kind_type token_type, const std::string& text);

    /**
     * Copies the value of yytext to yylval
     * Arguments provided trims yytext.
     * [trimCr] removes trailing \r.
     *
     * With no arguments, the default is to copy the entire yytext.
     */
    void copy_value(const std::size_t leftTrim = 0,
                    const std::size_t rightTrim = 0, const bool trimCr = false);

    /**
     * Copies the location of the current token to yylloc.
     * Location is defined as (start, end), where
     * start and end are (line, column).
     * 
     * Modifies current_line_ and current_column_.
     */
    void copy_location() {
        location_t loc;

        loc.start.line = start_line_;
        loc.start.column = start_column_;
        loc.end.line = end_line_;
        loc.end.column = end_column_;

        *yylloc_ = loc;
    }

};

inline void EtaLexer::copy_value(const std::size_t leftTrim,
                                 const std::size_t rightTrim,
                                 const bool trimCr) {
    std::size_t endPos = yyleng - rightTrim;
    if (trimCr && endPos != 0 && yytext[endPos - 1] == '\r') {
        --endPos;
    };
    yylval_->emplace<std::string>(yytext + leftTrim, yytext + endPos);
    // *yylval_ = std::string(yytext + leftTrim, yytext + endPos);
}

inline EtaBisonParser::token::token_kind_type EtaLexer::dump_token( EtaBisonParser::token::token_kind_type token_type, const std::string& text){
    display_text_ = text;
    if(dump){
        yyout << std::format("{}:{} {} {}", start_line_, start_column_, type_to_string(token_type), text) << std::endl;
    }
    return token_type;
}

} // namespace eta
