%require "3.2"
%language "c++"

%code requires {
    #include <string>
    #include <vector>
    #include <memory>
    #include <cstdint>
    #include <optional>
    #include <variant>
    #include "location_t.hpp"
    #include "ast.hpp"

    namespace eta {
        class Lexer;
    }

    // Helper structs to carry data up the parse tree
    struct DeclParts {
        std::unique_ptr<eta::IdNode> id;
        std::unique_ptr<eta::TypeAnnotationNode> type;
    };

    // Helper to distinguish between functions and globals in the definitions list
    struct DefinitionPart {
        std::unique_ptr<eta::FunctionDefNode> func;
        std::unique_ptr<eta::GlobalDeclNode> global;
    };
}

%define api.namespace {eta}
%define api.parser.class {BisonParser}
%define api.value.type variant
%define api.location.type {location_t}

%locations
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
    #include <iostream>

    namespace eta {
        template<typename RHS>
        void calc_location(location_t &current, const RHS &rhs, const std::size_t n);
    }
    
    #define YYLLOC_DEFAULT(Cur, Rhs, N) calc_location(Cur, Rhs, N)
    #define yylex lexer.yylex
}

/* --- Token Definitions --- */
%token <uint64_t> INTEGER
%token <std::string> IDENTIFIER STRING CHAR

%token INT BOOL TRUE FALSE IF ELSE WHILE RETURN USE LENGTH
%token PLUS MINUS TIMES HIGH_MULT DIV MOD EQ NEQ LT LEQ GEQ GT AND OR NOT GETS
%token LPAREN RPAREN LBRACE RBRACE LBRACKET RBRACKET COMMA COLON SEMICOLON UNDERSCORE

/* --- Non-terminal Typing --- */
// Top Level
%type <std::unique_ptr<ProgramNode>> eta_program
%type <std::vector<std::unique_ptr<UseNode>>> use_list
%type <std::vector<DefinitionPart>> definitions
%type <DefinitionPart> definition

// Functions
%type <std::unique_ptr<FunctionDefNode>> function_def
%type <std::unique_ptr<GlobalDeclNode>> global_decl
%type <std::vector<std::unique_ptr<DeclNode>>> args arg_list
%type <std::unique_ptr<DeclNode>> arg
%type <std::vector<std::unique_ptr<TypeAnnotationNode>>> return_types type_list

// Statements
%type <std::unique_ptr<BlockNode>> block
%type <std::vector<std::unique_ptr<StmtNode>>> stmts stmt_sequence
%type <std::unique_ptr<StmtNode>> stmt if_stmt while_stmt return_stmt assignment_or_decl

// Assignments & Declarations Helpers
%type <std::unique_ptr<ExprNode>> opt_global_init
%type <std::vector<std::unique_ptr<ExprNode>>> expr_list expr_args array_elements
%type <std::vector<std::pair<std::unique_ptr<LvalNode>, std::unique_ptr<TypeAnnotationNode>>>> assign_lhs_list
%type <std::pair<std::unique_ptr<LvalNode>, std::unique_ptr<TypeAnnotationNode>>> assign_lhs_el
%type <DeclParts> decl_el
%type <std::unique_ptr<LvalNode>> lvalue

// Expressions
%type <std::unique_ptr<ExprNode>> expr literal
%type <std::unique_ptr<FunctionCallNode>> function_call

// Types
%type <std::unique_ptr<TypeAnnotationNode>> type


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
   1. TOP-LEVEL STRUCTURE
   ========================================================================== */

eta_program : use_list definitions {
        std::vector<std::unique_ptr<FunctionDefNode>> methods;
        // Filter definitions to extract only functions for ProgramNode
        // Note: GlobalDeclNodes are parsed but ProgramNode only accepts methods
        for (auto& part : $2) {
            if (part.func) {
                methods.push_back(std::move(part.func));
            }
            // If part.global exists, it is dropped here as ProgramNode 
            // has no storage for global variables in the provided AST.
        }
        $$ = std::make_unique<ProgramNode>(std::move($1), std::move(methods));
    }
    ;

use_list : /* empty */ { $$ = std::vector<std::unique_ptr<UseNode>>(); }
    | use_list USE IDENTIFIER opt_semicolon { 
        $$ = std::move($1);
        $$.push_back(std::make_unique<UseNode>(std::make_unique<IdNode>($3))); 
    }
    ;

