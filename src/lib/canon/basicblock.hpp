#ifndef __CANON_BB_
#define __CANON_BB_

#include "backend-utils/fresh_gen.hpp"
#include "ir/ir.hpp"
#include <list>
#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace eta::canon {

/**
 * Invariants after `build_blocks`:
 *  - `label` is always non-empty.
 *  - `stmts` begins with `(LABEL label)`.
 *  - `stmts` ends in a control-transfer statement (CJUMP/JUMP/RETURN),
 *    except after post-canonicalization where redundant JUMPs can be removed.
 *  - Any phi statements come between label and other statements:
 *    [Label, Phi, Others, Terminator]
 */
class BasicBlock {
  temp::Label label_;
  std::list<std::unique_ptr<ir::Stmt>> stmts_;

public:
  std::string to_string();
  bool has_terminator() const {
    return !stmts_.empty() && stmts_.back()->is_terminator();
  }

  ir::Stmt *get_terminator() const {
    if (has_terminator()) {
      return stmts_.back().get();
    }
    return nullptr;
  }

  // Const reference to statements.
  const std::list<std::unique_ptr<ir::Stmt>> &stmts() { return stmts_; }
  // Bare reference to statements.
  std::list<std::unique_ptr<ir::Stmt>> &give_stmt() { return stmts_; }
  void set_label(temp::Label l) { label_ = l; }
  temp::Label label() { return label_; }
  std::list<std::unique_ptr<ir::Stmt>>::iterator begin() {
    return stmts_.begin();
  }
  std::list<std::unique_ptr<ir::Stmt>>::iterator end() { return stmts_.end(); }
  void push_back(std::unique_ptr<ir::Stmt> stm);
  std::list<std::unique_ptr<ir::Stmt>>::iterator
  insert(std::list<std::unique_ptr<ir::Stmt>>::iterator iter,
         std::unique_ptr<ir::Stmt> stm);
  std::list<std::unique_ptr<ir::Stmt>>::iterator
  erase(std::list<std::unique_ptr<ir::Stmt>>::iterator pos) {
    return stmts_.erase(pos);
  }
  bool empty() { return stmts_.empty(); }

  /* Check basic block invariant */
  void check();

  std::vector<ir::Phi *> phi_functions();
};

using BlockList = std::list<std::unique_ptr<BasicBlock>>;
using StmList = std::list<std::unique_ptr<ir::Stmt>>;

/**
 * Convert a list of statements into a list of basic blocks.
 * Important: the ownership of IR statements are transferred to the blocks.
 */
BlockList build_blocks(StmList stmts);

/**
 * Convert a list of blocks to statements.
 * Important: the ownership of IR statements are transferred back to the caller.
 * Important2: this transforms blocks into statements assuming all blocks are
 * placed in the correct order. In otherwords, it interprets next-index block
 * as the fall through in absence of explicit control transfer.
 * Therefore, either ensure that every block has explicit control transfer, or
 * do not use this.
 *
 * TODO: find ways to translate blocks to statement using the control flow graph
 * instead.
 */
StmList block_to_stmt(BlockList blocks);

} // namespace eta::canon

#endif