%require "3.2"
%language "c++"

%code requires {
    #include <string>
    #include <vector>
    #include <memory>
    #include <cstdint>
    #include <optional>
    #include <stdexcept>
    #include <iostream>
    #include <variant>
    #include "location_t.hpp"
    #include "ast/ast.hpp"
    #include "exceptions.hpp"

    namespace eta {
        class Lexer;
    }
}

%define api.namespace {eta}
%define api.parser.class {BisonParser}
%define api.value.type variant
%define api.location.type {location_t}

%locations
%define parse.error custom 
%define parse.trace

%header
%verbose

%parse-param {Lexer &lexer}
%parse-param {std::unique_ptr<eta::ast::Program> &ast_root}
%parse-param {std::unique_ptr<eta::ast::Interface> &interface_root}
%parse-param {const bool debug}

%initial-action
{
    #if YYDEBUG != 0
        set_debug_level(debug);
    #endif
};

%code {
    #include "lexer.hpp"
    #include <iostream>

    namespace eta {
        template<typename RHS>
        void calc_location(location_t &current, const RHS &rhs, const std::size_t n);

        // Return the lexeme to display in error messages (e.g. "+" not "PLUS").
        // Uses symbol_name() then maps known token names to lexemes (avoids enum ABI).
        inline std::string token_lexeme_for_error(
            BisonParser::symbol_kind_type kind, const BisonParser* parser) {
            std::string name = parser ? parser->symbol_name(kind) : "?";
            if (name == "PLUS") return "+";
            if (name == "MINUS") return "-";
            if (name == "TIMES") return "*";
            if (name == "HIGH_MULT") return "*>>";
            if (name == "DIV") return "/";
            if (name == "MOD") return "%";
            if (name == "EQ") return "==";
            if (name == "NEQ") return "!=";
            if (name == "LT") return "<";
            if (name == "LEQ") return "<=";
            if (name == "GEQ") return ">=";
            if (name == "GT") return ">";
            if (name == "AND") return "&";
            if (name == "OR") return "|";
            if (name == "NOT") return "!";
            if (name == "GETS") return "=";
            if (name == "LPAREN") return "(";
            if (name == "RPAREN") return ")";
            if (name == "LBRACE") return "{";
            if (name == "RBRACE") return "}";
            if (name == "LBRACKET") return "[";
            if (name == "RBRACKET") return "]";
            if (name == "COMMA") return ",";
            if (name == "COLON") return ":";
            if (name == "SEMICOLON") return ";";
            return name;
        }
    }
    
    #define YYLLOC_DEFAULT(Cur, Rhs, N) calc_location(Cur, Rhs, N)
    #define yylex lexer.yylex
}

/* --- Token Definitions --- */
%token <uint64_t> INTEGER
%token <std::string> IDENTIFIER
%token <uint64_t> CHAR
%token <std::vector<uint64_t>> STRING

/* Start tokens: first token sent to parser to distinguish .eta vs .eti */
%token ETA_START ETI_START

%token INT BOOL TRUE FALSE IF ELSE WHILE RETURN USE LENGTH
%token PLUS MINUS TIMES HIGH_MULT DIV MOD EQ NEQ LT LEQ GEQ GT AND OR NOT GETS
%token LPAREN RPAREN LBRACE RBRACE LBRACKET RBRACKET COMMA COLON SEMICOLON UNDERSCORE

/* --- Non-terminal Typing --- */
// Top Level (start symbol)
%type <std::unique_ptr<ast::Program>> eta_program
%type <std::unique_ptr<ast::Interface>> eti_interface
%type <std::vector<std::unique_ptr<ast::MethodDecl>>> method_decl_list
%type <std::unique_ptr<ast::MethodDecl>> method_interface

%type <std::vector<std::unique_ptr<ast::Use>>> use_list
%type <std::vector<std::unique_ptr<ast::Node>>> definitions
%type <std::unique_ptr<ast::Node>> definition

// Functions
%type <std::unique_ptr<ast::FunctionDef>> function_def
%type <std::unique_ptr<ast::GlobalDecl>> global_decl
%type <std::vector<std::unique_ptr<ast::Decl>>> args arg_list
%type <std::unique_ptr<ast::Decl>> arg
%type <std::vector<std::unique_ptr<ast::Annotation>>> return_types type_list

// Statements
%type <std::unique_ptr<ast::Block>> block
%type <std::vector<std::unique_ptr<ast::Stmt>>> stmts stmt_sequence
%type <std::unique_ptr<ast::Stmt>> stmt if_stmt while_stmt return_stmt assignment_or_decl

