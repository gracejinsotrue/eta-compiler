%require "3.2"
%language "c++"

%code requires {
    #include <string>
    #include "location_t.hpp"
    #include <cstdint>
    #include <memory>
    #include "ast.hpp"

    namespace eta {
        class Lexer;
    }

    struct Expr { int dummy; };
    /* Placeholder for AST nodes other than Expr (e.g. stmt, block, function_def) */
    struct Node { int dummy; };
}

%define api.namespace {eta} /* Instructs bison to put all the code into eta namespace instead of foo. */
%define api.parser.class {BisonParser} /* Name of the parser class */
%define api.value.type variant
%define api.location.type {location_t} /* Instructs bison to use our custom defined location type, defined in location_t.hpp*/

%locations  /* Instructs bison to generate the code required to handle locations.*/
%define parse.error detailed
%define parse.trace

%header
%verbose

%parse-param {Lexer &lexer}
%parse-param {const bool debug}

%initial-action
{
    #if YYDEBUG != 0
        set_debug_level(debug);
    #endif
};

%code {
    #include "lexer.hpp"

    namespace eta {
        template<typename RHS>
        void calc_location(location_t &current, const RHS &rhs, const std::size_t n);
    }
    
    #define YYLLOC_DEFAULT(Cur, Rhs, N) calc_location(Cur, Rhs, N)
    #define yylex lexer.yylex
}

/* Token definitions (with value types for literals/identifiers) */
%token <uint64_t> INTEGER
%token <std::string> IDENTIFIER STRING CHAR

%token INT BOOL TRUE FALSE IF ELSE WHILE RETURN USE LENGTH
%token PLUS MINUS TIMES HIGH_MULT DIV MOD EQ NEQ LT LEQ GEQ GT AND OR NOT GETS
%token LPAREN RPAREN LBRACE RBRACE LBRACKET RBRACKET COMMA COLON SEMICOLON UNDERSCORE

/* Non-terminals */
%type <std::unique_ptr<Expr>> expr
%type <std::unique_ptr<ProgramNode>> eta_program
%type <Node*> use_list definitions definition function_def global_decl
%type <Node*> block stmts stmt_sequence stmt assignment_or_decl if_stmt while_stmt procedure_call return_stmt
%type <Node*> lvalue_list lvalue
%type <Node*> args arg_list arg return_types type_list type
%type <Node*> opt_global_init opt_expr_init opt_semicolon opt_comma
%type <Node*> expr_list expr_args array_elements literal

/* Precedence and associativity */
%left OR
%left AND
%left EQ NEQ
%left LT LEQ GEQ GT
%left PLUS MINUS
%left TIMES HIGH_MULT DIV MOD
%precedence NOT UMINUS
%left LPAREN LBRACKET

/* To resolve the dangling else problem */
%nonassoc "lower_than_else"
%nonassoc ELSE

%expect 0

%%

/* 1. Top-Level Structure */
eta_program : use_list definitions {
            $$ = std::make_unique<ProgramNode>(
                     std::vector<std::unique_ptr<UseNode>>(),
                     std::vector<std::unique_ptr<FunctionDefNode>>()
                 );
            }
        ;

use_list : /* empty */ { $$ = nullptr; }
         | use_list USE IDENTIFIER opt_semicolon
         ;

definitions : definition { $$ = $1; }
            | definitions definition { $$ = nullptr; }
            ;

definition : function_def { $$ = $1; }
           | global_decl { $$ = nullptr; }
           ;

/* 2. Function Definitions */
function_def : IDENTIFIER LPAREN args RPAREN return_types block { $$ = nullptr; }
             ;

args : /* empty */ { $$ = nullptr; }
     | arg_list { $$ = $1; }
     ;

arg_list : arg { $$ = $1; }
         | arg_list COMMA arg { $$ = nullptr; }
         ;

arg : IDENTIFIER COLON type { $$ = nullptr; }
    ;

return_types : /* empty */ { $$ = nullptr; }
             | COLON type_list { $$ = $2; }
             ;

type_list : type { $$ = $1; }
          | type_list COMMA type { $$ = nullptr; }
          ;

/* 3. Global Variables */
global_decl : IDENTIFIER COLON type opt_global_init opt_semicolon { $$ = nullptr; }
            ;

opt_global_init : /* empty */ { $$ = nullptr; }
                | GETS literal { $$ = nullptr; }
                ;

/* 4. Statements and Blocks */
block : LBRACE stmts RBRACE { $$ = nullptr; }
      ;

stmts : /* empty */ { $$ = nullptr; }
      | stmt_sequence { $$ = $1; }
      | stmt_sequence return_stmt { $$ = nullptr; }
      | return_stmt { $$ = $1; }
      ;

stmt_sequence : stmt { $$ = $1; }
              | stmt_sequence stmt { $$ = nullptr; }
              ;

