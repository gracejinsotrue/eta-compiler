#ifndef __IR_REORDER_HPP__
#define __IR_REORDER_HPP__

#include "ir/ir.hpp"
#include "ir/visitor.hpp"
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace eta::canon {

using namespace eta::ir;

/** Reorders function IR into canonical traces so control flow is easier to
 * analyze and accepted by the PA4 canonical IR checker.
 *
 * This pass is intentionally function-body scoped: it rewrites only `FuncDecl`
 * nodes and leaves data/constants untouched.
 */
class IRReorderer : public Visitor {
private:
  /** Internal unit for trace scheduling.
   *
   * Invariants after `build_blocks`:
   *  - `label` is always non-empty.
   *  - `stmts` begins with `(LABEL label)`.
   *  - `stmts` ends in a control-transfer statement (CJUMP/JUMP/RETURN),
   *    except after post-canonicalization where redundant JUMPs can be removed.
   */
  struct BasicBlock {
    std::string label;
    std::vector<std::unique_ptr<Stmt>> stmts;
  };

  size_t label_counter_ = 0;
  std::unordered_set<std::string> used_labels_;

  std::string fresh_label();
  static bool is_block_terminator(Stmt &stmt);
  static std::optional<std::string> jump_target_label(Jump &jump);

  void flatten_stmt(std::unique_ptr<Stmt> stmt,
                    std::vector<std::unique_ptr<Stmt>> &out);
  void collect_existing_labels(const std::vector<std::unique_ptr<Stmt>> &stmts);
  std::vector<BasicBlock> build_blocks(std::vector<std::unique_ptr<Stmt>> stmts);
  std::vector<BasicBlock> reorder_blocks(std::vector<BasicBlock> blocks);
  void canonicalize_terminators(std::vector<BasicBlock> &blocks);
  std::vector<std::unique_ptr<Stmt>>
  flatten_blocks(std::vector<BasicBlock> blocks);

public:
  void reorder(CompUnit &unit);

  // Expr nodes (no-op)
  void visit(Const &node) override;
  void visit(Temp &node) override;
  void visit(Mem &node) override;
  void visit(Name &node) override;
  void visit(BinOp &node) override;
  void visit(ESeq &node) override;
  void visit(ECall &node) override;

  // Stmt nodes
  void visit(ExpStmt &node) override {node.expr().accept(*this);}
  void visit(Move &node) override;
  void visit(CJump &node) override;
  void visit(Jump &node) override;
  void visit(Label &node) override;
  void visit(Return &node) override;
  void visit(Return2 &node) override;
  void visit(SSeq &node) override;
  void visit(SCall &node) override;

  // Top-level nodes
  void visit(FuncDecl &node) override;
  void visit(Data &node) override;
  void visit(CompUnit &node) override;
};

} // namespace eta::ir

#endif
