// A Bison parser, made by GNU Bison 3.8.

// Skeleton implementation for Bison LALR(1) parsers in C++

// Copyright (C) 2002-2015, 2018-2021 Free Software Foundation, Inc.

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

// As a special exception, you may create a larger work that contains
// part or all of the Bison parser skeleton and distribute that work
// under terms of your choice, so long as that work isn't itself a
// parser generator using the skeleton or a modified version thereof
// as a parser skeleton.  Alternatively, if you modify or redistribute
// the parser skeleton itself, you may (at your option) remove this
// special exception, which will cause the skeleton and the resulting
// Bison output files to be licensed under the GNU General Public
// License without this special exception.

// This special exception was added by the Free Software Foundation in
// version 2.2 of Bison.

// DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
// especially those whose name start with YY_ or yy_.  They are
// private implementation details that can be changed or removed.





#include "parser.tab.hpp"


// Unqualified %code blocks.
#line 46 "/home/student/shared/src/lib/analyzers/parser.yy"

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

#line 92 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"


#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> // FIXME: INFRINGES ON USER NAME SPACE.
#   define YY_(msgid) dgettext ("bison-runtime", msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(msgid) msgid
# endif
#endif


// Whether we are compiled with exception support.
#ifndef YY_EXCEPTIONS
# if defined __GNUC__ && !defined __EXCEPTIONS
#  define YY_EXCEPTIONS 0
# else
#  define YY_EXCEPTIONS 1
# endif
#endif

#define YYRHSLOC(Rhs, K) ((Rhs)[K].location)
/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

# ifndef YYLLOC_DEFAULT
#  define YYLLOC_DEFAULT(Current, Rhs, N)                               \
    do                                                                  \
      if (N)                                                            \
        {                                                               \
          (Current).begin  = YYRHSLOC (Rhs, 1).begin;                   \
          (Current).end    = YYRHSLOC (Rhs, N).end;                     \
        }                                                               \
      else                                                              \
        {                                                               \
          (Current).begin = (Current).end = YYRHSLOC (Rhs, 0).end;      \
        }                                                               \
    while (false)
# endif


// Enable debugging if requested.
#if YYDEBUG

// A pseudo ostream that takes yydebug_ into account.
# define YYCDEBUG if (yydebug_) (*yycdebug_)

# define YY_SYMBOL_PRINT(Title, Symbol)         \
  do {                                          \
    if (yydebug_)                               \
    {                                           \
      *yycdebug_ << Title << ' ';               \
      yy_print_ (*yycdebug_, Symbol);           \
      *yycdebug_ << '\n';                       \
    }                                           \
  } while (false)

# define YY_REDUCE_PRINT(Rule)          \
  do {                                  \
    if (yydebug_)                       \
      yy_reduce_print_ (Rule);          \
  } while (false)

# define YY_STACK_PRINT()               \
  do {                                  \
    if (yydebug_)                       \
      yy_stack_print_ ();                \
  } while (false)

#else // !YYDEBUG

# define YYCDEBUG if (false) std::cerr
# define YY_SYMBOL_PRINT(Title, Symbol)  YY_USE (Symbol)
# define YY_REDUCE_PRINT(Rule)           static_cast<void> (0)
# define YY_STACK_PRINT()                static_cast<void> (0)

#endif // !YYDEBUG

#define yyerrok         (yyerrstatus_ = 0)
#define yyclearin       (yyla.clear ())

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYRECOVERING()  (!!yyerrstatus_)

#line 22 "/home/student/shared/src/lib/analyzers/parser.yy"
namespace eta {
#line 185 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"

  /// Build a parser object.
  BisonParser::BisonParser (Lexer &lexer_yyarg, std::unique_ptr<eta::ast::Program> &ast_root_yyarg, std::unique_ptr<eta::ast::Interface> &interface_root_yyarg, const bool debug_yyarg)
#if YYDEBUG
    : yydebug_ (false),
      yycdebug_ (&std::cerr),
#else
    :
#endif
      lexer (lexer_yyarg),
      ast_root (ast_root_yyarg),
      interface_root (interface_root_yyarg),
      debug (debug_yyarg)
  {}

  BisonParser::~BisonParser ()
  {}

  BisonParser::syntax_error::~syntax_error () YY_NOEXCEPT YY_NOTHROW
  {}

  /*---------------.
  | symbol kinds.  |
  `---------------*/

  // basic_symbol.
  template <typename Base>
  BisonParser::basic_symbol<Base>::basic_symbol (const basic_symbol& that)
    : Base (that)
    , value ()
    , location (that.location)
  {
    switch (this->kind ())
    {
      case symbol_kind::S_IDENTIFIER: // IDENTIFIER
        value.copy< std::string > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_type: // type
      case symbol_kind::S_unsized_type: // unsized_type
      case symbol_kind::S_array_dims_int: // array_dims_int
      case symbol_kind::S_array_dims_bool: // array_dims_bool
      case symbol_kind::S_unsized_int_array: // unsized_int_array
      case symbol_kind::S_unsized_bool_array: // unsized_bool_array
        value.copy< std::unique_ptr<ast::Annotation> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_block: // block
        value.copy< std::unique_ptr<ast::Block> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_arg: // arg
      case symbol_kind::S_decl_el: // decl_el
      case symbol_kind::S_unsized_decl_el: // unsized_decl_el
        value.copy< std::unique_ptr<ast::Decl> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_opt_global_init: // opt_global_init
      case symbol_kind::S_global_literal: // global_literal
      case symbol_kind::S_expr: // expr
      case symbol_kind::S_literal: // literal
        value.copy< std::unique_ptr<ast::Expr> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_function_call: // function_call
        value.copy< std::unique_ptr<ast::FunctionCall> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_function_def: // function_def
        value.copy< std::unique_ptr<ast::FunctionDef> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_global_decl: // global_decl
        value.copy< std::unique_ptr<ast::GlobalDecl> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_eti_interface: // eti_interface
        value.copy< std::unique_ptr<ast::Interface> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_lvalue: // lvalue
        value.copy< std::unique_ptr<ast::Lval> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_method_interface: // method_interface
        value.copy< std::unique_ptr<ast::MethodDecl> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_definition: // definition
      case symbol_kind::S_assign_lhs_el: // assign_lhs_el
        value.copy< std::unique_ptr<ast::Node> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_eta_program: // eta_program
        value.copy< std::unique_ptr<ast::Program> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_stmt: // stmt
      case symbol_kind::S_if_stmt: // if_stmt
      case symbol_kind::S_while_stmt: // while_stmt
      case symbol_kind::S_return_stmt: // return_stmt
      case symbol_kind::S_assignment_or_decl: // assignment_or_decl
        value.copy< std::unique_ptr<ast::Stmt> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_return_types: // return_types
      case symbol_kind::S_type_list: // type_list
        value.copy< std::vector<std::unique_ptr<ast::Annotation>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_args: // args
      case symbol_kind::S_arg_list: // arg_list
        value.copy< std::vector<std::unique_ptr<ast::Decl>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_expr_list: // expr_list
      case symbol_kind::S_expr_args: // expr_args
      case symbol_kind::S_array_elements: // array_elements
        value.copy< std::vector<std::unique_ptr<ast::Expr>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_method_decl_list: // method_decl_list
        value.copy< std::vector<std::unique_ptr<ast::MethodDecl>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_definitions: // definitions
      case symbol_kind::S_assign_lhs_list: // assign_lhs_list
        value.copy< std::vector<std::unique_ptr<ast::Node>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_stmts: // stmts
      case symbol_kind::S_stmt_sequence: // stmt_sequence
        value.copy< std::vector<std::unique_ptr<ast::Stmt>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_use_list: // use_list
        value.copy< std::vector<std::unique_ptr<ast::Use>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_STRING: // STRING
        value.copy< std::vector<uint64_t> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_INTEGER: // INTEGER
      case symbol_kind::S_CHAR: // CHAR
        value.copy< uint64_t > (YY_MOVE (that.value));
        break;

      default:
        break;
    }

  }



  template <typename Base>
  BisonParser::symbol_kind_type
  BisonParser::basic_symbol<Base>::type_get () const YY_NOEXCEPT
  {
    return this->kind ();
  }

  template <typename Base>
  bool
  BisonParser::basic_symbol<Base>::empty () const YY_NOEXCEPT
  {
    return this->kind () == symbol_kind::S_YYEMPTY;
  }

  template <typename Base>
  void
  BisonParser::basic_symbol<Base>::move (basic_symbol& s)
  {
    super_type::move (s);
    switch (this->kind ())
    {
      case symbol_kind::S_IDENTIFIER: // IDENTIFIER
        value.move< std::string > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_type: // type
      case symbol_kind::S_unsized_type: // unsized_type
      case symbol_kind::S_array_dims_int: // array_dims_int
      case symbol_kind::S_array_dims_bool: // array_dims_bool
      case symbol_kind::S_unsized_int_array: // unsized_int_array
      case symbol_kind::S_unsized_bool_array: // unsized_bool_array
        value.move< std::unique_ptr<ast::Annotation> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_block: // block
        value.move< std::unique_ptr<ast::Block> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_arg: // arg
      case symbol_kind::S_decl_el: // decl_el
      case symbol_kind::S_unsized_decl_el: // unsized_decl_el
        value.move< std::unique_ptr<ast::Decl> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_opt_global_init: // opt_global_init
      case symbol_kind::S_global_literal: // global_literal
      case symbol_kind::S_expr: // expr
      case symbol_kind::S_literal: // literal
        value.move< std::unique_ptr<ast::Expr> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_function_call: // function_call
        value.move< std::unique_ptr<ast::FunctionCall> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_function_def: // function_def
        value.move< std::unique_ptr<ast::FunctionDef> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_global_decl: // global_decl
        value.move< std::unique_ptr<ast::GlobalDecl> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_eti_interface: // eti_interface
        value.move< std::unique_ptr<ast::Interface> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_lvalue: // lvalue
        value.move< std::unique_ptr<ast::Lval> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_method_interface: // method_interface
        value.move< std::unique_ptr<ast::MethodDecl> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_definition: // definition
      case symbol_kind::S_assign_lhs_el: // assign_lhs_el
        value.move< std::unique_ptr<ast::Node> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_eta_program: // eta_program
        value.move< std::unique_ptr<ast::Program> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_stmt: // stmt
      case symbol_kind::S_if_stmt: // if_stmt
      case symbol_kind::S_while_stmt: // while_stmt
      case symbol_kind::S_return_stmt: // return_stmt
      case symbol_kind::S_assignment_or_decl: // assignment_or_decl
        value.move< std::unique_ptr<ast::Stmt> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_return_types: // return_types
      case symbol_kind::S_type_list: // type_list
        value.move< std::vector<std::unique_ptr<ast::Annotation>> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_args: // args
      case symbol_kind::S_arg_list: // arg_list
        value.move< std::vector<std::unique_ptr<ast::Decl>> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_expr_list: // expr_list
      case symbol_kind::S_expr_args: // expr_args
      case symbol_kind::S_array_elements: // array_elements
        value.move< std::vector<std::unique_ptr<ast::Expr>> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_method_decl_list: // method_decl_list
        value.move< std::vector<std::unique_ptr<ast::MethodDecl>> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_definitions: // definitions
      case symbol_kind::S_assign_lhs_list: // assign_lhs_list
        value.move< std::vector<std::unique_ptr<ast::Node>> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_stmts: // stmts
      case symbol_kind::S_stmt_sequence: // stmt_sequence
        value.move< std::vector<std::unique_ptr<ast::Stmt>> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_use_list: // use_list
        value.move< std::vector<std::unique_ptr<ast::Use>> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_STRING: // STRING
        value.move< std::vector<uint64_t> > (YY_MOVE (s.value));
        break;

      case symbol_kind::S_INTEGER: // INTEGER
      case symbol_kind::S_CHAR: // CHAR
        value.move< uint64_t > (YY_MOVE (s.value));
        break;

      default:
        break;
    }

    location = YY_MOVE (s.location);
  }

  // by_kind.
  BisonParser::by_kind::by_kind ()
    : kind_ (symbol_kind::S_YYEMPTY)
  {}

#if 201103L <= YY_CPLUSPLUS
  BisonParser::by_kind::by_kind (by_kind&& that)
    : kind_ (that.kind_)
  {
    that.clear ();
  }
#endif

  BisonParser::by_kind::by_kind (const by_kind& that)
    : kind_ (that.kind_)
  {}

  BisonParser::by_kind::by_kind (token_kind_type t)
    : kind_ (yytranslate_ (t))
  {}

  void
  BisonParser::by_kind::clear () YY_NOEXCEPT
  {
    kind_ = symbol_kind::S_YYEMPTY;
  }

  void
  BisonParser::by_kind::move (by_kind& that)
  {
    kind_ = that.kind_;
    that.clear ();
  }

  BisonParser::symbol_kind_type
  BisonParser::by_kind::kind () const YY_NOEXCEPT
  {
    return kind_;
  }