stmt : assignment_or_decl { $$ = $1; }
     | if_stmt           { $$ = $1; }
     | while_stmt        { $$ = $1; }
     | procedure_call    { $$ = $1; }
     | block             { $$ = $1; }
     ;

/* Assignment: Unified to handle IDs or Indexed Arrays */
assignment_or_decl : lvalue_list COLON type opt_expr_init opt_semicolon { $$ = nullptr; }
                   | lvalue_list GETS expr_list opt_semicolon            { $$ = nullptr; }
                   ;

lvalue_list : lvalue                      { $$ = nullptr; }
            | lvalue_list COMMA lvalue    { $$ = nullptr; }
            ;

lvalue : IDENTIFIER            { $$ = nullptr; }
       | lvalue LBRACKET expr RBRACKET { $$ = nullptr; }
       | UNDERSCORE    { $$ = nullptr; }
       ;

if_stmt : IF expr stmt %prec "lower_than_else" { $$ = nullptr; }
        | IF expr stmt ELSE stmt { $$ = nullptr; }
        ;

while_stmt : WHILE expr stmt { $$ = nullptr; }
           ;

procedure_call : IDENTIFIER LPAREN expr_args RPAREN opt_semicolon { $$ = nullptr; }
               ;

return_stmt : RETURN expr_list opt_semicolon { $$ = nullptr; }
            | RETURN opt_semicolon { $$ = nullptr; }
            ;

/* 5. Expressions */
expr : literal { $$ = nullptr; }
     | IDENTIFIER      { $$ = nullptr; }
     | expr LBRACKET expr RBRACKET  { $$ = nullptr; }
     | expr PLUS expr  { $$ = nullptr; }
     | expr MINUS expr { $$ = nullptr; }
     | expr TIMES expr { $$ = nullptr; }
     | expr HIGH_MULT expr { $$ = nullptr; }
     | expr DIV expr   { $$ = nullptr; }
     | expr MOD expr   { $$ = nullptr; }
     | expr EQ expr { $$ = nullptr; }
     | expr NEQ expr   { $$ = nullptr; }
     | expr LT expr    { $$ = nullptr; }
     | expr LEQ expr   { $$ = nullptr; }
     | expr GEQ expr   { $$ = nullptr; }
     | expr GT expr    { $$ = nullptr; }
     | expr AND expr   { $$ = nullptr; }
     | expr OR expr    { $$ = nullptr; }
     | MINUS expr %prec UMINUS { $$ = nullptr; }
     | NOT expr { $$ = nullptr; }
     | LENGTH LPAREN expr RPAREN { $$ = nullptr; }
     | IDENTIFIER LPAREN expr_args RPAREN { $$ = nullptr; }
     | LBRACE array_elements RBRACE { $$ = nullptr; }
     | LPAREN expr RPAREN { $$ = std::move($2); }
     ;

expr_list : expr { $$ = nullptr; }
          | expr_list COMMA expr { $$ = nullptr; }
          ;

expr_args : /* empty */ { $$ = nullptr; }
          | expr_list { $$ = $1; }
          ;

array_elements : /* empty */ { $$ = nullptr; }
               | expr_list opt_comma { $$ = $1; }
               ;

/* 6. Types and Literals */
type : INT { $$ = nullptr; }
     | BOOL { $$ = nullptr; }
     | type LBRACKET RBRACKET { $$ = $1; }
     | type LBRACKET expr RBRACKET { $$ = $1; }
     ;

literal : INTEGER { $$ = nullptr; }
        | TRUE { $$ = nullptr; }
        | FALSE { $$ = nullptr; }
        | CHAR { $$ = nullptr; }
        | STRING { $$ = nullptr; }
        ;

opt_expr_init : /* empty */ { $$ = nullptr; }
              | GETS expr { $$ = nullptr; }
              ;

opt_semicolon : /* empty */ { $$ = nullptr; } 
    | SEMICOLON { $$ = nullptr; } ;
opt_comma : /* empty */ { $$ = nullptr; } 
    | COMMA { $$ = nullptr; } ;

%%

namespace eta
{
    template<typename RHS>
    inline void calc_location(location_t &current, const RHS &rhs, const std::size_t n)
    {
        if (n == 0) {
            current.start = current.end;
            return;
        }

        const auto &firstLoc = YYRHSLOC(rhs, 1);
        const auto &lastLoc  = YYRHSLOC(rhs, n);

        current.start.line   = firstLoc.start.line;
        current.start.column = firstLoc.start.column;
        current.end.line     = lastLoc.end.line;
        current.end.column   = lastLoc.end.column;
    }
    
    void BisonParser::error(const location_t &location, const std::string &message)
    {
        std::cerr << "Error at [" 
                << location.start.line << "," << location.start.column << "]-[" 
                << location.end.line << "," << location.end.column << "]: " 
                << message << "\n";
    }
}
