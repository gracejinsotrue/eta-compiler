#pragma once

#include <string>
#if ! defined(yyFlexLexerOnce)
#define yyFlexLexer yy_analysis_FlexLexer
#include <FlexLexer.h>
#undef yyFlexLexer
#endif
#include "location_t.hpp"

namespace eta{
    class MyLexer : public yy_analysis_FlexLexer {
    private:
        std::size_t current_line = 1;
        std::size_t current_column = 1;
        std::string *yylval = nullptr;
        location_t *yylloc = nullptr;

    public:
        MyLexer(std::istream &in, const bool debug) : yy_analysis_FlexLexer(&in) 
        { 
            yy_analysis_FlexLexer::set_debug(debug); 
        }

        /**
         * Returns the token type, represented as an int.
         * Modifies yylval and yylloc via side effect of 
         * copy_value() and copy_location().
         * 
         * See the lexer specification (lexer.ll) to see exactly
         * where and what modifications occur.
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
            *yylloc = location_t {
                {current_line, current_column},
                {current_line, current_column + yyleng - 1}
            }; 
        }
    };


    inline void MyLexer::copy_value(const std::size_t leftTrim,
                                    const std::size_t rightTrim,
                                    const bool trimCr) 
    {
        std::size_t endPos = yyleng - rightTrim;
        if (trimCr && endPos != 0 && yytext[endPos - 1] == '\r') { --endPos; };
        *yylval = std::string(yytext + leftTrim, yytext + endPos);
    }
}