  BisonParser::symbol_kind_type
  BisonParser::by_kind::type_get () const YY_NOEXCEPT
  {
    return this->kind ();
  }


  // by_state.
  BisonParser::by_state::by_state () YY_NOEXCEPT
    : state (empty_state)
  {}

  BisonParser::by_state::by_state (const by_state& that) YY_NOEXCEPT
    : state (that.state)
  {}

  void
  BisonParser::by_state::clear () YY_NOEXCEPT
  {
    state = empty_state;
  }

  void
  BisonParser::by_state::move (by_state& that)
  {
    state = that.state;
    that.clear ();
  }

  BisonParser::by_state::by_state (state_type s) YY_NOEXCEPT
    : state (s)
  {}

  BisonParser::symbol_kind_type
  BisonParser::by_state::kind () const YY_NOEXCEPT
  {
    if (state == empty_state)
      return symbol_kind::S_YYEMPTY;
    else
      return YY_CAST (symbol_kind_type, yystos_[+state]);
  }

  BisonParser::stack_symbol_type::stack_symbol_type ()
  {}

  BisonParser::stack_symbol_type::stack_symbol_type (YY_RVREF (stack_symbol_type) that)
    : super_type (YY_MOVE (that.state), YY_MOVE (that.location))
  {
    switch (that.kind ())
    {
      case symbol_kind::S_IDENTIFIER: // IDENTIFIER
        value.YY_MOVE_OR_COPY< std::string > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_type: // type
      case symbol_kind::S_unsized_type: // unsized_type
      case symbol_kind::S_array_dims_int: // array_dims_int
      case symbol_kind::S_array_dims_bool: // array_dims_bool
      case symbol_kind::S_unsized_int_array: // unsized_int_array
      case symbol_kind::S_unsized_bool_array: // unsized_bool_array
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::Annotation> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_block: // block
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::Block> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_arg: // arg
      case symbol_kind::S_decl_el: // decl_el
      case symbol_kind::S_unsized_decl_el: // unsized_decl_el
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::Decl> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_opt_global_init: // opt_global_init
      case symbol_kind::S_global_literal: // global_literal
      case symbol_kind::S_expr: // expr
      case symbol_kind::S_literal: // literal
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::Expr> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_function_call: // function_call
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::FunctionCall> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_function_def: // function_def
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::FunctionDef> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_global_decl: // global_decl
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::GlobalDecl> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_eti_interface: // eti_interface
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::Interface> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_lvalue: // lvalue
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::Lval> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_method_interface: // method_interface
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::MethodDecl> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_definition: // definition
      case symbol_kind::S_assign_lhs_el: // assign_lhs_el
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::Node> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_eta_program: // eta_program
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::Program> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_stmt: // stmt
      case symbol_kind::S_if_stmt: // if_stmt
      case symbol_kind::S_while_stmt: // while_stmt
      case symbol_kind::S_return_stmt: // return_stmt
      case symbol_kind::S_assignment_or_decl: // assignment_or_decl
        value.YY_MOVE_OR_COPY< std::unique_ptr<ast::Stmt> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_return_types: // return_types
      case symbol_kind::S_type_list: // type_list
        value.YY_MOVE_OR_COPY< std::vector<std::unique_ptr<ast::Annotation>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_args: // args
      case symbol_kind::S_arg_list: // arg_list
        value.YY_MOVE_OR_COPY< std::vector<std::unique_ptr<ast::Decl>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_expr_list: // expr_list
      case symbol_kind::S_expr_args: // expr_args
      case symbol_kind::S_array_elements: // array_elements
        value.YY_MOVE_OR_COPY< std::vector<std::unique_ptr<ast::Expr>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_method_decl_list: // method_decl_list
        value.YY_MOVE_OR_COPY< std::vector<std::unique_ptr<ast::MethodDecl>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_definitions: // definitions
      case symbol_kind::S_assign_lhs_list: // assign_lhs_list
        value.YY_MOVE_OR_COPY< std::vector<std::unique_ptr<ast::Node>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_stmts: // stmts
      case symbol_kind::S_stmt_sequence: // stmt_sequence
        value.YY_MOVE_OR_COPY< std::vector<std::unique_ptr<ast::Stmt>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_use_list: // use_list
        value.YY_MOVE_OR_COPY< std::vector<std::unique_ptr<ast::Use>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_STRING: // STRING
        value.YY_MOVE_OR_COPY< std::vector<uint64_t> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_INTEGER: // INTEGER
      case symbol_kind::S_CHAR: // CHAR
        value.YY_MOVE_OR_COPY< uint64_t > (YY_MOVE (that.value));
        break;

      default:
        break;
    }

#if 201103L <= YY_CPLUSPLUS
    // that is emptied.
    that.state = empty_state;
#endif
  }

  BisonParser::stack_symbol_type::stack_symbol_type (state_type s, YY_MOVE_REF (symbol_type) that)
    : super_type (s, YY_MOVE (that.location))
  {
    switch (that.kind ())
    {
      case symbol_kind::S_IDENTIFIER: // IDENTIFIER
        value.move< std::string > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_type: // type
      case symbol_kind::S_unsized_type: // unsized_type
      case symbol_kind::S_array_dims_int: // array_dims_int
      case symbol_kind::S_array_dims_bool: // array_dims_bool
      case symbol_kind::S_unsized_int_array: // unsized_int_array
      case symbol_kind::S_unsized_bool_array: // unsized_bool_array
        value.move< std::unique_ptr<ast::Annotation> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_block: // block
        value.move< std::unique_ptr<ast::Block> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_arg: // arg
      case symbol_kind::S_decl_el: // decl_el
      case symbol_kind::S_unsized_decl_el: // unsized_decl_el
        value.move< std::unique_ptr<ast::Decl> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_opt_global_init: // opt_global_init
      case symbol_kind::S_global_literal: // global_literal
      case symbol_kind::S_expr: // expr
      case symbol_kind::S_literal: // literal
        value.move< std::unique_ptr<ast::Expr> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_function_call: // function_call
        value.move< std::unique_ptr<ast::FunctionCall> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_function_def: // function_def
        value.move< std::unique_ptr<ast::FunctionDef> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_global_decl: // global_decl
        value.move< std::unique_ptr<ast::GlobalDecl> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_eti_interface: // eti_interface
        value.move< std::unique_ptr<ast::Interface> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_lvalue: // lvalue
        value.move< std::unique_ptr<ast::Lval> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_method_interface: // method_interface
        value.move< std::unique_ptr<ast::MethodDecl> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_definition: // definition
      case symbol_kind::S_assign_lhs_el: // assign_lhs_el
        value.move< std::unique_ptr<ast::Node> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_eta_program: // eta_program
        value.move< std::unique_ptr<ast::Program> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_stmt: // stmt
      case symbol_kind::S_if_stmt: // if_stmt
      case symbol_kind::S_while_stmt: // while_stmt
      case symbol_kind::S_return_stmt: // return_stmt
      case symbol_kind::S_assignment_or_decl: // assignment_or_decl
        value.move< std::unique_ptr<ast::Stmt> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_return_types: // return_types
      case symbol_kind::S_type_list: // type_list
        value.move< std::vector<std::unique_ptr<ast::Annotation>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_args: // args
      case symbol_kind::S_arg_list: // arg_list
        value.move< std::vector<std::unique_ptr<ast::Decl>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_expr_list: // expr_list
      case symbol_kind::S_expr_args: // expr_args
      case symbol_kind::S_array_elements: // array_elements
        value.move< std::vector<std::unique_ptr<ast::Expr>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_method_decl_list: // method_decl_list
        value.move< std::vector<std::unique_ptr<ast::MethodDecl>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_definitions: // definitions
      case symbol_kind::S_assign_lhs_list: // assign_lhs_list
        value.move< std::vector<std::unique_ptr<ast::Node>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_stmts: // stmts
      case symbol_kind::S_stmt_sequence: // stmt_sequence
        value.move< std::vector<std::unique_ptr<ast::Stmt>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_use_list: // use_list
        value.move< std::vector<std::unique_ptr<ast::Use>> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_STRING: // STRING
        value.move< std::vector<uint64_t> > (YY_MOVE (that.value));
        break;

      case symbol_kind::S_INTEGER: // INTEGER
      case symbol_kind::S_CHAR: // CHAR
        value.move< uint64_t > (YY_MOVE (that.value));
        break;

      default:
        break;
    }

    // that is emptied.
    that.kind_ = symbol_kind::S_YYEMPTY;
  }

#if YY_CPLUSPLUS < 201103L
  BisonParser::stack_symbol_type&
  BisonParser::stack_symbol_type::operator= (const stack_symbol_type& that)
  {
    state = that.state;
    switch (that.kind ())
    {
      case symbol_kind::S_IDENTIFIER: // IDENTIFIER
        value.copy< std::string > (that.value);
        break;

      case symbol_kind::S_type: // type
      case symbol_kind::S_unsized_type: // unsized_type
      case symbol_kind::S_array_dims_int: // array_dims_int
      case symbol_kind::S_array_dims_bool: // array_dims_bool
      case symbol_kind::S_unsized_int_array: // unsized_int_array
      case symbol_kind::S_unsized_bool_array: // unsized_bool_array
        value.copy< std::unique_ptr<ast::Annotation> > (that.value);
        break;

      case symbol_kind::S_block: // block
        value.copy< std::unique_ptr<ast::Block> > (that.value);
        break;

      case symbol_kind::S_arg: // arg
      case symbol_kind::S_decl_el: // decl_el
      case symbol_kind::S_unsized_decl_el: // unsized_decl_el
        value.copy< std::unique_ptr<ast::Decl> > (that.value);
        break;

      case symbol_kind::S_opt_global_init: // opt_global_init
      case symbol_kind::S_global_literal: // global_literal
      case symbol_kind::S_expr: // expr
      case symbol_kind::S_literal: // literal
        value.copy< std::unique_ptr<ast::Expr> > (that.value);
        break;

      case symbol_kind::S_function_call: // function_call
        value.copy< std::unique_ptr<ast::FunctionCall> > (that.value);
        break;

      case symbol_kind::S_function_def: // function_def
        value.copy< std::unique_ptr<ast::FunctionDef> > (that.value);
        break;

      case symbol_kind::S_global_decl: // global_decl
        value.copy< std::unique_ptr<ast::GlobalDecl> > (that.value);
        break;

      case symbol_kind::S_eti_interface: // eti_interface
        value.copy< std::unique_ptr<ast::Interface> > (that.value);
        break;

      case symbol_kind::S_lvalue: // lvalue
        value.copy< std::unique_ptr<ast::Lval> > (that.value);
        break;

      case symbol_kind::S_method_interface: // method_interface
        value.copy< std::unique_ptr<ast::MethodDecl> > (that.value);
        break;

      case symbol_kind::S_definition: // definition
      case symbol_kind::S_assign_lhs_el: // assign_lhs_el
        value.copy< std::unique_ptr<ast::Node> > (that.value);
        break;

      case symbol_kind::S_eta_program: // eta_program
        value.copy< std::unique_ptr<ast::Program> > (that.value);
        break;

      case symbol_kind::S_stmt: // stmt
      case symbol_kind::S_if_stmt: // if_stmt
      case symbol_kind::S_while_stmt: // while_stmt
      case symbol_kind::S_return_stmt: // return_stmt
      case symbol_kind::S_assignment_or_decl: // assignment_or_decl
        value.copy< std::unique_ptr<ast::Stmt> > (that.value);
        break;

      case symbol_kind::S_return_types: // return_types
      case symbol_kind::S_type_list: // type_list
        value.copy< std::vector<std::unique_ptr<ast::Annotation>> > (that.value);
        break;

      case symbol_kind::S_args: // args
      case symbol_kind::S_arg_list: // arg_list
        value.copy< std::vector<std::unique_ptr<ast::Decl>> > (that.value);
        break;

      case symbol_kind::S_expr_list: // expr_list
      case symbol_kind::S_expr_args: // expr_args
      case symbol_kind::S_array_elements: // array_elements
        value.copy< std::vector<std::unique_ptr<ast::Expr>> > (that.value);
        break;

      case symbol_kind::S_method_decl_list: // method_decl_list
        value.copy< std::vector<std::unique_ptr<ast::MethodDecl>> > (that.value);
        break;

      case symbol_kind::S_definitions: // definitions
      case symbol_kind::S_assign_lhs_list: // assign_lhs_list
        value.copy< std::vector<std::unique_ptr<ast::Node>> > (that.value);
        break;

      case symbol_kind::S_stmts: // stmts
      case symbol_kind::S_stmt_sequence: // stmt_sequence
        value.copy< std::vector<std::unique_ptr<ast::Stmt>> > (that.value);
        break;

      case symbol_kind::S_use_list: // use_list
        value.copy< std::vector<std::unique_ptr<ast::Use>> > (that.value);
        break;

      case symbol_kind::S_STRING: // STRING
        value.copy< std::vector<uint64_t> > (that.value);
        break;

      case symbol_kind::S_INTEGER: // INTEGER
      case symbol_kind::S_CHAR: // CHAR
        value.copy< uint64_t > (that.value);
        break;

      default:
        break;
    }

    location = that.location;
    return *this;
  }

