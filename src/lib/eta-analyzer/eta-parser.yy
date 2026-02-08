%require "3.2"
%language "c++"

%code requires {
    #include <string>
    #include "location_t.hpp"
    #include <cstdint>
    #include <memory>
    #include "ast.hpp"

    namespace eta {
        class EtaLexer;
    }
}

%define api.namespace {eta} /* Instructs bison to put all the code into eta namespace instead of foo. */
%define api.parser.class {EtaBisonParser} /* Name of the parser class */
%define api.value.type variant
%define api.location.type {location_t} /* Instructs bison to use our custom defined location type, defined in location_t.hpp*/

%locations  /* Instructs bison to generate the code required to handle locations.*/
%define parse.error detailed
%define parse.trace

%header
%verbose

%parse-param {EtaLexer &lexer}
%parse-param {const bool debug}

%initial-action
{
    #if YYDEBUG != 0
        set_debug_level(debug);
    #endif
};

%code {
    #include "eta-lexer.hpp"

    namespace eta {
        template<typename RHS>
        void calc_location(location_t &current, const RHS &rhs, const std::size_t n);
    }
    
    #define YYLLOC_DEFAULT(Cur, Rhs, N) calc_location(Cur, Rhs, N)
    #define yylex lexer.yylex
}

/*
TODO: Define all token types below
*/
%token <uint64_t> INTEGER
%token <std::string> IDENTIFIER STRING CHAR

%token INT BOOL TRUE FALSE IF ELSE WHILE RETURN USE LENGTH
%token PLUS MINUS TIMES HIGH_MULT DIV MOD EQ NEQ LT LEQ GEQ GT AND OR NOT GETS
%token LPAREN RPAREN LBRACE RBRACE LBRACKET RBRACKET COMMA COLON SEMICOLON UNDERSCORE
// %token <int_val> INT_LITERAL
// %token <str_val> ID STRING_LITERAL
// %token <char_val> CHAR_LITERAL
// 
// /* Non-terminals */
// %type <ast_node> expr stmt block function_def definitions definition program
// %type <ast_node> assignment_or_decl if_stmt while_stmt procedure_call return_stmt
// 
// /* Add these to your Non-terminals section */
// %type <ast_node> lvalue_list lvalue 
// 

%type <Expr*> expr

%expect 0

%%

program: expr expr

expr:
   INTEGER {
      std::cout << "integer: " << $1 << std::endl;
      $$ = new IntExpr($1);
   }
   | CHAR {
      std::cout << "char: " << $1 << std::endl;
      $$ = new IdentExpr($1);
   }

%%

namespace eta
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
    
    void EtaBisonParser::error(const location_t &location, const std::string &message)
    {
        std::cerr << "Error at [" 
                << location.start.line << "," << location.start.column << "]-[" 
                << location.end.line << "," << location.end.column << "]: " 
                << message << "\n";
    }
}