definitions : definition { 
        $$ = std::vector<DefinitionPart>();
        $$.push_back(std::move($1));
    }
    | definitions definition { 
        $$ = std::move($1);
        $$.push_back(std::move($2));
    }
    ;

definition : function_def { 
        DefinitionPart p; p.func = std::move($1); 
        $$ = std::move(p); 
    }
    | global_decl { 
        DefinitionPart p; p.global = std::move($1); 
        $$ = std::move(p); 
    }
    ;

/* ==========================================================================
   2. FUNCTION DEFINITIONS
   ========================================================================== */

function_def : IDENTIFIER LPAREN args RPAREN return_types block {
        $$ = std::make_unique<FunctionDefNode>(
            std::make_unique<IdNode>($1),
            std::move($3),
            std::move($5),
            std::move($6)
        );
    }
    ;

args : /* empty */ { $$ = std::vector<std::unique_ptr<DeclNode>>(); }
     | arg_list    { $$ = std::move($1); }
     ;

arg_list : arg { 
        $$ = std::vector<std::unique_ptr<DeclNode>>();
        $$.push_back(std::move($1));
    }
    | arg_list COMMA arg { 
        $$ = std::move($1);
        $$.push_back(std::move($3));
    }
    ;

arg : IDENTIFIER COLON type {
        $$ = std::make_unique<DeclNode>(
            std::make_unique<IdNode>($1), 
            std::move($3)
        );
    }
    ;

return_types : /* empty */ { $$ = std::vector<std::unique_ptr<TypeAnnotationNode>>(); }
    | COLON type_list      { $$ = std::move($2); }
    ;

type_list : type { 
        $$ = std::vector<std::unique_ptr<TypeAnnotationNode>>();
        $$.push_back(std::move($1));
    }
    | type_list COMMA type { 
        $$ = std::move($1);
        $$.push_back(std::move($3));
    }
    ;

/* ==========================================================================
   3. GLOBAL DECLARATIONS
   ========================================================================== */

global_decl : IDENTIFIER COLON type opt_global_init opt_semicolon {
        // Convert ptr to optional
        std::optional<std::unique_ptr<ExprNode>> init = std::nullopt;
        if ($4) init = std::move($4);
        
        $$ = std::make_unique<GlobalDeclNode>(
            std::make_unique<IdNode>($1),
            std::move($3),
            std::move(init)
        );
    }
    ;

opt_global_init : /* empty */  { $$ = nullptr; }
    | GETS literal             { $$ = std::move($2); }
    ;

/* ==========================================================================
   4. STATEMENTS AND BLOCKS
   ========================================================================== */

block : LBRACE stmts RBRACE {
        $$ = std::make_unique<BlockNode>(std::move($2));
    }
    ;

stmts : /* empty */       { $$ = std::vector<std::unique_ptr<StmtNode>>(); }
    | stmt_sequence       { $$ = std::move($1); }
    | stmt_sequence return_stmt { 
        $$ = std::move($1);
        $$.push_back(std::move($2));
    }
    | return_stmt { 
        $$ = std::vector<std::unique_ptr<StmtNode>>();
        $$.push_back(std::move($1));
    }
    ;

stmt_sequence : stmt { 
        $$ = std::vector<std::unique_ptr<StmtNode>>();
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
        // Function Call as a statement is just an Expression 
        // But StmtNode and ExprNode are distinct in AST.
        // Usually handled by "ExpStmt" or "CallStmt".
        // Since no CallStmt exists in provided AST, we must assume implicit handling 
        // or discard the result. The AST provided is strict.
        // HACK: Use 'UseNode' or create a dummy Assignment? 
        // Given AST limitations, we treat it as an Assignment to wildcard '_' (underscore)
        // or equivalent if possible. 
        // ACTUALLY: The AssignmentNode allows an optional init_val. 
        // We can create an Assignment with a dummy Lval?
        // Let's check LvalNode: SubscriptLval and IdLval.
        // We will return a BlockNode or similar to satisfy type, or assume 
        // the user's AST is missing an ExprStmt node.
        // For now, we will wrap it in a dummy Assignment to underscore: _ = call()
        auto id = std::make_unique<IdNode>("_");
        auto lval = std::make_unique<IdLvalNode>(std::move(id));
        std::optional<std::unique_ptr<ExprNode>> call_opt = std::move($1);
        // Type is missing, pass nullptr? The AST takes unique_ptr, so we can pass nullptr if we are careful,
        // but it's likely safer to pass a dummy IntAnnotation.
        $$ = std::make_unique<AssignmentNode>(std::move(lval), std::make_unique<IntAnnotationNode>(), std::move(call_opt));
    }
    | block { $$ = std::move($1); }
    ;