  BisonParser::stack_symbol_type&
  BisonParser::stack_symbol_type::operator= (stack_symbol_type& that)
  {
    state = that.state;
    switch (that.kind ())
    {
      case symbol_kind::S_IDENTIFIER: // IDENTIFIER
        value.move< std::string > (that.value);
        break;

      case symbol_kind::S_type: // type
      case symbol_kind::S_unsized_type: // unsized_type
      case symbol_kind::S_array_dims_int: // array_dims_int
      case symbol_kind::S_array_dims_bool: // array_dims_bool
      case symbol_kind::S_unsized_int_array: // unsized_int_array
      case symbol_kind::S_unsized_bool_array: // unsized_bool_array
        value.move< std::unique_ptr<ast::Annotation> > (that.value);
        break;

      case symbol_kind::S_block: // block
        value.move< std::unique_ptr<ast::Block> > (that.value);
        break;

      case symbol_kind::S_arg: // arg
      case symbol_kind::S_decl_el: // decl_el
      case symbol_kind::S_unsized_decl_el: // unsized_decl_el
        value.move< std::unique_ptr<ast::Decl> > (that.value);
        break;

      case symbol_kind::S_opt_global_init: // opt_global_init
      case symbol_kind::S_global_literal: // global_literal
      case symbol_kind::S_expr: // expr
      case symbol_kind::S_literal: // literal
        value.move< std::unique_ptr<ast::Expr> > (that.value);
        break;

      case symbol_kind::S_function_call: // function_call
        value.move< std::unique_ptr<ast::FunctionCall> > (that.value);
        break;

      case symbol_kind::S_function_def: // function_def
        value.move< std::unique_ptr<ast::FunctionDef> > (that.value);
        break;

      case symbol_kind::S_global_decl: // global_decl
        value.move< std::unique_ptr<ast::GlobalDecl> > (that.value);
        break;

      case symbol_kind::S_eti_interface: // eti_interface
        value.move< std::unique_ptr<ast::Interface> > (that.value);
        break;

      case symbol_kind::S_lvalue: // lvalue
        value.move< std::unique_ptr<ast::Lval> > (that.value);
        break;

      case symbol_kind::S_method_interface: // method_interface
        value.move< std::unique_ptr<ast::MethodDecl> > (that.value);
        break;

      case symbol_kind::S_definition: // definition
      case symbol_kind::S_assign_lhs_el: // assign_lhs_el
        value.move< std::unique_ptr<ast::Node> > (that.value);
        break;

      case symbol_kind::S_eta_program: // eta_program
        value.move< std::unique_ptr<ast::Program> > (that.value);
        break;

      case symbol_kind::S_stmt: // stmt
      case symbol_kind::S_if_stmt: // if_stmt
      case symbol_kind::S_while_stmt: // while_stmt
      case symbol_kind::S_return_stmt: // return_stmt
      case symbol_kind::S_assignment_or_decl: // assignment_or_decl
        value.move< std::unique_ptr<ast::Stmt> > (that.value);
        break;

      case symbol_kind::S_return_types: // return_types
      case symbol_kind::S_type_list: // type_list
        value.move< std::vector<std::unique_ptr<ast::Annotation>> > (that.value);
        break;

      case symbol_kind::S_args: // args
      case symbol_kind::S_arg_list: // arg_list
        value.move< std::vector<std::unique_ptr<ast::Decl>> > (that.value);
        break;

      case symbol_kind::S_expr_list: // expr_list
      case symbol_kind::S_expr_args: // expr_args
      case symbol_kind::S_array_elements: // array_elements
        value.move< std::vector<std::unique_ptr<ast::Expr>> > (that.value);
        break;

      case symbol_kind::S_method_decl_list: // method_decl_list
        value.move< std::vector<std::unique_ptr<ast::MethodDecl>> > (that.value);
        break;

      case symbol_kind::S_definitions: // definitions
      case symbol_kind::S_assign_lhs_list: // assign_lhs_list
        value.move< std::vector<std::unique_ptr<ast::Node>> > (that.value);
        break;

      case symbol_kind::S_stmts: // stmts
      case symbol_kind::S_stmt_sequence: // stmt_sequence
        value.move< std::vector<std::unique_ptr<ast::Stmt>> > (that.value);
        break;

      case symbol_kind::S_use_list: // use_list
        value.move< std::vector<std::unique_ptr<ast::Use>> > (that.value);
        break;

      case symbol_kind::S_STRING: // STRING
        value.move< std::vector<uint64_t> > (that.value);
        break;

      case symbol_kind::S_INTEGER: // INTEGER
      case symbol_kind::S_CHAR: // CHAR
        value.move< uint64_t > (that.value);
        break;

      default:
        break;
    }

    location = that.location;
    // that is emptied.
    that.state = empty_state;
    return *this;
  }
#endif

  template <typename Base>
  void
  BisonParser::yy_destroy_ (const char* yymsg, basic_symbol<Base>& yysym) const
  {
    if (yymsg)
      YY_SYMBOL_PRINT (yymsg, yysym);
  }

#if YYDEBUG
  template <typename Base>
  void
  BisonParser::yy_print_ (std::ostream& yyo, const basic_symbol<Base>& yysym) const
  {
    std::ostream& yyoutput = yyo;
    YY_USE (yyoutput);
    if (yysym.empty ())
      yyo << "empty symbol";
    else
      {
        symbol_kind_type yykind = yysym.kind ();
        yyo << (yykind < YYNTOKENS ? "token" : "nterm")
            << ' ' << yysym.name () << " ("
            << yysym.location << ": ";
        YY_USE (yykind);
        yyo << ')';
      }
  }
#endif

  void
  BisonParser::yypush_ (const char* m, YY_MOVE_REF (stack_symbol_type) sym)
  {
    if (m)
      YY_SYMBOL_PRINT (m, sym);
    yystack_.push (YY_MOVE (sym));
  }

  void
  BisonParser::yypush_ (const char* m, state_type s, YY_MOVE_REF (symbol_type) sym)
  {
#if 201103L <= YY_CPLUSPLUS
    yypush_ (m, stack_symbol_type (s, std::move (sym)));
#else
    stack_symbol_type ss (s, sym);
    yypush_ (m, ss);
#endif
  }

  void
  BisonParser::yypop_ (int n)
  {
    yystack_.pop (n);
  }

#if YYDEBUG
  std::ostream&
  BisonParser::debug_stream () const
  {
    return *yycdebug_;
  }

  void
  BisonParser::set_debug_stream (std::ostream& o)
  {
    yycdebug_ = &o;
  }


  BisonParser::debug_level_type
  BisonParser::debug_level () const
  {
    return yydebug_;
  }

  void
  BisonParser::set_debug_level (debug_level_type l)
  {
    yydebug_ = l;
  }
#endif // YYDEBUG

  BisonParser::state_type
  BisonParser::yy_lr_goto_state_ (state_type yystate, int yysym)
  {
    int yyr = yypgoto_[yysym - YYNTOKENS] + yystate;
    if (0 <= yyr && yyr <= yylast_ && yycheck_[yyr] == yystate)
      return yytable_[yyr];
    else
      return yydefgoto_[yysym - YYNTOKENS];
  }

  bool
  BisonParser::yy_pact_value_is_default_ (int yyvalue)
  {
    return yyvalue == yypact_ninf_;
  }

  bool
  BisonParser::yy_table_value_is_error_ (int yyvalue)
  {
    return yyvalue == yytable_ninf_;
  }

  int
  BisonParser::operator() ()
  {
    return parse ();
  }