// for assignemnt and delcaration
%type <std::unique_ptr<ast::Expr>> opt_global_init global_literal
%type <std::vector<std::unique_ptr<ast::Expr>>> expr_list expr_args array_elements

// for mixed Lists of ast::Decl and ast::Lval
%type <std::vector<std::unique_ptr<ast::Node>>> assign_lhs_list
%type <std::unique_ptr<ast::Node>> assign_lhs_el
%type <std::unique_ptr<ast::Decl>> decl_el unsized_decl_el
%type <std::unique_ptr<ast::Lval>> lvalue

// Expressions
%type <std::unique_ptr<ast::Expr>> expr literal
%type <std::unique_ptr<ast::FunctionCall>> function_call

// Types (right-recursive array_dims so int[3][4] -> ([] ([] int 4) 3))
%type <std::unique_ptr<ast::Annotation>> type unsized_type array_dims_int array_dims_bool unsized_int_array unsized_bool_array


/* --- Precedence & Associativity --- */
%left OR
%left AND
%left EQ NEQ
%left LT LEQ GEQ GT
%left PLUS MINUS
%left TIMES HIGH_MULT DIV MOD
%precedence NOT UMINUS
%left LPAREN LBRACKET
%nonassoc "lower_than_else"
%nonassoc ELSE

%expect 0

%%

/* ==========================================================================
   0. START SYMBOL (ETA vs ETI)
   ========================================================================== */

input : ETA_START eta_program {
        ast_root = std::move($2);
        interface_root = nullptr;
    }
    | ETI_START eti_interface {
        ast_root = nullptr;
        interface_root = std::move($2);
    }
    ;

/* ==========================================================================
   0b. ETI INTERFACE (interface files)
   ========================================================================== */

eti_interface : method_decl_list {
        $$ = std::make_unique<ast::Interface>(std::move($1));
        $$->loc = @$;
    }
    ;

method_decl_list : method_interface {
        $$ = std::vector<std::unique_ptr<ast::MethodDecl>>();
        $$.push_back(std::move($1));
    }
    | method_decl_list method_interface {
        $$ = std::move($1);
        $$.push_back(std::move($2));
    }
    ;

method_interface : IDENTIFIER LPAREN args RPAREN return_types opt_semicolon {
        auto id = std::make_unique<ast::Id>($1); id->loc = @1;
        $$ = std::make_unique<ast::MethodDecl>(std::move(id), std::move($3), std::move($5));
        $$->loc = @$;
    }
    ;

/* ==========================================================================
   1. TOP-LEVEL STRUCTURE (ETA program)
   ========================================================================== */

eta_program : use_list definitions {
        std::vector<std::unique_ptr<ast::Node>> decls;
        for (auto& decl : $2) {
            decls.push_back(std::move(decl));
        }
        $$ = std::make_unique<ast::Program>(std::move($1), std::move(decls));
        $$->loc = @$;
    }
    ;

use_list : /* empty */ { $$ = std::vector<std::unique_ptr<ast::Use>>(); }
    | use_list USE IDENTIFIER opt_semicolon { 
        $$ = std::move($1);
        auto id = std::make_unique<ast::Id>($3); id->loc = @3;
        auto use = std::make_unique<ast::Use>(std::move(id)); use->loc = @2;
        $$.push_back(std::move(use));
    }
    ;

definitions : definition { 
        $$ = std::vector<std::unique_ptr<ast::Node>>();
        $$.push_back(std::move($1));
    }
    | definitions definition { 
        $$ = std::move($1);
        $$.push_back(std::move($2));
    }
    ;

definition : function_def { 
        $$ = std::move($1); 
    }
    | global_decl { 
        $$ = std::move($1); 
    }
    ;

/* ==========================================================================
   2. FUNCTION DEFINITIONS
   ========================================================================== */

function_def : IDENTIFIER LPAREN args RPAREN return_types block {
        auto id = std::make_unique<ast::Id>($1); id->loc = @1;
        $$ = std::make_unique<ast::FunctionDef>(
            std::move(id), 
            std::move($3), 
            std::move($5), 
            std::move($6)
        );
        $$->loc = @$;
    }
    ;

args : /* empty */ { $$ = std::vector<std::unique_ptr<ast::Decl>>(); }
     | arg_list    { $$ = std::move($1); }
     ;