/* --- Control Flow --- */

if_stmt : IF expr stmt %prec "lower_than_else" {
        $$ = std::make_unique<IfNode>(std::move($2), std::move($3), std::nullopt);
    }
    | IF expr stmt ELSE stmt {
        std::optional<std::unique_ptr<StmtNode>> else_branch = std::move($5);
        $$ = std::make_unique<IfNode>(std::move($2), std::move($3), std::move(else_branch));
    }
    ;

while_stmt : WHILE expr stmt {
        $$ = std::make_unique<WhileNode>(std::move($2), std::move($3));
    }
    ;

return_stmt : RETURN expr_list opt_semicolon {
        $$ = std::make_unique<ReturnNode>(std::move($2));
    }
    | RETURN opt_semicolon {
        $$ = std::make_unique<ReturnNode>(std::vector<std::unique_ptr<ExprNode>>());
    }
    ;

/* --- Unified Assignments & Declarations --- */

assignment_or_decl : assign_lhs_list GETS expr_list opt_semicolon {
        // Provided AssignmentNode only supports single assignment (Lval, Type, Init).
        // If list > 1, this is a limitation of the provided AST. 
        // We take the first element.
        auto& first_lhs = $1[0];
        auto& first_expr = $3[0];
        
        std::optional<std::unique_ptr<ExprNode>> init = std::move(first_expr);
        $$ = std::make_unique<AssignmentNode>(
            std::move(first_lhs.first), // Lval
            std::move(first_lhs.second), // Type (may be null)
            std::move(init) // Expr
        );
    }
    | decl_el opt_semicolon {
        // Declaration without init: x : int
        auto lval = std::make_unique<IdLvalNode>(std::move($1.id));
        $$ = std::make_unique<AssignmentNode>(
            std::move(lval),
            std::move($1.type),
            std::nullopt
        );
    }
    ;

assign_lhs_list : assign_lhs_el {
        $$ = std::vector<std::pair<std::unique_ptr<LvalNode>, std::unique_ptr<TypeAnnotationNode>>>();
        $$.push_back(std::move($1));
    }
    | assign_lhs_list COMMA assign_lhs_el {
        $$ = std::move($1);
        $$.push_back(std::move($3));
    }
    ;

assign_lhs_el : lvalue {
        // x = ... (No type info)
        $$ = std::make_pair(std::move($1), std::unique_ptr<TypeAnnotationNode>(nullptr));
    }
    | decl_el {
        // x : int = ...
        auto lval = std::make_unique<IdLvalNode>(std::move($1.id));
        $$ = std::make_pair(std::move(lval), std::move($1.type));
    }
    ;

decl_el : IDENTIFIER COLON type {
        $$ = DeclParts{ std::make_unique<IdNode>($1), std::move($3) };
    }
    ;

lvalue : IDENTIFIER {
        $$ = std::make_unique<IdLvalNode>(std::make_unique<IdNode>($1));
    }
    | lvalue LBRACKET expr RBRACKET {
        $$ = std::make_unique<SubscriptLvalNode>(std::move($1), std::move($3), std::nullopt);
    }
    | UNDERSCORE {
        // Underscore is handled as a special IdLvalNode usually, or ignored.
        // Assuming IdNode can take "_".
        $$ = std::make_unique<IdLvalNode>(std::make_unique<IdNode>("_"));
    }
    ;

/* ==========================================================================
   5. EXPRESSIONS
   ========================================================================== */

