#pragma once

#include "parser.tab.hpp"
#include <cstring>
#include <string>
#include <iostream>
#if !defined(yyFlexLexerOnce)
#define yyFlexLexer yy_eta_FlexLexer
#include <FlexLexer.h>
#undef yyFlexLexer
#endif
#include "location_t.hpp"

namespace eta {

/** File kind for the start token sent to the parser (.eta vs .eti). */
enum class FileKind { ETA_FILE, ETI_FILE };

constexpr std::string type_to_string(BisonParser::token::token_kind_type type) {
    using Token = BisonParser::token;
    switch (type) {
        case Token::IDENTIFIER: return "id";
        case Token::STRING: return "string";
        case Token::CHAR: return "character";
        case Token::INTEGER: return "integer";
        case Token::ETA_START: return "ETA_START";
        case Token::ETI_START: return "ETI_START";
        default: return "";
    }
}

class Lexer : public yy_eta_FlexLexer {
private:
    int current_line_ = 1;
    int current_column_ = 1;
    int start_line_ = 1;
    int start_column_ = 1;
    int end_line_ = 1;
    int end_column_ = 1;
    bool dump = false;

    /** If true, next yylex() returns ETA_START or ETI_START as the first token. */
    bool first_token_ = true;
    FileKind file_kind_;
    uint16_t file_id_;
    bool is_eta_;

    std::string display_text_; //used for test cases

    /**
     * Pointers to the parser's internal variables, yylval and yylloc.
     */
    BisonParser::semantic_type *yylval_ = nullptr;
    location_t *yylloc_ = nullptr;

public:
    //Note: filename is copied to filename_. don't change it.
    Lexer(uint16_t file_id, std::istream &in, std::ostream &out, const bool dump, const bool is_eta, const bool debug)
        : yy_eta_FlexLexer(&in, &out),
          dump(dump),
          file_kind_((is_eta) ? FileKind::ETA_FILE : FileKind::ETI_FILE),
          file_id_(file_id),
          is_eta_(is_eta)
    {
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
    int yylex(BisonParser::semantic_type *const lval, location_t *const lloc);


    std::string get_display_text() const { return display_text_; }
    void set_display_text(const std::string &s) { display_text_ = s; }
    /** Reset line/column to 1,1 (used after returning start token). */
    void reset_position() {
        current_line_ = current_column_ = 1;
        start_line_ = start_column_ = end_line_ = end_column_ = 1;
    }

private:
    /* Writes the token into the output stream of this lexer.
     * Returns the token.
     */
    BisonParser::token::token_kind_type
    dump_token(BisonParser::token::token_kind_type token_type,
               const std::string &text);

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
    void copy_location();
};


} // namespace eta