arg_list : arg { 
        $$ = std::vector<std::unique_ptr<ast::Decl>>();
        $$.push_back(std::move($1));
    }
    | arg_list COMMA arg { 
        $$ = std::move($1);
        $$.push_back(std::move($3));
    }
    ;

arg : IDENTIFIER COLON unsized_type {
        auto id = std::make_unique<ast::Id>($1); id->loc = @1;
        $$ = std::make_unique<ast::Decl>(std::move(id), std::move($3));
        $$->loc = @$;
    }
    ;

return_types : /* empty */ { $$ = std::vector<std::unique_ptr<ast::Annotation>>(); }
    | COLON type_list      { $$ = std::move($2); }
    ;

type_list : unsized_type { 
        $$ = std::vector<std::unique_ptr<ast::Annotation>>();
        $$.push_back(std::move($1));
    }
    | type_list COMMA unsized_type { 
        $$ = std::move($1);
        $$.push_back(std::move($3));
    }
    ;

/* ==========================================================================
   3. GLOBAL DECLARATIONS
   ========================================================================== */

global_decl : IDENTIFIER COLON unsized_type opt_global_init opt_semicolon {
        std::optional<std::unique_ptr<ast::Expr>> init = std::nullopt;
        if ($4) init = std::move($4);
        auto id = std::make_unique<ast::Id>($1); id->loc = @1;
        $$ = std::make_unique<ast::GlobalDecl>(std::move(id), std::move($3), std::move(init));
        $$->loc = @$;
    }
    ;

opt_global_init : /* empty */  { $$ = nullptr; }
    | GETS global_literal      { $$ = std::move($2); }
    ;

global_literal : INTEGER { $$ = std::make_unique<ast::Num>($1); $$->loc = @$; }
    | TRUE    { $$ = std::make_unique<ast::Bool>(true); $$->loc = @$; }
    | FALSE   { $$ = std::make_unique<ast::Bool>(false); $$->loc = @$; }
    | CHAR    { $$ = std::make_unique<ast::Char>($1); $$->loc = @$; }
    | MINUS INTEGER %prec UMINUS {
        auto n = std::make_unique<ast::Num>($2); n->loc = @2;
        $$ = std::make_unique<ast::UnaryExpr>(ast::UnOp::UMINUS, std::move(n));
        $$->loc = @$;
    }
    ;

/* ==========================================================================
   4. STATEMENTS AND BLOCKS
   ========================================================================== */

block : LBRACE stmts RBRACE {
        $$ = std::make_unique<ast::Block>(std::move($2));
        $$->loc = @$;
    }
    ;

stmts : /* empty */       { $$ = std::vector<std::unique_ptr<ast::Stmt>>(); }
    | stmt_sequence       { $$ = std::move($1); }
    | stmt_sequence return_stmt { 
        $$ = std::move($1);
        $$.push_back(std::move($2));
    }
    | return_stmt { 
        $$ = std::vector<std::unique_ptr<ast::Stmt>>();
        $$.push_back(std::move($1));
    }
    ;

stmt_sequence : stmt { 
        $$ = std::vector<std::unique_ptr<ast::Stmt>>();
        $$.push_back(std::move($1));
    }
    | stmt_sequence stmt { 
        $$ = std::move($1);
        $$.push_back(std::move($2));
    }
    ;

stmt : assignment_or_decl   { $$ = std::move($1); }
    | if_stmt               { $$ = std::move($1); }
    | while_stmt            { $$ = std::move($1); }
    | function_call opt_semicolon {
        $$ = std::make_unique<ast::CallStmt>(std::move($1));
        $$->loc = @$;
    }
    | block { $$ = std::move($1); }
    ;

/* --- Control Flow --- */

if_stmt : IF expr stmt %prec "lower_than_else" {
        $$ = std::make_unique<ast::If>(std::move($2), std::move($3), std::nullopt);
        $$->loc = @$;
    }
    | IF expr stmt ELSE stmt {
        std::optional<std::unique_ptr<ast::Stmt>> else_branch = std::move($5);
        $$ = std::make_unique<ast::If>(std::move($2), std::move($3), std::move(else_branch));
        $$->loc = @$;
    }
    ;

while_stmt : WHILE expr stmt {
        $$ = std::make_unique<ast::While>(std::move($2), std::move($3));
        $$->loc = @$;
    }
    ;

return_stmt : RETURN expr_list opt_semicolon {
        $$ = std::make_unique<ast::Return>(std::move($2));
        $$->loc = @$;
    }
    | RETURN opt_semicolon {
        $$ = std::make_unique<ast::Return>(std::vector<std::unique_ptr<ast::Expr>>());
        $$->loc = @$;
    }
    ;