  int
  BisonParser::parse ()
  {
    int yyn;
    /// Length of the RHS of the rule being reduced.
    int yylen = 0;

    // Error handling.
    int yynerrs_ = 0;
    int yyerrstatus_ = 0;

    /// The lookahead symbol.
    symbol_type yyla;

    /// The locations where the error started and ended.
    stack_symbol_type yyerror_range[3];

    /// The return value of parse ().
    int yyresult;

#if YY_EXCEPTIONS
    try
#endif // YY_EXCEPTIONS
      {
    YYCDEBUG << "Starting parse\n";


    // User initialization code.
#line 40 "/home/student/shared/src/lib/analyzers/parser.yy"
{
    #if YYDEBUG != 0
        set_debug_level(debug);
    #endif
}

#line 1229 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"


    /* Initialize the stack.  The initial state will be set in
       yynewstate, since the latter expects the semantical and the
       location values to have been already stored, initialize these
       stacks with a primary value.  */
    yystack_.clear ();
    yypush_ (YY_NULLPTR, 0, YY_MOVE (yyla));

  /*-----------------------------------------------.
  | yynewstate -- push a new symbol on the stack.  |
  `-----------------------------------------------*/
  yynewstate:
    YYCDEBUG << "Entering state " << int (yystack_[0].state) << '\n';
    YY_STACK_PRINT ();

    // Accept?
    if (yystack_[0].state == yyfinal_)
      YYACCEPT;

    goto yybackup;


  /*-----------.
  | yybackup.  |
  `-----------*/
  yybackup:
    // Try to take a decision without lookahead.
    yyn = yypact_[+yystack_[0].state];
    if (yy_pact_value_is_default_ (yyn))
      goto yydefault;

    // Read a lookahead token.
    if (yyla.empty ())
      {
        YYCDEBUG << "Reading a token\n";
#if YY_EXCEPTIONS
        try
#endif // YY_EXCEPTIONS
          {
            yyla.kind_ = yytranslate_ (yylex (&yyla.value, &yyla.location));
          }
#if YY_EXCEPTIONS
        catch (const syntax_error& yyexc)
          {
            YYCDEBUG << "Caught exception: " << yyexc.what() << '\n';
            error (yyexc);
            goto yyerrlab1;
          }
#endif // YY_EXCEPTIONS
      }
    YY_SYMBOL_PRINT ("Next token is", yyla);

    if (yyla.kind () == symbol_kind::S_YYerror)
    {
      // The scanner already issued an error message, process directly
      // to error recovery.  But do not keep the error token as
      // lookahead, it is too special and may lead us to an endless
      // loop in error recovery. */
      yyla.kind_ = symbol_kind::S_YYUNDEF;
      goto yyerrlab1;
    }

    /* If the proper action on seeing token YYLA.TYPE is to reduce or
       to detect an error, take that action.  */
    yyn += yyla.kind ();
    if (yyn < 0 || yylast_ < yyn || yycheck_[yyn] != yyla.kind ())
      {
        goto yydefault;
      }

    // Reduce or error.
    yyn = yytable_[yyn];
    if (yyn <= 0)
      {
        if (yy_table_value_is_error_ (yyn))
          goto yyerrlab;
        yyn = -yyn;
        goto yyreduce;
      }

    // Count tokens shifted since error; after three, turn off error status.
    if (yyerrstatus_)
      --yyerrstatus_;

    // Shift the lookahead token.
    yypush_ ("Shifting", state_type (yyn), YY_MOVE (yyla));
    goto yynewstate;


  /*-----------------------------------------------------------.
  | yydefault -- do the default action for the current state.  |
  `-----------------------------------------------------------*/
  yydefault:
    yyn = yydefact_[+yystack_[0].state];
    if (yyn == 0)
      goto yyerrlab;
    goto yyreduce;


  /*-----------------------------.
  | yyreduce -- do a reduction.  |
  `-----------------------------*/
  yyreduce:
    yylen = yyr2_[yyn];
    {
      stack_symbol_type yylhs;
      yylhs.state = yy_lr_goto_state_ (yystack_[yylen].state, yyr1_[yyn]);
      /* Variants are always initialized to an empty instance of the
         correct type. The default '$$ = $1' action is NOT applied
         when using variants.  */
      switch (yyr1_[yyn])
    {
      case symbol_kind::S_IDENTIFIER: // IDENTIFIER
        yylhs.value.emplace< std::string > ();
        break;

      case symbol_kind::S_type: // type
      case symbol_kind::S_unsized_type: // unsized_type
      case symbol_kind::S_array_dims_int: // array_dims_int
      case symbol_kind::S_array_dims_bool: // array_dims_bool
      case symbol_kind::S_unsized_int_array: // unsized_int_array
      case symbol_kind::S_unsized_bool_array: // unsized_bool_array
        yylhs.value.emplace< std::unique_ptr<ast::Annotation> > ();
        break;

      case symbol_kind::S_block: // block
        yylhs.value.emplace< std::unique_ptr<ast::Block> > ();
        break;

      case symbol_kind::S_arg: // arg
      case symbol_kind::S_decl_el: // decl_el
      case symbol_kind::S_unsized_decl_el: // unsized_decl_el
        yylhs.value.emplace< std::unique_ptr<ast::Decl> > ();
        break;

      case symbol_kind::S_opt_global_init: // opt_global_init
      case symbol_kind::S_global_literal: // global_literal
      case symbol_kind::S_expr: // expr
      case symbol_kind::S_literal: // literal
        yylhs.value.emplace< std::unique_ptr<ast::Expr> > ();
        break;

      case symbol_kind::S_function_call: // function_call
        yylhs.value.emplace< std::unique_ptr<ast::FunctionCall> > ();
        break;

      case symbol_kind::S_function_def: // function_def
        yylhs.value.emplace< std::unique_ptr<ast::FunctionDef> > ();
        break;

      case symbol_kind::S_global_decl: // global_decl
        yylhs.value.emplace< std::unique_ptr<ast::GlobalDecl> > ();
        break;

      case symbol_kind::S_eti_interface: // eti_interface
        yylhs.value.emplace< std::unique_ptr<ast::Interface> > ();
        break;

      case symbol_kind::S_lvalue: // lvalue
        yylhs.value.emplace< std::unique_ptr<ast::Lval> > ();
        break;

      case symbol_kind::S_method_interface: // method_interface
        yylhs.value.emplace< std::unique_ptr<ast::MethodDecl> > ();
        break;

      case symbol_kind::S_definition: // definition
      case symbol_kind::S_assign_lhs_el: // assign_lhs_el
        yylhs.value.emplace< std::unique_ptr<ast::Node> > ();
        break;

      case symbol_kind::S_eta_program: // eta_program
        yylhs.value.emplace< std::unique_ptr<ast::Program> > ();
        break;

      case symbol_kind::S_stmt: // stmt
      case symbol_kind::S_if_stmt: // if_stmt
      case symbol_kind::S_while_stmt: // while_stmt
      case symbol_kind::S_return_stmt: // return_stmt
      case symbol_kind::S_assignment_or_decl: // assignment_or_decl
        yylhs.value.emplace< std::unique_ptr<ast::Stmt> > ();
        break;

      case symbol_kind::S_return_types: // return_types
      case symbol_kind::S_type_list: // type_list
        yylhs.value.emplace< std::vector<std::unique_ptr<ast::Annotation>> > ();
        break;

      case symbol_kind::S_args: // args
      case symbol_kind::S_arg_list: // arg_list
        yylhs.value.emplace< std::vector<std::unique_ptr<ast::Decl>> > ();
        break;

      case symbol_kind::S_expr_list: // expr_list
      case symbol_kind::S_expr_args: // expr_args
      case symbol_kind::S_array_elements: // array_elements
        yylhs.value.emplace< std::vector<std::unique_ptr<ast::Expr>> > ();
        break;

      case symbol_kind::S_method_decl_list: // method_decl_list
        yylhs.value.emplace< std::vector<std::unique_ptr<ast::MethodDecl>> > ();
        break;

      case symbol_kind::S_definitions: // definitions
      case symbol_kind::S_assign_lhs_list: // assign_lhs_list
        yylhs.value.emplace< std::vector<std::unique_ptr<ast::Node>> > ();
        break;

      case symbol_kind::S_stmts: // stmts
      case symbol_kind::S_stmt_sequence: // stmt_sequence
        yylhs.value.emplace< std::vector<std::unique_ptr<ast::Stmt>> > ();
        break;

      case symbol_kind::S_use_list: // use_list
        yylhs.value.emplace< std::vector<std::unique_ptr<ast::Use>> > ();
        break;

      case symbol_kind::S_STRING: // STRING
        yylhs.value.emplace< std::vector<uint64_t> > ();
        break;

      case symbol_kind::S_INTEGER: // INTEGER
      case symbol_kind::S_CHAR: // CHAR
        yylhs.value.emplace< uint64_t > ();
        break;

      default:
        break;
    }


      // Default location.
      {
        stack_type::slice range (yystack_, yylen);
        YYLLOC_DEFAULT (yylhs.location, range, yylen);
        yyerror_range[1].location = yylhs.location;
      }

      // Perform the reduction.
      YY_REDUCE_PRINT (yyn);
#if YY_EXCEPTIONS
      try
#endif // YY_EXCEPTIONS
        {
          switch (yyn)
            {
  case 2: // input: ETA_START eta_program
#line 166 "/home/student/shared/src/lib/analyzers/parser.yy"
                              {
        ast_root = std::move(yystack_[0].value.as < std::unique_ptr<ast::Program> > ());
        interface_root = nullptr;
    }
#line 1483 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 3: // input: ETI_START eti_interface
#line 170 "/home/student/shared/src/lib/analyzers/parser.yy"
                              {
        ast_root = nullptr;
        interface_root = std::move(yystack_[0].value.as < std::unique_ptr<ast::Interface> > ());
    }
#line 1492 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 4: // eti_interface: method_decl_list
#line 180 "/home/student/shared/src/lib/analyzers/parser.yy"
                                 {
        yylhs.value.as < std::unique_ptr<ast::Interface> > () = std::make_unique<ast::Interface>(std::move(yystack_[0].value.as < std::vector<std::unique_ptr<ast::MethodDecl>> > ()));
        yylhs.value.as < std::unique_ptr<ast::Interface> > ()->loc = yylhs.location;
    }
#line 1501 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 5: // method_decl_list: method_interface
#line 186 "/home/student/shared/src/lib/analyzers/parser.yy"
                                    {
        yylhs.value.as < std::vector<std::unique_ptr<ast::MethodDecl>> > () = std::vector<std::unique_ptr<ast::MethodDecl>>();
        yylhs.value.as < std::vector<std::unique_ptr<ast::MethodDecl>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::MethodDecl> > ()));
    }
#line 1510 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 6: // method_decl_list: method_decl_list method_interface
#line 190 "/home/student/shared/src/lib/analyzers/parser.yy"
                                        {
        yylhs.value.as < std::vector<std::unique_ptr<ast::MethodDecl>> > () = std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::MethodDecl>> > ());
        yylhs.value.as < std::vector<std::unique_ptr<ast::MethodDecl>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::MethodDecl> > ()));
    }
#line 1519 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 7: // method_interface: IDENTIFIER LPAREN args RPAREN return_types opt_semicolon
#line 196 "/home/student/shared/src/lib/analyzers/parser.yy"
                                                                            {
        auto id = std::make_unique<ast::Id>(yystack_[5].value.as < std::string > ()); id->loc = yystack_[5].location;
        yylhs.value.as < std::unique_ptr<ast::MethodDecl> > () = std::make_unique<ast::MethodDecl>(std::move(id), std::move(yystack_[3].value.as < std::vector<std::unique_ptr<ast::Decl>> > ()), std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::Annotation>> > ()));
        yylhs.value.as < std::unique_ptr<ast::MethodDecl> > ()->loc = yylhs.location;
    }
#line 1529 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 8: // eta_program: use_list definitions
#line 207 "/home/student/shared/src/lib/analyzers/parser.yy"
                                   {
        std::vector<std::unique_ptr<ast::Node>> decls;
        for (auto& decl : yystack_[0].value.as < std::vector<std::unique_ptr<ast::Node>> > ()) {
            decls.push_back(std::move(decl));
        }
        yylhs.value.as < std::unique_ptr<ast::Program> > () = std::make_unique<ast::Program>(std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::Use>> > ()), std::move(decls));
        yylhs.value.as < std::unique_ptr<ast::Program> > ()->loc = yylhs.location;
    }
#line 1542 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 9: // use_list: %empty
#line 217 "/home/student/shared/src/lib/analyzers/parser.yy"
                       { yylhs.value.as < std::vector<std::unique_ptr<ast::Use>> > () = std::vector<std::unique_ptr<ast::Use>>(); }
#line 1548 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 10: // use_list: use_list USE IDENTIFIER opt_semicolon
#line 218 "/home/student/shared/src/lib/analyzers/parser.yy"
                                            { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Use>> > () = std::move(yystack_[3].value.as < std::vector<std::unique_ptr<ast::Use>> > ());
        auto id = std::make_unique<ast::Id>(yystack_[1].value.as < std::string > ()); id->loc = yystack_[1].location;
        auto use = std::make_unique<ast::Use>(std::move(id)); use->loc = yystack_[2].location;
        yylhs.value.as < std::vector<std::unique_ptr<ast::Use>> > ().push_back(std::move(use));
    }
#line 1559 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 11: // definitions: definition
#line 226 "/home/student/shared/src/lib/analyzers/parser.yy"
                         { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Node>> > () = std::vector<std::unique_ptr<ast::Node>>();
        yylhs.value.as < std::vector<std::unique_ptr<ast::Node>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Node> > ()));
    }
#line 1568 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 12: // definitions: definitions definition
#line 230 "/home/student/shared/src/lib/analyzers/parser.yy"
                             { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Node>> > () = std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::Node>> > ());
        yylhs.value.as < std::vector<std::unique_ptr<ast::Node>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Node> > ()));
    }
#line 1577 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 13: // definition: function_def
#line 236 "/home/student/shared/src/lib/analyzers/parser.yy"
                          { 
        yylhs.value.as < std::unique_ptr<ast::Node> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::FunctionDef> > ()); 
    }
#line 1585 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 14: // definition: global_decl
#line 239 "/home/student/shared/src/lib/analyzers/parser.yy"
                  { 
        yylhs.value.as < std::unique_ptr<ast::Node> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::GlobalDecl> > ()); 
    }
#line 1593 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 15: // function_def: IDENTIFIER LPAREN args RPAREN return_types block
#line 248 "/home/student/shared/src/lib/analyzers/parser.yy"
                                                                {
        auto id = std::make_unique<ast::Id>(yystack_[5].value.as < std::string > ()); id->loc = yystack_[5].location;
        yylhs.value.as < std::unique_ptr<ast::FunctionDef> > () = std::make_unique<ast::FunctionDef>(
            std::move(id), 
            std::move(yystack_[3].value.as < std::vector<std::unique_ptr<ast::Decl>> > ()), 
            std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::Annotation>> > ()), 
            std::move(yystack_[0].value.as < std::unique_ptr<ast::Block> > ())
        );
        yylhs.value.as < std::unique_ptr<ast::FunctionDef> > ()->loc = yylhs.location;
    }
#line 1608 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 16: // args: %empty
#line 260 "/home/student/shared/src/lib/analyzers/parser.yy"
                   { yylhs.value.as < std::vector<std::unique_ptr<ast::Decl>> > () = std::vector<std::unique_ptr<ast::Decl>>(); }
#line 1614 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 17: // args: arg_list
#line 261 "/home/student/shared/src/lib/analyzers/parser.yy"
                   { yylhs.value.as < std::vector<std::unique_ptr<ast::Decl>> > () = std::move(yystack_[0].value.as < std::vector<std::unique_ptr<ast::Decl>> > ()); }
#line 1620 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 18: // arg_list: arg
#line 264 "/home/student/shared/src/lib/analyzers/parser.yy"
               { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Decl>> > () = std::vector<std::unique_ptr<ast::Decl>>();
        yylhs.value.as < std::vector<std::unique_ptr<ast::Decl>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Decl> > ()));
    }
#line 1629 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 19: // arg_list: arg_list COMMA arg
#line 268 "/home/student/shared/src/lib/analyzers/parser.yy"
                         { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Decl>> > () = std::move(yystack_[2].value.as < std::vector<std::unique_ptr<ast::Decl>> > ());
        yylhs.value.as < std::vector<std::unique_ptr<ast::Decl>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Decl> > ()));
    }
#line 1638 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 20: // arg: IDENTIFIER COLON unsized_type
#line 274 "/home/student/shared/src/lib/analyzers/parser.yy"
                                    {
        auto id = std::make_unique<ast::Id>(yystack_[2].value.as < std::string > ()); id->loc = yystack_[2].location;
        yylhs.value.as < std::unique_ptr<ast::Decl> > () = std::make_unique<ast::Decl>(std::move(id), std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()));
        yylhs.value.as < std::unique_ptr<ast::Decl> > ()->loc = yylhs.location;
    }
#line 1648 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 21: // return_types: %empty
#line 281 "/home/student/shared/src/lib/analyzers/parser.yy"
                           { yylhs.value.as < std::vector<std::unique_ptr<ast::Annotation>> > () = std::vector<std::unique_ptr<ast::Annotation>>(); }
#line 1654 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 22: // return_types: COLON type_list
#line 282 "/home/student/shared/src/lib/analyzers/parser.yy"
                           { yylhs.value.as < std::vector<std::unique_ptr<ast::Annotation>> > () = std::move(yystack_[0].value.as < std::vector<std::unique_ptr<ast::Annotation>> > ()); }
#line 1660 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 23: // type_list: unsized_type
#line 285 "/home/student/shared/src/lib/analyzers/parser.yy"
                         { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Annotation>> > () = std::vector<std::unique_ptr<ast::Annotation>>();
        yylhs.value.as < std::vector<std::unique_ptr<ast::Annotation>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()));
    }
