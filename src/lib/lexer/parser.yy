%require "3.2"
%language "c++"

%code requires {
    #include <string>
    #include "location_t.hpp"
    #include "my_lexer.hpp"
}

%define api.namespace {analysis} /* Instructs bison to put all the code into analysis namespace instead of foo. */
%define api.parser.class {MyBisonParser} /* Name of the parser class */
%define api.value.type {std::string}
%define api.location.type {location_t} /* Instructs bison to use our custom defined location type, defined in location_t.hpp*/

%locations  /* Instructs bison to generate the code required to handle locations.*/
%define parse.error detailed
%define parse.trace

%header
%verbose

%parse-param {MyLexer &lexer}
%parse-param {const bool debug}

%initial-action
{
    #if YYDEBUG != 0
        set_debug_level(debug);
    #endif
};

%code {
    namespace analysis {
        template<typename RHS>
        void calc_location(location_t &current, const RHS &rhs, const std::size_t n);
    }
    
    #define YYLLOC_DEFAULT(Cur, Rhs, N) calc_location(Cur, Rhs, N)
    #define yylex lexer.yylex
}

/*
TODO: Define all token types below
*/
%token HELLO
%token WORLD

%expect 0

%%

hello_world: HELLO WORLD '!' { std::cout << "Goodbye " << $WORLD << '!' << std::endl; }

%%

namespace analysis
{
    template<typename RHS>
    inline void calc_location(location_t &current, const RHS &rhs, const std::size_t n)
    {
        const auto &firstLoc = YYRHSLOC(rhs, 1);
        const auto &lastLoc  = YYRHSLOC(rhs, n);

        current.start.line   = firstLoc.start.line;
        current.start.column = firstLoc.start.column;
        current.end.line     = lastLoc.end.line;
        current.end.column   = lastLoc.end.column;
    }
    
    void MyBisonParser::error(const location_t &location, const std::string &message)
    {
        std::cerr << "Error at [" 
                << location.start.line << "," << location.start.column << "]-[" 
                << location.end.line << "," << location.end.column << "]: " 
                << message << "\n";
    }
}