/* ==========================================================================
   5. UNIFIED ASSIGNMENTS & DECLARATIONS
   ========================================================================== */

assignment_or_decl : assign_lhs_list GETS expr_list opt_semicolon {
        $$ = std::make_unique<ast::Assignment>(std::move($1), std::move($3));
        $$->loc = @$;
    }
    | decl_el opt_semicolon {
        $$ = std::move($1);
    }
    ;

assign_lhs_list : assign_lhs_el {
        $$ = std::vector<std::unique_ptr<ast::Node>>();
        $$.push_back(std::move($1));
    }
    | assign_lhs_list COMMA assign_lhs_el {
        $$ = std::move($1);
        $$.push_back(std::move($3));
    }
    ;

assign_lhs_el : lvalue {
        // Implicitly upcast ast::Lval -> ast::Node
        $$ = std::move($1);
    }
    | unsized_decl_el {
        // Implicitly upcast ast::Decl -> ast::Node
        $$ = std::move($1);
    }
    ;

decl_el : IDENTIFIER COLON type {
        auto id = std::make_unique<ast::Id>($1); id->loc = @1;
        $$ = std::make_unique<ast::Decl>(std::move(id), std::move($3));
        $$->loc = @$;
    }
    ;

unsized_decl_el : IDENTIFIER COLON unsized_type {
        auto id = std::make_unique<ast::Id>($1); id->loc = @1;
        $$ = std::make_unique<ast::Decl>(std::move(id), std::move($3));
        $$->loc = @$;
    }
    ;

lvalue : IDENTIFIER {
        auto id = std::make_unique<ast::Id>($1); id->loc = @1;
        $$ = std::make_unique<ast::IdLval>(std::move(id));
        $$->loc = @$;
    }
    | lvalue LBRACKET expr RBRACKET {
        $$ = std::make_unique<ast::SubscriptLval>(std::move($1), std::move($3), std::nullopt);
        $$->loc = @$;
    }
    | function_call LBRACKET expr RBRACKET {
        $$ = std::make_unique<ast::SubscriptLval>(std::move($1), std::move($3), std::nullopt);
        $$->loc = @$;
    }
    | UNDERSCORE {
        auto id = std::make_unique<ast::Id>("_"); id->loc = @1;
        $$ = std::make_unique<ast::IdLval>(std::move(id));
        $$->loc = @$;
    }
    ;

/* ==========================================================================
   6. EXPRESSIONS
   ========================================================================== */

expr : literal { $$ = std::move($1); }
    | IDENTIFIER { 
        $$ = std::make_unique<ast::Id>($1); $$->loc = @$;
    }
    | function_call { 
        $$ = std::move($1);
    }
    | expr LBRACKET expr RBRACKET {
        $$ = std::make_unique<ast::SubscriptExpr>(std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr PLUS expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::PLUS, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr MINUS expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::MINUS, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr TIMES expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::TIMES, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr HIGH_MULT expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::HIGH_MULT, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr DIV expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::DIV, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr MOD expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::MOD, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr EQ expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::EQ, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr NEQ expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::NEQ, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr LT expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::LT, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr LEQ expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::LEQ, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr GEQ expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::GEQ, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr GT expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::GT, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr AND expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::AND, std::move($1), std::move($3)); $$->loc = @$;
    }
    | expr OR expr {
        $$ = std::make_unique<ast::BinaryExpr>(ast::BinOp::OR, std::move($1), std::move($3)); $$->loc = @$;
    }
    | MINUS expr %prec UMINUS {
        $$ = std::make_unique<ast::UnaryExpr>(ast::UnOp::UMINUS, std::move($2)); $$->loc = @$;
    }
    | NOT expr {
        $$ = std::make_unique<ast::UnaryExpr>(ast::UnOp::NOT, std::move($2)); $$->loc = @$;
    }
    | LENGTH LPAREN expr RPAREN {
        $$ = std::make_unique<ast::UnaryExpr>(ast::UnOp::LENGTH, std::move($3)); $$->loc = @$;
    }
    | LBRACE array_elements RBRACE {
        $$ = std::make_unique<ast::Array>(std::move($2)); $$->loc = @$;
    }
    | LPAREN expr RPAREN { 
        $$ = std::move($2); 
    }
    ;