#line 1669 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 24: // type_list: type_list COMMA unsized_type
#line 289 "/home/student/shared/src/lib/analyzers/parser.yy"
                                   { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Annotation>> > () = std::move(yystack_[2].value.as < std::vector<std::unique_ptr<ast::Annotation>> > ());
        yylhs.value.as < std::vector<std::unique_ptr<ast::Annotation>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()));
    }
#line 1678 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 25: // global_decl: IDENTIFIER COLON unsized_type opt_global_init opt_semicolon
#line 299 "/home/student/shared/src/lib/analyzers/parser.yy"
                                                                          {
        std::optional<std::unique_ptr<ast::Expr>> init = std::nullopt;
        if (yystack_[1].value.as < std::unique_ptr<ast::Expr> > ()) init = std::move(yystack_[1].value.as < std::unique_ptr<ast::Expr> > ());
        auto id = std::make_unique<ast::Id>(yystack_[4].value.as < std::string > ()); id->loc = yystack_[4].location;
        yylhs.value.as < std::unique_ptr<ast::GlobalDecl> > () = std::make_unique<ast::GlobalDecl>(std::move(id), std::move(yystack_[2].value.as < std::unique_ptr<ast::Annotation> > ()), std::move(init));
        yylhs.value.as < std::unique_ptr<ast::GlobalDecl> > ()->loc = yylhs.location;
    }
#line 1690 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 26: // opt_global_init: %empty
#line 308 "/home/student/shared/src/lib/analyzers/parser.yy"
                               { yylhs.value.as < std::unique_ptr<ast::Expr> > () = nullptr; }
#line 1696 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 27: // opt_global_init: GETS global_literal
#line 309 "/home/student/shared/src/lib/analyzers/parser.yy"
                               { yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ()); }
#line 1702 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 28: // global_literal: INTEGER
#line 312 "/home/student/shared/src/lib/analyzers/parser.yy"
                         { yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::Num>(yystack_[0].value.as < uint64_t > ()); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location; }
#line 1708 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 29: // global_literal: TRUE
#line 313 "/home/student/shared/src/lib/analyzers/parser.yy"
              { yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::Bool>(true); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location; }
#line 1714 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 30: // global_literal: FALSE
#line 314 "/home/student/shared/src/lib/analyzers/parser.yy"
              { yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::Bool>(false); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location; }
#line 1720 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 31: // global_literal: CHAR
#line 315 "/home/student/shared/src/lib/analyzers/parser.yy"
              { yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::Char>(yystack_[0].value.as < uint64_t > ()); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location; }
#line 1726 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 32: // global_literal: MINUS INTEGER
#line 316 "/home/student/shared/src/lib/analyzers/parser.yy"
                                 {
        auto n = std::make_unique<ast::Num>(yystack_[0].value.as < uint64_t > ()); n->loc = yystack_[0].location;
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::UnaryExpr>(ast::UnOp::UMINUS, std::move(n));
        yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 1736 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 33: // block: LBRACE stmts RBRACE
#line 327 "/home/student/shared/src/lib/analyzers/parser.yy"
                            {
        yylhs.value.as < std::unique_ptr<ast::Block> > () = std::make_unique<ast::Block>(std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::Stmt>> > ()));
        yylhs.value.as < std::unique_ptr<ast::Block> > ()->loc = yylhs.location;
    }
#line 1745 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 34: // stmts: %empty
#line 333 "/home/student/shared/src/lib/analyzers/parser.yy"
                          { yylhs.value.as < std::vector<std::unique_ptr<ast::Stmt>> > () = std::vector<std::unique_ptr<ast::Stmt>>(); }
#line 1751 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 35: // stmts: stmt_sequence
#line 334 "/home/student/shared/src/lib/analyzers/parser.yy"
                          { yylhs.value.as < std::vector<std::unique_ptr<ast::Stmt>> > () = std::move(yystack_[0].value.as < std::vector<std::unique_ptr<ast::Stmt>> > ()); }
#line 1757 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 36: // stmts: stmt_sequence return_stmt
#line 335 "/home/student/shared/src/lib/analyzers/parser.yy"
                                { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Stmt>> > () = std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::Stmt>> > ());
        yylhs.value.as < std::vector<std::unique_ptr<ast::Stmt>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Stmt> > ()));
    }
#line 1766 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 37: // stmts: return_stmt
#line 339 "/home/student/shared/src/lib/analyzers/parser.yy"
                  { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Stmt>> > () = std::vector<std::unique_ptr<ast::Stmt>>();
        yylhs.value.as < std::vector<std::unique_ptr<ast::Stmt>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Stmt> > ()));
    }
#line 1775 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 38: // stmt_sequence: stmt
#line 345 "/home/student/shared/src/lib/analyzers/parser.yy"
                     { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Stmt>> > () = std::vector<std::unique_ptr<ast::Stmt>>();
        yylhs.value.as < std::vector<std::unique_ptr<ast::Stmt>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Stmt> > ()));
    }
#line 1784 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 39: // stmt_sequence: stmt_sequence stmt
#line 349 "/home/student/shared/src/lib/analyzers/parser.yy"
                         { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Stmt>> > () = std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::Stmt>> > ());
        yylhs.value.as < std::vector<std::unique_ptr<ast::Stmt>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Stmt> > ()));
    }
#line 1793 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 40: // stmt: assignment_or_decl
#line 355 "/home/student/shared/src/lib/analyzers/parser.yy"
                            { yylhs.value.as < std::unique_ptr<ast::Stmt> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::Stmt> > ()); }
#line 1799 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 41: // stmt: if_stmt
#line 356 "/home/student/shared/src/lib/analyzers/parser.yy"
                            { yylhs.value.as < std::unique_ptr<ast::Stmt> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::Stmt> > ()); }
#line 1805 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 42: // stmt: while_stmt
#line 357 "/home/student/shared/src/lib/analyzers/parser.yy"
                            { yylhs.value.as < std::unique_ptr<ast::Stmt> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::Stmt> > ()); }
#line 1811 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 43: // stmt: function_call opt_semicolon
#line 358 "/home/student/shared/src/lib/analyzers/parser.yy"
                                  {
        yylhs.value.as < std::unique_ptr<ast::Stmt> > () = std::make_unique<ast::CallStmt>(std::move(yystack_[1].value.as < std::unique_ptr<ast::FunctionCall> > ()));
        yylhs.value.as < std::unique_ptr<ast::Stmt> > ()->loc = yylhs.location;
    }
#line 1820 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 44: // stmt: block
#line 362 "/home/student/shared/src/lib/analyzers/parser.yy"
            { yylhs.value.as < std::unique_ptr<ast::Stmt> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::Block> > ()); }
#line 1826 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 45: // if_stmt: IF expr stmt
#line 367 "/home/student/shared/src/lib/analyzers/parser.yy"
                                               {
        yylhs.value.as < std::unique_ptr<ast::Stmt> > () = std::make_unique<ast::If>(std::move(yystack_[1].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Stmt> > ()), std::nullopt);
        yylhs.value.as < std::unique_ptr<ast::Stmt> > ()->loc = yylhs.location;
    }
#line 1835 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 46: // if_stmt: IF expr stmt ELSE stmt
#line 371 "/home/student/shared/src/lib/analyzers/parser.yy"
                             {
        std::optional<std::unique_ptr<ast::Stmt>> else_branch = std::move(yystack_[0].value.as < std::unique_ptr<ast::Stmt> > ());
        yylhs.value.as < std::unique_ptr<ast::Stmt> > () = std::make_unique<ast::If>(std::move(yystack_[3].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[2].value.as < std::unique_ptr<ast::Stmt> > ()), std::move(else_branch));
        yylhs.value.as < std::unique_ptr<ast::Stmt> > ()->loc = yylhs.location;
    }
#line 1845 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 47: // while_stmt: WHILE expr stmt
#line 378 "/home/student/shared/src/lib/analyzers/parser.yy"
                             {
        yylhs.value.as < std::unique_ptr<ast::Stmt> > () = std::make_unique<ast::While>(std::move(yystack_[1].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Stmt> > ()));
        yylhs.value.as < std::unique_ptr<ast::Stmt> > ()->loc = yylhs.location;
    }
#line 1854 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 48: // return_stmt: RETURN expr_list opt_semicolon
#line 384 "/home/student/shared/src/lib/analyzers/parser.yy"
                                             {
        yylhs.value.as < std::unique_ptr<ast::Stmt> > () = std::make_unique<ast::Return>(std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::Expr>> > ()));
        yylhs.value.as < std::unique_ptr<ast::Stmt> > ()->loc = yylhs.location;
    }
#line 1863 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 49: // return_stmt: RETURN opt_semicolon
#line 388 "/home/student/shared/src/lib/analyzers/parser.yy"
                           {
        yylhs.value.as < std::unique_ptr<ast::Stmt> > () = std::make_unique<ast::Return>(std::vector<std::unique_ptr<ast::Expr>>());
        yylhs.value.as < std::unique_ptr<ast::Stmt> > ()->loc = yylhs.location;
    }
#line 1872 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 50: // assignment_or_decl: assign_lhs_list GETS expr_list opt_semicolon
#line 398 "/home/student/shared/src/lib/analyzers/parser.yy"
                                                                  {
        yylhs.value.as < std::unique_ptr<ast::Stmt> > () = std::make_unique<ast::Assignment>(std::move(yystack_[3].value.as < std::vector<std::unique_ptr<ast::Node>> > ()), std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::Expr>> > ()));
        yylhs.value.as < std::unique_ptr<ast::Stmt> > ()->loc = yylhs.location;
    }
#line 1881 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 51: // assignment_or_decl: decl_el opt_semicolon
#line 402 "/home/student/shared/src/lib/analyzers/parser.yy"
                            {
        yylhs.value.as < std::unique_ptr<ast::Stmt> > () = std::move(yystack_[1].value.as < std::unique_ptr<ast::Decl> > ());
    }
#line 1889 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 52: // assign_lhs_list: assign_lhs_el
#line 407 "/home/student/shared/src/lib/analyzers/parser.yy"
                                {
        yylhs.value.as < std::vector<std::unique_ptr<ast::Node>> > () = std::vector<std::unique_ptr<ast::Node>>();
        yylhs.value.as < std::vector<std::unique_ptr<ast::Node>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Node> > ()));
    }
#line 1898 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 53: // assign_lhs_list: assign_lhs_list COMMA assign_lhs_el
#line 411 "/home/student/shared/src/lib/analyzers/parser.yy"
                                          {
        yylhs.value.as < std::vector<std::unique_ptr<ast::Node>> > () = std::move(yystack_[2].value.as < std::vector<std::unique_ptr<ast::Node>> > ());
        yylhs.value.as < std::vector<std::unique_ptr<ast::Node>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Node> > ()));
    }
#line 1907 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 54: // assign_lhs_el: lvalue
#line 417 "/home/student/shared/src/lib/analyzers/parser.yy"
                       {
        // Implicitly upcast ast::Lval -> ast::Node
        yylhs.value.as < std::unique_ptr<ast::Node> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::Lval> > ());
    }
#line 1916 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 55: // assign_lhs_el: unsized_decl_el
#line 421 "/home/student/shared/src/lib/analyzers/parser.yy"
                      {
        // Implicitly upcast ast::Decl -> ast::Node
        yylhs.value.as < std::unique_ptr<ast::Node> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::Decl> > ());
    }
#line 1925 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 56: // decl_el: IDENTIFIER COLON type
#line 427 "/home/student/shared/src/lib/analyzers/parser.yy"
                                {
        auto id = std::make_unique<ast::Id>(yystack_[2].value.as < std::string > ()); id->loc = yystack_[2].location;
        yylhs.value.as < std::unique_ptr<ast::Decl> > () = std::make_unique<ast::Decl>(std::move(id), std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()));
        yylhs.value.as < std::unique_ptr<ast::Decl> > ()->loc = yylhs.location;
    }
#line 1935 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 57: // unsized_decl_el: IDENTIFIER COLON unsized_type
#line 434 "/home/student/shared/src/lib/analyzers/parser.yy"
                                                {
        auto id = std::make_unique<ast::Id>(yystack_[2].value.as < std::string > ()); id->loc = yystack_[2].location;
        yylhs.value.as < std::unique_ptr<ast::Decl> > () = std::make_unique<ast::Decl>(std::move(id), std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()));
        yylhs.value.as < std::unique_ptr<ast::Decl> > ()->loc = yylhs.location;
    }
#line 1945 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 58: // lvalue: IDENTIFIER
#line 441 "/home/student/shared/src/lib/analyzers/parser.yy"
                    {
        auto id = std::make_unique<ast::Id>(yystack_[0].value.as < std::string > ()); id->loc = yystack_[0].location;
        yylhs.value.as < std::unique_ptr<ast::Lval> > () = std::make_unique<ast::IdLval>(std::move(id));
        yylhs.value.as < std::unique_ptr<ast::Lval> > ()->loc = yylhs.location;
    }
