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

class IRTranslator : public ast::Visitor {
private:
  std::unique_ptr<CompUnit> root_;
  std::unique_ptr<Node> result;
  std::unique_ptr<Expr> lval_expr;
  Context *context;

  std::unordered_set<std::string> glob_names;
  std::vector<std::unique_ptr<Stmt>> stmts;

  size_t string_const_idx = 1;
  size_t label_idx = 0;
  size_t tempvar_idx = 0;
  
  /** Creates a new unique tempvar based on tempvar_idx
   */
  std::unique_ptr<Temp> make_tempvar(std::optional<size_t> at_idx
                                     = std::nullopt);

  /** Logic for visiting an ast::FunctionCall. Used for both normal functions
   * and procedure calls */
  void visit_call(ast::FunctionCall &node);
  std::unique_ptr<SSeq> transform_condition(ast::Expr &cond, std::string lt,
                                            std::string lf);

  /** Creates a new unique label based on label_idx
   */
  std::unique_ptr<Label> make_unique_label();

  /** Converts the current `stmts` vector into a single SSeq node, returning the
   * node and clearing `stmts`
   */
  std::unique_ptr<SSeq> pop_seq();

  /** If the current `result` is an SSeq, then add it to `stmts`, then set
   * `result` to a TEMP referencing the most recently created TEMP.
   *
   * This is meant for something like translating an ast::Str, where the final
   * stmt added is a MOVE that puts the output of the visitor into a new TEMP.
   *
   * itd lowkey be really nice to get rid of this function but i dont think
   * thats possible :(
   */
  void maybe_gen_seq_tempvar();

  /** Resolve an expression from the current value of lval_expr.
   *
   * If lval_expr exists, then it is returned. Otherwise, `result` is cast as an
   * Expr and returned.
   *
   * If forward_stmts is true, then any statements currently saved in `stmts`
   * will be transformed into an SSeq, and added to the beginning of the fresh
   * `stmts`. This is specifically for stuff like SubscriptExpr and Assignment
   * lvals, where we rely on side effects from previous statements, but do not
   * want to load a new tempvar (which maybe_gen_seq_tempvar does do)
   */
  std::unique_ptr<Expr> resolve_expr(bool forward_stmts = true);

  /**  Handles array literals like {1, x + 2, foo()}
   */
  std::unique_ptr<SSeq> generate_array(std::vector<ast::Expr *> elements);

  /** Handles arrays with a size, like x:int[67] or x:int[3][4].
   * sizes is a vector of the size expressions for each dimension, 
   * and dim is the current dimension (starting at 0)
   */
  void generate_sized_array_alloc(std::vector<ast::Expr *> &sizes, size_t dim);

public:
  IRTranslator(Context *context);

  std::unique_ptr<CompUnit> translate(eta::ast::Program& prog);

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