function_call : IDENTIFIER LPAREN expr_args RPAREN {
        auto id = std::make_unique<ast::Id>($1); id->loc = @1;
        $$ = std::make_unique<ast::FunctionCall>(std::move(id), std::move($3));
        $$->loc = @$;
    }
    ;

expr_list : expr { 
        $$ = std::vector<std::unique_ptr<ast::Expr>>();
        $$.push_back(std::move($1));
    }
    | expr_list COMMA expr { 
        $$ = std::move($1);
        $$.push_back(std::move($3));
    }
    ;

expr_args : /* empty */ { $$ = std::vector<std::unique_ptr<ast::Expr>>(); }
    | expr_list         { $$ = std::move($1); }
    ;

array_elements : /* empty */ { $$ = std::vector<std::unique_ptr<ast::Expr>>(); }
    | expr_list opt_comma    { $$ = std::move($1); }
    ;

/* ==========================================================================
   7. TYPES AND LITERALS
   ========================================================================== */

type : INT array_dims_int { $$ = std::move($2); }
    | BOOL array_dims_bool { $$ = std::move($2); }
    ;

unsized_type : INT unsized_int_array { $$ = std::move($2); }
    | BOOL unsized_bool_array { $$ = std::move($2); }
    ;

array_dims_int : LBRACKET RBRACKET unsized_int_array {
        $$ = std::make_unique<ast::ArrayAnnotation>(std::move($3), std::nullopt);
    }
    | LBRACKET expr RBRACKET array_dims_int {
        $$ = std::make_unique<ast::ArrayAnnotation>(std::move($4), std::move($2));
    }
    | /* empty */ { $$ = std::make_unique<ast::IntAnnotation>(); }
    ;

array_dims_bool : LBRACKET RBRACKET unsized_bool_array {
        $$ = std::make_unique<ast::ArrayAnnotation>(std::move($3), std::nullopt);
    }
    | LBRACKET expr RBRACKET array_dims_bool {
        $$ = std::make_unique<ast::ArrayAnnotation>(std::move($4), std::move($2));
    }
    | /* empty */ { $$ = std::make_unique<ast::BoolAnnotation>(); }
    ;

unsized_int_array : LBRACKET RBRACKET unsized_int_array {
        $$ = std::make_unique<ast::ArrayAnnotation>(std::move($3), std::nullopt);
    }
    | /* empty */ { $$ = std::make_unique<ast::IntAnnotation>(); }
    ;

unsized_bool_array : LBRACKET RBRACKET unsized_bool_array {
        $$ = std::make_unique<ast::ArrayAnnotation>(std::move($3), std::nullopt);
    }
    | /* empty */ { $$ = std::make_unique<ast::BoolAnnotation>(); }
    ;


literal : INTEGER { $$ = std::make_unique<ast::Num>($1); $$->loc = @$; }
    | TRUE    { $$ = std::make_unique<ast::Bool>(true); $$->loc = @$; }
    | FALSE   { $$ = std::make_unique<ast::Bool>(false); $$->loc = @$; }
    | CHAR    { $$ = std::make_unique<ast::Char>($1); $$->loc = @$; }
    | STRING  { $$ = std::make_unique<ast::Str>($1); $$->loc = @$; }
    ;

opt_semicolon : /* empty */ {}
    | SEMICOLON {} 
    ;
opt_comma : /* empty */ {}
    | COMMA {} 
    ;

%%

namespace eta {
    template<typename RHS>
    inline void calc_location(location_t &current, const RHS &rhs, const std::size_t n) {
        if (n == 0) {
            current.start = current.end;
            current.file_id = YYRHSLOC(rhs, 0).file_id;
            return;
        }
        const auto &firstLoc = YYRHSLOC(rhs, 1);
        const auto &lastLoc  = YYRHSLOC(rhs, n);
        current.start = firstLoc.start;
        current.end = lastLoc.end;
        current.file_id = firstLoc.file_id;
    }
    
    /* Reports any error. */
    
    void BisonParser::error(const location_t &location, const std::string &message) {
        std::ostringstream oss;
        oss << "Parser threw an unknown error. Location: " << location.to_string() 
            << " Message: " << message << std::endl;
        throw std::runtime_error(oss.str());
    }
    

    void eta::BisonParser::report_syntax_error(const context& yyctx)  const{
        const auto loc = yyctx.location();
        auto kind = yyctx.token();

        throw SyntaxError(loc, "Unexpected token " + token_lexeme_for_error(kind, this));
    }
}