#line 1955 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 59: // lvalue: lvalue LBRACKET expr RBRACKET
#line 446 "/home/student/shared/src/lib/analyzers/parser.yy"
                                    {
        yylhs.value.as < std::unique_ptr<ast::Lval> > () = std::make_unique<ast::SubscriptLval>(std::move(yystack_[3].value.as < std::unique_ptr<ast::Lval> > ()), std::move(yystack_[1].value.as < std::unique_ptr<ast::Expr> > ()), std::nullopt);
        yylhs.value.as < std::unique_ptr<ast::Lval> > ()->loc = yylhs.location;
    }
#line 1964 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 60: // lvalue: function_call LBRACKET expr RBRACKET
#line 450 "/home/student/shared/src/lib/analyzers/parser.yy"
                                           {
        yylhs.value.as < std::unique_ptr<ast::Lval> > () = std::make_unique<ast::SubscriptLval>(std::move(yystack_[3].value.as < std::unique_ptr<ast::FunctionCall> > ()), std::move(yystack_[1].value.as < std::unique_ptr<ast::Expr> > ()), std::nullopt);
        yylhs.value.as < std::unique_ptr<ast::Lval> > ()->loc = yylhs.location;
    }
#line 1973 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 61: // lvalue: UNDERSCORE
#line 454 "/home/student/shared/src/lib/analyzers/parser.yy"
                 {
        auto id = std::make_unique<ast::Id>("_"); id->loc = yystack_[0].location;
        yylhs.value.as < std::unique_ptr<ast::Lval> > () = std::make_unique<ast::IdLval>(std::move(id));
        yylhs.value.as < std::unique_ptr<ast::Lval> > ()->loc = yylhs.location;
    }
#line 1983 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 62: // expr: literal
#line 465 "/home/student/shared/src/lib/analyzers/parser.yy"
               { yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ()); }
#line 1989 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 63: // expr: IDENTIFIER
#line 466 "/home/student/shared/src/lib/analyzers/parser.yy"
                 { 
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::Id>(yystack_[0].value.as < std::string > ()); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 1997 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 64: // expr: function_call
#line 469 "/home/student/shared/src/lib/analyzers/parser.yy"
                    { 
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::FunctionCall> > ());
    }
