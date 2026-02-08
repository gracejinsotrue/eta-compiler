#pragma once

#include <string>
#if ! defined(yyFlexLexerOnce)
#define yyFlexLexer yy_eta_FlexLexer
#include <FlexLexer.h>
#undef yyFlexLexer
#endif
#include "location_t.hpp"

namespace eta{
    class EtaLexer : public yy_eta_FlexLexer {
    private:
        std::size_t current_line_ = 1;
        std::size_t current_column_ = 1;

        /**
         * Pointers to the parser's internal variables, yylval and yylloc.
         */
        std::string *yylval_ = nullptr;
        location_t *yylloc_ = nullptr;

    public:
        EtaLexer(std::istream &in, const bool debug) : yy_eta_FlexLexer(&in) 
        { 
            yy_eta_FlexLexer::set_debug(debug); 
        }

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
        int yylex(std::string* const lval, location_t* const lloc);

    private:
        /**
         * Copies the value of yytext to yylval
         * Arguments provided trims yytext.
         * [trimCr] removes trailing \r.
         * 
         * With no arguments, the default is to copy the entire yytext.
         */
        void copy_value(const std::size_t leftTrim = 0,
                        const std::size_t rightTrim = 0,
                        const bool trimCr = false);

        /**
         * Copies the location of the current token to yylloc.
         * Location is defined as (start, end), where
         * start and end are (line, column).
         */
        void copy_location() {
            *yylloc_ = location_t {
                {current_line_, current_column_},
                {current_line_, current_column_ + yyleng - 1}
            }; 
        }
    };


    inline void EtaLexer::copy_value(const std::size_t leftTrim,
                                    const std::size_t rightTrim,
                                    const bool trimCr) 
    {
        std::size_t endPos = yyleng - rightTrim;
        if (trimCr && endPos != 0 && yytext[endPos - 1] == '\r') { --endPos; };
        *yylval_ = std::string(yytext + leftTrim, yytext + endPos);
    }
}