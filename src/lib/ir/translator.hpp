#ifndef __TRANSLATOR_HPP__
#define __TRANSLATOR_HPP__

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "context.hpp"
#include "ir.hpp"
#include <optional>
#include <unordered_set>

namespace eta::ir {

// FOR WHOEVER USES THIS CODE NEXT
// ===============================
// root -> the CompUnit we're working on with this translator. update it for
// stuff like function declarations and global declarations
//
// result -> the output of the most recent node visited. update it every time a
// new IR node is constructed, so that the visitor's caller can use it to build
// its node
//
// string_const_idx -> the (1-indexed) current string constant index. updated
// every time a new string constant is added to data
//
// glob_names -> a set of all (canonical, not mangled) global names in the
// program. used to check if an IDNode should be translated to a TEMP, or a MEM
// lookup
//
// i've done some of the translations already, just follow my example and it
// should be good i hope

class IRTranslator : ast::Visitor {
private:
  std::unique_ptr<CompUnit> root;
  std::unique_ptr<Node> result;
  ast::Program *program;
  Context *context;

  size_t string_const_idx = 1;
  size_t label_idx = 0;
  std::unordered_set<std::string> glob_names;
  std::vector<std::unique_ptr<Stmt>> stmts;

  size_t tempvar_idx = 0;
  std::unique_ptr<Temp>
  make_tempvar(std::optional<size_t> at_idx = std::nullopt);
  void visit_call(ast::FunctionCall &node);
  std::unique_ptr<SSeq> transform_condition(ast::Expr &cond, std::string lt,
                                            std::string lf);
  std::unique_ptr<Label> make_unique_label();
  std::unique_ptr<SSeq> pop_seq();
  void maybe_gen_seq_tempvar();

public:
  IRTranslator(ast::Program *program, Context *context, uint16_t unit_id);
  std::unique_ptr<CompUnit> translate();

  void visit(ast::Num &node) override;
  void visit(ast::Bool &node) override;
  void visit(ast::Char &node) override;
  void visit(ast::Str &node) override;
  void visit(ast::Id &node) override;
  void visit(ast::BinaryExpr &node) override;
  void visit(ast::UnaryExpr &node) override;
  void visit(ast::FunctionCall &node) override;
  void visit(ast::Array &node) override;
  void visit(ast::Block &node) override;
  void visit(ast::If &node) override;
  void visit(ast::While &node) override;
  void visit(ast::SubscriptExpr &node) override;
  void visit(ast::IntAnnotation &node) override;
  void visit(ast::BoolAnnotation &node) override;
  void visit(ast::ArrayAnnotation &node) override;
  void visit(ast::IdLval &node) override;
  void visit(ast::SubscriptLval &node) override;
  void visit(ast::Return &node) override;
  void visit(ast::Assignment &node) override;
  void visit(ast::CallStmt &node) override;
  void visit(ast::GlobalDecl &node) override;
  void visit(ast::Use &node) override;
  void visit(ast::Decl &node) override;
  void visit(ast::FunctionDef &node) override;
  void visit(ast::MethodDecl &node) override;
  void visit(ast::Interface &node) override;
  void visit(ast::Program &node) override;
};

} // namespace eta::ir
#endif