#line 2005 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 65: // expr: expr LBRACKET expr RBRACKET
#line 472 "/home/student/shared/src/lib/analyzers/parser.yy"
                                  {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::SubscriptExpr>(std::move(yystack_[3].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[1].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2013 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 66: // expr: expr PLUS expr
#line 475 "/home/student/shared/src/lib/analyzers/parser.yy"
                     {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::PLUS, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2021 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 67: // expr: expr MINUS expr
#line 478 "/home/student/shared/src/lib/analyzers/parser.yy"
                      {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::MINUS, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2029 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 68: // expr: expr TIMES expr
#line 481 "/home/student/shared/src/lib/analyzers/parser.yy"
                      {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::TIMES, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2037 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 69: // expr: expr HIGH_MULT expr
#line 484 "/home/student/shared/src/lib/analyzers/parser.yy"
                          {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::HIGH_MULT, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2045 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 70: // expr: expr DIV expr
#line 487 "/home/student/shared/src/lib/analyzers/parser.yy"
                    {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::DIV, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2053 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 71: // expr: expr MOD expr
#line 490 "/home/student/shared/src/lib/analyzers/parser.yy"
                    {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::MOD, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2061 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 72: // expr: expr EQ expr
#line 493 "/home/student/shared/src/lib/analyzers/parser.yy"
                   {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::EQ, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2069 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 73: // expr: expr NEQ expr
#line 496 "/home/student/shared/src/lib/analyzers/parser.yy"
                    {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::NEQ, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2077 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 74: // expr: expr LT expr
#line 499 "/home/student/shared/src/lib/analyzers/parser.yy"
                   {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::LT, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2085 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 75: // expr: expr LEQ expr
#line 502 "/home/student/shared/src/lib/analyzers/parser.yy"
                    {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::LEQ, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2093 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 76: // expr: expr GEQ expr
#line 505 "/home/student/shared/src/lib/analyzers/parser.yy"
                    {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::GEQ, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2101 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 77: // expr: expr GT expr
#line 508 "/home/student/shared/src/lib/analyzers/parser.yy"
                   {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::GT, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2109 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 78: // expr: expr AND expr
#line 511 "/home/student/shared/src/lib/analyzers/parser.yy"
                    {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::AND, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2117 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 79: // expr: expr OR expr
#line 514 "/home/student/shared/src/lib/analyzers/parser.yy"
                   {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::BinaryExpr>(ast::BinOp::OR, std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()), std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2125 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 80: // expr: MINUS expr
#line 517 "/home/student/shared/src/lib/analyzers/parser.yy"
                              {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::UnaryExpr>(ast::UnOp::UMINUS, std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2133 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 81: // expr: NOT expr
#line 520 "/home/student/shared/src/lib/analyzers/parser.yy"
               {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::UnaryExpr>(ast::UnOp::NOT, std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2141 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 82: // expr: LENGTH LPAREN expr RPAREN
#line 523 "/home/student/shared/src/lib/analyzers/parser.yy"
                                {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::UnaryExpr>(ast::UnOp::LENGTH, std::move(yystack_[1].value.as < std::unique_ptr<ast::Expr> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2149 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 83: // expr: LBRACE array_elements RBRACE
#line 526 "/home/student/shared/src/lib/analyzers/parser.yy"
                                   {
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::Array>(std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::Expr>> > ())); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location;
    }
#line 2157 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 84: // expr: LPAREN expr RPAREN
#line 529 "/home/student/shared/src/lib/analyzers/parser.yy"
                         { 
        yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::move(yystack_[1].value.as < std::unique_ptr<ast::Expr> > ()); 
    }
#line 2165 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 85: // function_call: IDENTIFIER LPAREN expr_args RPAREN
#line 534 "/home/student/shared/src/lib/analyzers/parser.yy"
                                                   {
        auto id = std::make_unique<ast::Id>(yystack_[3].value.as < std::string > ()); id->loc = yystack_[3].location;
        yylhs.value.as < std::unique_ptr<ast::FunctionCall> > () = std::make_unique<ast::FunctionCall>(std::move(id), std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::Expr>> > ()));
        yylhs.value.as < std::unique_ptr<ast::FunctionCall> > ()->loc = yylhs.location;
    }
#line 2175 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 86: // expr_list: expr
#line 541 "/home/student/shared/src/lib/analyzers/parser.yy"
                 { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Expr>> > () = std::vector<std::unique_ptr<ast::Expr>>();
        yylhs.value.as < std::vector<std::unique_ptr<ast::Expr>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ()));
    }
#line 2184 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 87: // expr_list: expr_list COMMA expr
#line 545 "/home/student/shared/src/lib/analyzers/parser.yy"
                           { 
        yylhs.value.as < std::vector<std::unique_ptr<ast::Expr>> > () = std::move(yystack_[2].value.as < std::vector<std::unique_ptr<ast::Expr>> > ());
        yylhs.value.as < std::vector<std::unique_ptr<ast::Expr>> > ().push_back(std::move(yystack_[0].value.as < std::unique_ptr<ast::Expr> > ()));
    }
#line 2193 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 88: // expr_args: %empty
#line 551 "/home/student/shared/src/lib/analyzers/parser.yy"
                        { yylhs.value.as < std::vector<std::unique_ptr<ast::Expr>> > () = std::vector<std::unique_ptr<ast::Expr>>(); }
#line 2199 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 89: // expr_args: expr_list
#line 552 "/home/student/shared/src/lib/analyzers/parser.yy"
                        { yylhs.value.as < std::vector<std::unique_ptr<ast::Expr>> > () = std::move(yystack_[0].value.as < std::vector<std::unique_ptr<ast::Expr>> > ()); }
#line 2205 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 90: // array_elements: %empty
#line 555 "/home/student/shared/src/lib/analyzers/parser.yy"
                             { yylhs.value.as < std::vector<std::unique_ptr<ast::Expr>> > () = std::vector<std::unique_ptr<ast::Expr>>(); }
#line 2211 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 91: // array_elements: expr_list opt_comma
#line 556 "/home/student/shared/src/lib/analyzers/parser.yy"
                             { yylhs.value.as < std::vector<std::unique_ptr<ast::Expr>> > () = std::move(yystack_[1].value.as < std::vector<std::unique_ptr<ast::Expr>> > ()); }
#line 2217 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 92: // type: INT array_dims_int
#line 563 "/home/student/shared/src/lib/analyzers/parser.yy"
                          { yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()); }
#line 2223 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 93: // type: BOOL array_dims_bool
#line 564 "/home/student/shared/src/lib/analyzers/parser.yy"
                           { yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()); }
#line 2229 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 94: // unsized_type: INT unsized_int_array
#line 567 "/home/student/shared/src/lib/analyzers/parser.yy"
                                     { yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()); }
#line 2235 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 95: // unsized_type: BOOL unsized_bool_array
#line 568 "/home/student/shared/src/lib/analyzers/parser.yy"
                              { yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()); }
#line 2241 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 96: // array_dims_int: LBRACKET RBRACKET unsized_int_array
#line 571 "/home/student/shared/src/lib/analyzers/parser.yy"
                                                     {
        yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::make_unique<ast::ArrayAnnotation>(std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()), std::nullopt);
    }
#line 2249 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 97: // array_dims_int: LBRACKET expr RBRACKET array_dims_int
#line 574 "/home/student/shared/src/lib/analyzers/parser.yy"
                                            {
        yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::make_unique<ast::ArrayAnnotation>(std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()), std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()));
    }
#line 2257 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 98: // array_dims_int: %empty
#line 577 "/home/student/shared/src/lib/analyzers/parser.yy"
                  { yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::make_unique<ast::IntAnnotation>(); }
#line 2263 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 99: // array_dims_bool: LBRACKET RBRACKET unsized_bool_array
#line 580 "/home/student/shared/src/lib/analyzers/parser.yy"
                                                       {
        yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::make_unique<ast::ArrayAnnotation>(std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()), std::nullopt);
    }
#line 2271 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 100: // array_dims_bool: LBRACKET expr RBRACKET array_dims_bool
#line 583 "/home/student/shared/src/lib/analyzers/parser.yy"
                                             {
        yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::make_unique<ast::ArrayAnnotation>(std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()), std::move(yystack_[2].value.as < std::unique_ptr<ast::Expr> > ()));
    }
#line 2279 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 101: // array_dims_bool: %empty
#line 586 "/home/student/shared/src/lib/analyzers/parser.yy"
                  { yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::make_unique<ast::BoolAnnotation>(); }
#line 2285 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 102: // unsized_int_array: LBRACKET RBRACKET unsized_int_array
#line 589 "/home/student/shared/src/lib/analyzers/parser.yy"
                                                        {
        yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::make_unique<ast::ArrayAnnotation>(std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()), std::nullopt);
    }
#line 2293 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 103: // unsized_int_array: %empty
#line 592 "/home/student/shared/src/lib/analyzers/parser.yy"
                  { yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::make_unique<ast::IntAnnotation>(); }
#line 2299 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 104: // unsized_bool_array: LBRACKET RBRACKET unsized_bool_array
#line 595 "/home/student/shared/src/lib/analyzers/parser.yy"
                                                          {
        yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::make_unique<ast::ArrayAnnotation>(std::move(yystack_[0].value.as < std::unique_ptr<ast::Annotation> > ()), std::nullopt);
    }
#line 2307 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 105: // unsized_bool_array: %empty
#line 598 "/home/student/shared/src/lib/analyzers/parser.yy"
                  { yylhs.value.as < std::unique_ptr<ast::Annotation> > () = std::make_unique<ast::BoolAnnotation>(); }
#line 2313 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 106: // literal: INTEGER
#line 602 "/home/student/shared/src/lib/analyzers/parser.yy"
                  { yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::Num>(yystack_[0].value.as < uint64_t > ()); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location; }
#line 2319 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 107: // literal: TRUE
#line 603 "/home/student/shared/src/lib/analyzers/parser.yy"
              { yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::Bool>(true); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location; }
#line 2325 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 108: // literal: FALSE
#line 604 "/home/student/shared/src/lib/analyzers/parser.yy"
              { yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::Bool>(false); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location; }
#line 2331 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 109: // literal: CHAR
#line 605 "/home/student/shared/src/lib/analyzers/parser.yy"
              { yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::Char>(yystack_[0].value.as < uint64_t > ()); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location; }
#line 2337 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 110: // literal: STRING
#line 606 "/home/student/shared/src/lib/analyzers/parser.yy"
              { yylhs.value.as < std::unique_ptr<ast::Expr> > () = std::make_unique<ast::Str>(yystack_[0].value.as < std::vector<uint64_t> > ()); yylhs.value.as < std::unique_ptr<ast::Expr> > ()->loc = yylhs.location; }
#line 2343 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 111: // opt_semicolon: %empty
#line 609 "/home/student/shared/src/lib/analyzers/parser.yy"
                            {}
#line 2349 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 112: // opt_semicolon: SEMICOLON
#line 610 "/home/student/shared/src/lib/analyzers/parser.yy"
                {}
#line 2355 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 113: // opt_comma: %empty
#line 612 "/home/student/shared/src/lib/analyzers/parser.yy"
                        {}
#line 2361 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;

  case 114: // opt_comma: COMMA
#line 613 "/home/student/shared/src/lib/analyzers/parser.yy"
            {}
#line 2367 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"
    break;


#line 2371 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"

            default:
              break;
            }
        }
#if YY_EXCEPTIONS
      catch (const syntax_error& yyexc)
        {
          YYCDEBUG << "Caught exception: " << yyexc.what() << '\n';
          error (yyexc);
          YYERROR;
        }
#endif // YY_EXCEPTIONS
      YY_SYMBOL_PRINT ("-> $$ =", yylhs);
      yypop_ (yylen);
      yylen = 0;

      // Shift the result of the reduction.
      yypush_ (YY_NULLPTR, YY_MOVE (yylhs));
    }
    goto yynewstate;


  /*--------------------------------------.
  | yyerrlab -- here on detecting error.  |
  `--------------------------------------*/
  yyerrlab:
    // If not already recovering from an error, report this error.
    if (!yyerrstatus_)
      {
        ++yynerrs_;
        context yyctx (*this, yyla);
        report_syntax_error (yyctx);
      }


    yyerror_range[1].location = yyla.location;
    if (yyerrstatus_ == 3)
      {
        /* If just tried and failed to reuse lookahead token after an
           error, discard it.  */

        // Return failure if at end of input.
        if (yyla.kind () == symbol_kind::S_YYEOF)
          YYABORT;
        else if (!yyla.empty ())
          {
            yy_destroy_ ("Error: discarding", yyla);
            yyla.clear ();
          }
      }

    // Else will try to reuse lookahead token after shifting the error token.
    goto yyerrlab1;


  /*---------------------------------------------------.
  | yyerrorlab -- error raised explicitly by YYERROR.  |
  `---------------------------------------------------*/
  yyerrorlab:
    /* Pacify compilers when the user code never invokes YYERROR and
       the label yyerrorlab therefore never appears in user code.  */
    if (false)
      YYERROR;

    /* Do not reclaim the symbols of the rule whose action triggered
       this YYERROR.  */
    yypop_ (yylen);
    yylen = 0;
    YY_STACK_PRINT ();
    goto yyerrlab1;


  /*-------------------------------------------------------------.
  | yyerrlab1 -- common code for both syntax error and YYERROR.  |
  `-------------------------------------------------------------*/
  yyerrlab1:
    yyerrstatus_ = 3;   // Each real token shifted decrements this.
    // Pop stack until we find a state that shifts the error token.
    for (;;)
      {
        yyn = yypact_[+yystack_[0].state];
        if (!yy_pact_value_is_default_ (yyn))
          {
            yyn += symbol_kind::S_YYerror;
            if (0 <= yyn && yyn <= yylast_
                && yycheck_[yyn] == symbol_kind::S_YYerror)
              {
                yyn = yytable_[yyn];
                if (0 < yyn)
                  break;
              }
          }

        // Pop the current state because it cannot handle the error token.
        if (yystack_.size () == 1)
          YYABORT;

        yyerror_range[1].location = yystack_[0].location;
        yy_destroy_ ("Error: popping", yystack_[0]);
        yypop_ ();
        YY_STACK_PRINT ();
      }
    {
      stack_symbol_type error_token;

      yyerror_range[2].location = yyla.location;
      YYLLOC_DEFAULT (error_token.location, yyerror_range, 2);

      // Shift the error token.
      error_token.state = state_type (yyn);
      yypush_ ("Shifting", YY_MOVE (error_token));
    }
    goto yynewstate;


  /*-------------------------------------.
  | yyacceptlab -- YYACCEPT comes here.  |
  `-------------------------------------*/
  yyacceptlab:
    yyresult = 0;
    goto yyreturn;


  /*-----------------------------------.
  | yyabortlab -- YYABORT comes here.  |
  `-----------------------------------*/
  yyabortlab:
    yyresult = 1;
    goto yyreturn;


  /*-----------------------------------------------------.
  | yyreturn -- parsing is finished, return the result.  |
  `-----------------------------------------------------*/
  yyreturn:
    if (!yyla.empty ())
      yy_destroy_ ("Cleanup: discarding lookahead", yyla);

    /* Do not reclaim the symbols of the rule whose action triggered
       this YYABORT or YYACCEPT.  */
    yypop_ (yylen);
    YY_STACK_PRINT ();
    while (1 < yystack_.size ())
      {
        yy_destroy_ ("Cleanup: popping", yystack_[0]);
        yypop_ ();
      }

    return yyresult;
  }
#if YY_EXCEPTIONS
    catch (...)
      {
        YYCDEBUG << "Exception caught: cleaning lookahead and stack\n";
        // Do not try to display the values of the reclaimed symbols,
        // as their printers might throw an exception.
        if (!yyla.empty ())
          yy_destroy_ (YY_NULLPTR, yyla);

        while (1 < yystack_.size ())
          {
            yy_destroy_ (YY_NULLPTR, yystack_[0]);
            yypop_ ();
          }
        throw;
      }
#endif // YY_EXCEPTIONS
  }

  void
  BisonParser::error (const syntax_error& yyexc)
  {
    error (yyexc.location, yyexc.what ());
  }

  const char *
  BisonParser::symbol_name (symbol_kind_type yysymbol)
  {
    static const char *const yy_sname[] =
    {
    "end of file", "error", "invalid token", "INTEGER", "IDENTIFIER",
  "CHAR", "STRING", "ETA_START", "ETI_START", "INT", "BOOL", "TRUE",
  "FALSE", "IF", "ELSE", "WHILE", "RETURN", "USE", "LENGTH", "PLUS",
  "MINUS", "TIMES", "HIGH_MULT", "DIV", "MOD", "EQ", "NEQ", "LT", "LEQ",
  "GEQ", "GT", "AND", "OR", "NOT", "GETS", "LPAREN", "RPAREN", "LBRACE",
  "RBRACE", "LBRACKET", "RBRACKET", "COMMA", "COLON", "SEMICOLON",
  "UNDERSCORE", "UMINUS", "lower_than_else", "$accept", "input",
  "eti_interface", "method_decl_list", "method_interface", "eta_program",
  "use_list", "definitions", "definition", "function_def", "args",
  "arg_list", "arg", "return_types", "type_list", "global_decl",
  "opt_global_init", "global_literal", "block", "stmts", "stmt_sequence",
  "stmt", "if_stmt", "while_stmt", "return_stmt", "assignment_or_decl",
  "assign_lhs_list", "assign_lhs_el", "decl_el", "unsized_decl_el",
  "lvalue", "expr", "function_call", "expr_list", "expr_args",
  "array_elements", "type", "unsized_type", "array_dims_int",
  "array_dims_bool", "unsized_int_array", "unsized_bool_array", "literal",
  "opt_semicolon", "opt_comma", YY_NULLPTR
    };
    return yy_sname[yysymbol];
  }



  // BisonParser::context.
  BisonParser::context::context (const BisonParser& yyparser, const symbol_type& yyla)
    : yyparser_ (yyparser)
    , yyla_ (yyla)
  {}

  int
  BisonParser::context::expected_tokens (symbol_kind_type yyarg[], int yyargn) const
  {
    // Actual number of expected tokens
    int yycount = 0;

    const int yyn = yypact_[+yyparser_.yystack_[0].state];
    if (!yy_pact_value_is_default_ (yyn))
      {
        /* Start YYX at -YYN if negative to avoid negative indexes in
           YYCHECK.  In other words, skip the first -YYN actions for
           this state because they are default actions.  */
        const int yyxbegin = yyn < 0 ? -yyn : 0;
        // Stay within bounds of both yycheck and yytname.
        const int yychecklim = yylast_ - yyn + 1;
        const int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
        for (int yyx = yyxbegin; yyx < yyxend; ++yyx)
          if (yycheck_[yyx + yyn] == yyx && yyx != symbol_kind::S_YYerror
              && !yy_table_value_is_error_ (yytable_[yyx + yyn]))
            {
              if (!yyarg)
                ++yycount;
              else if (yycount == yyargn)
                return 0;
              else
                yyarg[yycount++] = YY_CAST (symbol_kind_type, yyx);
            }
      }

    if (yyarg && yycount == 0 && 0 < yyargn)
      yyarg[0] = symbol_kind::S_YYEMPTY;
    return yycount;
  }








  const signed char BisonParser::yypact_ninf_ = -80;

  const signed char BisonParser::yytable_ninf_ = -106;

  const short
  BisonParser::yypact_[] =
  {
      31,   -80,     6,    13,   -80,     5,   -19,   -80,     6,   -80,
     -80,    -7,    22,    57,   -80,   -80,   -80,    74,   -80,    74,
      32,    49,   -80,    -6,    62,    68,   -80,    77,    81,    85,
      94,   -80,   -80,    32,    91,    74,    91,    97,   -80,    99,
     -80,   111,    49,   -80,    32,    49,   -80,   104,    81,    85,
     -80,   -80,   -80,   -80,   131,   -80,   -80,   101,   -80,   -80,
       8,   -80,   -80,   -80,   -80,    32,    12,   270,   270,    82,
     -80,   -80,   105,     8,   -80,   -80,   -80,   -80,   -80,    21,
     -80,    49,   -80,   106,   -28,   -80,   270,   117,   -80,   109,
     -80,   -80,   -80,   -80,   112,   270,   270,   270,   270,   136,
     -80,   -80,   136,   441,   -16,   -80,   -80,   -80,   -80,   270,
       2,   -80,   270,   270,   -80,   107,   110,    19,    67,   -80,
     -80,   270,   114,   114,   399,   113,   138,   270,   270,   270,
     270,   270,   270,   270,   270,   270,   270,   270,   270,   270,
     270,   270,   160,   -80,   270,   -80,   -16,    55,   -80,   140,
     289,   311,   -80,   166,   -80,   184,   -80,   420,   -80,   270,
     -80,   -80,    60,    60,   114,   114,   114,   114,   496,   496,
     190,   190,   190,   190,   483,   462,   333,    92,   441,   -80,
      32,   -80,   -80,    81,   355,    85,   377,   -80,   -80,   -80,
      69,   142,    70,   143,   222,   -80,   232,   -80,    81,    85,
     -80,   -80
  };

  const signed char
  BisonParser::yydefact_[] =
  {
       0,     9,     0,     0,     2,     0,     0,     3,     4,     5,
       1,     0,     0,     8,    11,    13,    14,    16,     6,    16,
       0,   111,    12,     0,     0,    17,    18,     0,   103,   105,
      26,   112,    10,     0,    21,     0,    21,     0,    94,     0,
      95,     0,   111,    20,     0,   111,    19,     0,   103,   105,
      28,    31,    29,    30,     0,    27,    25,    22,    23,     7,
      34,    15,   102,   104,    32,     0,    58,     0,     0,   111,
      61,    44,     0,    35,    38,    41,    42,    37,    40,     0,
      52,   111,    55,    54,   111,    24,    88,     0,   106,    63,
     109,   110,   107,   108,     0,     0,     0,     0,    90,     0,
      64,    62,     0,    86,   111,    49,    33,    39,    36,     0,
       0,    51,     0,     0,    43,    89,     0,    98,   101,    56,
      57,     0,    80,    81,     0,   113,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    45,    47,     0,    48,   111,    58,    53,     0,
       0,     0,    85,     0,    92,     0,    93,     0,    84,   114,
      91,    83,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,     0,     0,    87,    50,
       0,    59,    60,   103,     0,   105,     0,    82,    65,    46,
      96,    98,    99,   101,     0,    97,     0,   100,   103,   105,
      96,    99
  };

  const short
  BisonParser::yypgoto_[] =
  {
     -80,   -80,   -80,   -80,   175,   -80,   -80,   -80,   172,   -80,
     173,   -80,   156,   157,   -80,   -80,   -80,   -80,   147,   -80,
     -80,   -65,   -80,   -80,   124,   -80,   -80,    88,   -80,   -80,
     -80,   -64,   -59,   -79,   -80,   -80,   -80,   -15,     9,    14,
     -48,   -47,   -80,   -25,   -80
  };

  const unsigned char
  BisonParser::yydefgoto_[] =
  {
       0,     3,     7,     8,     9,     4,     5,    13,    14,    15,
      24,    25,    26,    45,    57,    16,    42,    55,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,   103,   100,   104,   116,   126,   119,   120,   154,   156,
      38,    40,   101,    32,   160
  };

  const short
  BisonParser::yytable_[] =
  {
      62,    84,    63,    99,   102,    30,   147,   115,   107,    11,
       6,   113,    66,    10,    84,    31,    17,    56,    43,   125,
      59,    67,    12,    68,    69,   144,    21,    31,    19,    58,
     146,   122,   123,   124,   142,    20,    33,   143,     1,     2,
      84,    28,    29,    84,   105,    60,    70,    86,   150,   151,
      85,   149,    70,  -103,    87,   109,   111,   157,   153,   114,
    -103,    11,   110,   162,   163,   164,   165,   166,   167,   168,
     169,   170,   171,   172,   173,   174,   175,   176,    23,   145,
     178,   129,   130,   131,   132,    88,    89,    90,    91,   184,
      86,   186,    31,    92,    93,   178,    66,   180,    34,   141,
      94,  -105,    95,  -102,  -104,    67,   155,    68,  -105,    35,
    -102,  -104,   189,    36,    50,    96,    51,    97,    84,    98,
      37,   179,    52,    53,    39,    31,   117,   118,    41,    60,
     184,    54,   186,    44,    64,   190,    70,    48,   192,    49,
      66,    60,    65,   106,    86,   112,   152,   121,   144,    67,
     200,    68,   201,   141,   159,   127,   128,   129,   130,   131,
     132,   133,   134,   135,   136,   137,   138,   139,   140,    88,
      89,    90,    91,    60,   177,   141,   161,    92,    93,   113,
      70,   194,   196,    18,    94,    22,    95,    88,    89,    90,
      91,    46,    27,    47,    61,    92,    93,   108,   148,    96,
     195,    97,    94,    98,    95,     0,   183,   197,     0,   127,
     128,   129,   130,   131,   132,     0,     0,    96,     0,    97,
       0,    98,     0,     0,   185,    88,    89,    90,    91,   141,
       0,     0,     0,    92,    93,    88,    89,    90,    91,     0,
      94,     0,    95,    92,    93,     0,     0,     0,     0,     0,
      94,     0,    95,     0,     0,    96,     0,    97,     0,    98,
       0,     0,   198,     0,     0,    96,     0,    97,     0,    98,
       0,     0,   199,    88,    89,    90,    91,     0,     0,     0,
       0,    92,    93,     0,     0,     0,     0,     0,    94,     0,
      95,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    96,     0,    97,     0,    98,   127,   128,
     129,   130,   131,   132,   133,   134,   135,   136,   137,   138,
     139,   140,     0,     0,     0,     0,     0,     0,   141,   181,
     127,   128,   129,   130,   131,   132,   133,   134,   135,   136,
     137,   138,   139,   140,     0,     0,     0,     0,     0,     0,
     141,   182,   127,   128,   129,   130,   131,   132,   133,   134,
     135,   136,   137,   138,   139,   140,     0,     0,     0,     0,
       0,     0,   141,   188,   127,   128,   129,   130,   131,   132,
     133,   134,   135,   136,   137,   138,   139,   140,     0,     0,
       0,     0,     0,     0,   141,   191,   127,   128,   129,   130,
     131,   132,   133,   134,   135,   136,   137,   138,   139,   140,
       0,     0,     0,     0,     0,     0,   141,   193,   127,   128,
     129,   130,   131,   132,   133,   134,   135,   136,   137,   138,
     139,   140,     0,     0,     0,   158,     0,     0,   141,   127,
     128,   129,   130,   131,   132,   133,   134,   135,   136,   137,
     138,   139,   140,     0,     0,     0,   187,     0,     0,   141,
     127,   128,   129,   130,   131,   132,   133,   134,   135,   136,
     137,   138,   139,   140,     0,     0,     0,     0,     0,     0,
     141,   127,   128,   129,   130,   131,   132,   133,   134,   135,
     136,   137,   138,   139,     0,     0,     0,     0,     0,     0,
       0,   141,   127,   128,   129,   130,   131,   132,   133,   134,
     135,   136,   137,   138,     0,   127,   128,   129,   130,   131,
     132,     0,   141,   135,   136,   137,   138,     0,     0,     0,
       0,     0,     0,     0,     0,   141
  };

  const short
  BisonParser::yycheck_[] =
  {
      48,    60,    49,    67,    68,    20,     4,    86,    73,     4,
       4,    39,     4,     0,    73,    43,    35,    42,    33,    98,
      45,    13,    17,    15,    16,    41,     4,    43,    35,    44,
     109,    95,    96,    97,    99,    42,    42,   102,     7,     8,
      99,     9,    10,   102,    69,    37,    44,    35,   112,   113,
      65,   110,    44,    34,    42,    34,    81,   121,    39,    84,
      41,     4,    41,   127,   128,   129,   130,   131,   132,   133,
     134,   135,   136,   137,   138,   139,   140,   141,     4,   104,
     144,    21,    22,    23,    24,     3,     4,     5,     6,   153,
      35,   155,    43,    11,    12,   159,     4,    42,    36,    39,
      18,    34,    20,    34,    34,    13,    39,    15,    41,    41,
      41,    41,   177,    36,     3,    33,     5,    35,   177,    37,
      39,   146,    11,    12,    39,    43,     9,    10,    34,    37,
     194,    20,   196,    42,     3,   183,    44,    40,   185,    40,
       4,    37,    41,    38,    35,    39,    36,    35,    41,    13,
     198,    15,   199,    39,    41,    19,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,     3,
       4,     5,     6,    37,    14,    39,    38,    11,    12,    39,
      44,    39,    39,     8,    18,    13,    20,     3,     4,     5,
       6,    35,    19,    36,    47,    11,    12,    73,   110,    33,
     191,    35,    18,    37,    20,    -1,    40,   193,    -1,    19,
      20,    21,    22,    23,    24,    -1,    -1,    33,    -1,    35,
      -1,    37,    -1,    -1,    40,     3,     4,     5,     6,    39,
      -1,    -1,    -1,    11,    12,     3,     4,     5,     6,    -1,
      18,    -1,    20,    11,    12,    -1,    -1,    -1,    -1,    -1,
      18,    -1,    20,    -1,    -1,    33,    -1,    35,    -1,    37,
      -1,    -1,    40,    -1,    -1,    33,    -1,    35,    -1,    37,
      -1,    -1,    40,     3,     4,     5,     6,    -1,    -1,    -1,
      -1,    11,    12,    -1,    -1,    -1,    -1,    -1,    18,    -1,
      20,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    33,    -1,    35,    -1,    37,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    -1,    -1,    -1,    -1,    -1,    -1,    39,    40,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    -1,    -1,    -1,    -1,    -1,    -1,
      39,    40,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    -1,    -1,    -1,    -1,
      -1,    -1,    39,    40,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    -1,    -1,
      -1,    -1,    -1,    -1,    39,    40,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      -1,    -1,    -1,    -1,    -1,    -1,    39,    40,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    -1,    -1,    -1,    36,    -1,    -1,    39,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    -1,    -1,    -1,    36,    -1,    -1,    39,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    -1,    -1,    -1,    -1,    -1,    -1,
      39,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    39,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    -1,    19,    20,    21,    22,    23,
      24,    -1,    39,    27,    28,    29,    30,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    39
  };

  const signed char
  BisonParser::yystos_[] =
  {
       0,     7,     8,    48,    52,    53,     4,    49,    50,    51,
       0,     4,    17,    54,    55,    56,    62,    35,    51,    35,
      42,     4,    55,     4,    57,    58,    59,    57,     9,    10,
      84,    43,    90,    42,    36,    41,    36,    39,    87,    39,
      88,    34,    63,    84,    42,    60,    59,    60,    40,    40,
       3,     5,    11,    12,    20,    64,    90,    61,    84,    90,
      37,    65,    87,    88,     3,    41,     4,    13,    15,    16,
      44,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    79,    84,    35,    42,     3,     4,
       5,     6,    11,    12,    18,    20,    33,    35,    37,    78,
      79,    89,    78,    78,    80,    90,    38,    68,    71,    34,
      41,    90,    39,    39,    90,    80,    81,     9,    10,    83,
      84,    35,    78,    78,    78,    80,    82,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    39,    68,    68,    41,    90,    80,     4,    74,    79,
      78,    78,    36,    39,    85,    39,    86,    78,    36,    41,
      91,    38,    78,    78,    78,    78,    78,    78,    78,    78,
      78,    78,    78,    78,    78,    78,    78,    14,    78,    90,
      42,    40,    40,    40,    78,    40,    78,    36,    40,    68,
      87,    40,    88,    40,    39,    85,    39,    86,    40,    40,
      87,    88
  };

  const signed char
  BisonParser::yyr1_[] =
  {
       0,    47,    48,    48,    49,    50,    50,    51,    52,    53,
      53,    54,    54,    55,    55,    56,    57,    57,    58,    58,
      59,    60,    60,    61,    61,    62,    63,    63,    64,    64,
      64,    64,    64,    65,    66,    66,    66,    66,    67,    67,
      68,    68,    68,    68,    68,    69,    69,    70,    71,    71,
      72,    72,    73,    73,    74,    74,    75,    76,    77,    77,
      77,    77,    78,    78,    78,    78,    78,    78,    78,    78,
      78,    78,    78,    78,    78,    78,    78,    78,    78,    78,
      78,    78,    78,    78,    78,    79,    80,    80,    81,    81,
      82,    82,    83,    83,    84,    84,    85,    85,    85,    86,
      86,    86,    87,    87,    88,    88,    89,    89,    89,    89,
      89,    90,    90,    91,    91
  };

  const signed char
  BisonParser::yyr2_[] =
  {
       0,     2,     2,     2,     1,     1,     2,     6,     2,     0,
       4,     1,     2,     1,     1,     6,     0,     1,     1,     3,
       3,     0,     2,     1,     3,     5,     0,     2,     1,     1,
       1,     1,     2,     3,     0,     1,     2,     1,     1,     2,
       1,     1,     1,     2,     1,     3,     5,     3,     3,     2,
       4,     2,     1,     3,     1,     1,     3,     3,     1,     4,
       4,     1,     1,     1,     1,     4,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       2,     2,     4,     3,     3,     4,     1,     3,     0,     1,
       0,     2,     2,     2,     2,     2,     3,     4,     0,     3,
       4,     0,     3,     0,     3,     0,     1,     1,     1,     1,
       1,     0,     1,     0,     1
  };




#if YYDEBUG
  const short
  BisonParser::yyrline_[] =
  {
       0,   166,   166,   170,   180,   186,   190,   196,   207,   217,
     218,   226,   230,   236,   239,   248,   260,   261,   264,   268,
     274,   281,   282,   285,   289,   299,   308,   309,   312,   313,
     314,   315,   316,   327,   333,   334,   335,   339,   345,   349,
     355,   356,   357,   358,   362,   367,   371,   378,   384,   388,
     398,   402,   407,   411,   417,   421,   427,   434,   441,   446,
     450,   454,   465,   466,   469,   472,   475,   478,   481,   484,
     487,   490,   493,   496,   499,   502,   505,   508,   511,   514,
     517,   520,   523,   526,   529,   534,   541,   545,   551,   552,
     555,   556,   563,   564,   567,   568,   571,   574,   577,   580,
     583,   586,   589,   592,   595,   598,   602,   603,   604,   605,
     606,   609,   610,   612,   613
  };

  void
  BisonParser::yy_stack_print_ () const
  {
    *yycdebug_ << "Stack now";
    for (stack_type::const_iterator
           i = yystack_.begin (),
           i_end = yystack_.end ();
         i != i_end; ++i)
      *yycdebug_ << ' ' << int (i->state);
    *yycdebug_ << '\n';
  }

  void
  BisonParser::yy_reduce_print_ (int yyrule) const
  {
    int yylno = yyrline_[yyrule];
    int yynrhs = yyr2_[yyrule];
    // Print the symbols being reduced, and their result.
    *yycdebug_ << "Reducing stack by rule " << yyrule - 1
               << " (line " << yylno << "):\n";
    // The symbols being reduced.
    for (int yyi = 0; yyi < yynrhs; yyi++)
      YY_SYMBOL_PRINT ("   $" << yyi + 1 << " =",
                       yystack_[(yynrhs) - (yyi + 1)]);
  }
#endif // YYDEBUG

  BisonParser::symbol_kind_type
  BisonParser::yytranslate_ (int t)
  {
    // YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to
    // TOKEN-NUM as returned by yylex.
    static
    const signed char
    translate_table[] =
    {
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46
    };
    // Last valid token kind.
    const int code_max = 301;

    if (t <= 0)
      return symbol_kind::S_YYEOF;
    else if (t <= code_max)
      return static_cast <symbol_kind_type> (translate_table[t]);
    else
      return symbol_kind::S_YYUNDEF;
  }

#line 22 "/home/student/shared/src/lib/analyzers/parser.yy"
} // eta
#line 2979 "/home/student/shared/build2/src/lib/analyzers/parser.tab.cpp"

#line 616 "/home/student/shared/src/lib/analyzers/parser.yy"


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