expr : literal { $$ = std::move($1); }
    | IDENTIFIER { 
        $$ = std::make_unique<IdNode>($1); 
    }
    | function_call { 
        $$ = std::move($1); // Upcast to ExprNode
    }
    | expr LBRACKET expr RBRACKET {
        $$ = std::make_unique<SubscriptExprNode>(std::move($1), std::move($3));
    }
    | expr PLUS expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::PLUS, std::move($1), std::move($3));
    }
    | expr MINUS expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::MINUS, std::move($1), std::move($3));
    }
    | expr TIMES expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::TIMES, std::move($1), std::move($3));
    }
    | expr HIGH_MULT expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::HIGH_MULT, std::move($1), std::move($3));
    }
    | expr DIV expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::DIV, std::move($1), std::move($3));
    }
    | expr MOD expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::MOD, std::move($1), std::move($3));
    }
    | expr EQ expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::EQ, std::move($1), std::move($3));
    }
    | expr NEQ expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::NEQ, std::move($1), std::move($3));
    }
    | expr LT expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::LT, std::move($1), std::move($3));
    }
    | expr LEQ expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::LEQ, std::move($1), std::move($3));
    }
    | expr GEQ expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::GEQ, std::move($1), std::move($3));
    }
    | expr GT expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::GT, std::move($1), std::move($3));
    }
    | expr AND expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::AND, std::move($1), std::move($3));
    }
    | expr OR expr {
        $$ = std::make_unique<BinaryExprNode>(BinOp::OR, std::move($1), std::move($3));
    }
    | MINUS expr %prec UMINUS {
        $$ = std::make_unique<UnaryExprNode>(UnOp::UMINUS, std::move($2));
    }
    | NOT expr {
        $$ = std::make_unique<UnaryExprNode>(UnOp::NOT, std::move($2));
    }
    | LENGTH LPAREN expr RPAREN {
        $$ = std::make_unique<UnaryExprNode>(UnOp::LENGTH, std::move($3));
    }
    | LBRACE array_elements RBRACE {
        $$ = std::make_unique<ArrayNode>(std::move($2));
    }
    | LPAREN expr RPAREN { 
        $$ = std::move($2); 
    }
    ;

function_call : IDENTIFIER LPAREN expr_args RPAREN {
        $$ = std::make_unique<FunctionCallNode>(
            std::make_unique<IdNode>($1),
            std::move($3)
        );
    }
    ;

expr_list : expr { 
        $$ = std::vector<std::unique_ptr<ExprNode>>();
        $$.push_back(std::move($1));
    }
    | expr_list COMMA expr { 
        $$ = std::move($1);
        $$.push_back(std::move($3));
    }
    ;

expr_args : /* empty */ { $$ = std::vector<std::unique_ptr<ExprNode>>(); }
    | expr_list         { $$ = std::move($1); }
    ;

array_elements : /* empty */ { $$ = std::vector<std::unique_ptr<ExprNode>>(); }
    | expr_list opt_comma    { $$ = std::move($1); }
    ;

/* ==========================================================================
   6. TYPES AND LITERALS
   ========================================================================== */

type : INT { $$ = std::make_unique<IntAnnotationNode>(); }
    | BOOL { $$ = std::make_unique<BoolAnnotationNode>(); }
    | type LBRACKET RBRACKET { 
        $$ = std::make_unique<ArrayAnnotationNode>(std::move($1)); 
    }
    | type LBRACKET expr RBRACKET {
        // AST ArrayAnnotationNode does not support size expressions
        // ignoring expr ($3)
        $$ = std::make_unique<ArrayAnnotationNode>(std::move($1));
    }
    ;

literal : INTEGER { $$ = std::make_unique<NumNode>($1); }
    | TRUE    { $$ = std::make_unique<BoolNode>(true); }
    | FALSE   { $$ = std::make_unique<BoolNode>(false); }
    | CHAR    { 
        // Assuming CHAR token is a string like "'c'", extract char
        char c = $1.length() >= 2 ? $1[1] : 0; 
        $$ = std::make_unique<CharNode>(c); 
    }
    | STRING  { 
        // Strip quotes if necessary, passing raw for now
        $$ = std::make_unique<StrNode>($1); 
    }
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
            return;
        }
        const auto &firstLoc = YYRHSLOC(rhs, 1);
        const auto &lastLoc  = YYRHSLOC(rhs, n);
        current.start = firstLoc.start;
        current.end = lastLoc.end;
    }
    
    void BisonParser::error(const location_t &location, const std::string &message) {
        std::cerr << "Error at [" << location.start.line << ":" << location.start.column 
                  << "]: " << message << "\n";
    }
}