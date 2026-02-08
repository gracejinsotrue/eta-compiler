#pragma once

#include <fstream>
#include <string>
#if ! defined(yyFlexLexerOnce)
#define yyFlexLexer yy_eta_FlexLexer
#include <FlexLexer.h>
#undef yyFlexLexer
#endif
#include "location_t.hpp"
#include "eta-parser.tab.hpp"

namespace eta{
    class EtaLexer : public yy_eta_FlexLexer {
    private:
        std::size_t current_line_ = 1;
        std::size_t current_column_ = 1;

        /**
         * Pointers to the parser's internal variables, yylval and yylloc.
         */
        EtaBisonParser::semantic_type *yylval_ = nullptr;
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


        /**
         * Writes a diagnostic file (tokens) from input eta source code.
         * Returns true if successful, false otherwise.
         * This method does not close the streams.
         */
        bool generate_diagnostic(std::ifstream& ifs, std::ofstream& os);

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

        
        std::string to_string(EtaBisonParser::semantic_type value);
    };

    /**
     * Writes lexed tokens to [ifs] given an eta source code [os].
     * Returns false if streams are not open.
     * Returns true if file is written successfully.
     */
    bool EtaLexer::generate_diagnostic(std::ifstream& ifs, std::ofstream& os){
        if(!ifs.is_open()){
            std::cerr << "Failed generating lexer diagnostic: input file stream is not open" << std::endl;
            return false;
        }

        if (!os.is_open()) {
            std::cerr << "Failed generating lexer diagnostic: output file stream is not open" << std::endl;
            return false;
        }
    
        EtaBisonParser::semantic_type token_value;
        eta::location_t token_location;
        int token_type;
        while((token_type = yylex(&token_value, &token_location)) != 0){
            os << to_string(token_value) << std::endl;
        }
        
        return true;
    }


    inline void EtaLexer::copy_value(const std::size_t leftTrim,
                                    const std::size_t rightTrim,
                                    const bool trimCr) 
    {
        std::size_t endPos = yyleng - rightTrim;
        if (trimCr && endPos != 0 && yytext[endPos - 1] == '\r') { --endPos; };
        *yylval_ = std::string(yytext + leftTrim, yytext + endPos);
    }
}