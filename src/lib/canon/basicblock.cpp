#include "basicblock.hpp"
#include "backend-utils/fresh_gen.hpp"
#include "ir/ir.hpp"
#include <cassert>
#include <sstream>

#define _unused(x) ((void)(x))
#ifndef NDEBUG
#define BLOCK_CHECK(b) (b)->check()
#else
#define BLOCK_CHECK(b) ((void)0)
#endif

namespace eta::canon {
using namespace eta::ir;

std::vector<ir::Phi *> BasicBlock::phi_functions() {
  std::vector<ir::Phi *> phis;
  for (auto &stmt : stmts_) {
    if (auto *phi = dynamic_cast<ir::Phi *>(stmt.get())) {
      phis.push_back(phi);
    }
  }
  return phis;
}

void BasicBlock::push_back(std::unique_ptr<ir::Stmt> stm) {
  ir::Stmt *raw = stm.get();
  stmts_.push_back(std::move(stm));
  auto it = std::prev(stmts_.end());
  raw->set_parent(*this);
  raw->set_pos(it);
}

std::list<std::unique_ptr<ir::Stmt>>::iterator
BasicBlock::insert(std::list<std::unique_ptr<ir::Stmt>>::iterator iter,
                   std::unique_ptr<ir::Stmt> stm) {
  ir::Stmt *raw = stm.get();
  auto it = stmts_.insert(iter, std::move(stm));
  raw->set_parent(*this);
  raw->set_pos(it);
  return it;
}

void BasicBlock::check() {
  assert(!label_.name.empty()
         && "Invariant: Block label string cannot be empty.");
  assert(!stmts_.empty()
         && "Invariant: Block must contain at least a label and a terminator.");

  auto it = stmts_.begin();

  auto *first = it->get();
  auto *leading_label = dynamic_cast<ir::Label *>(first);
  assert(leading_label
         && "Invariant: Block must start with a Label statement.");
  assert(leading_label->name() == label_.name
         && "Invariant: Leading Label IR must match Block's label member.");
  _unused(leading_label); // this prevents release build yelling about unused
                          // variable.

  it++;

  // consume all phi statements (0 or more)
  while (it != stmts_.end() && dynamic_cast<ir::Phi *>(it->get())) {
    it++;
  }

  // consume all "normal" statements (0 or more)
  // normal = Not a Label, Not a Phi, and Not a Terminator.
  while (it != stmts_.end()) {
    auto *s = it->get();

    if (s->is_terminator()) {
      break;
    }

    assert(dynamic_cast<ir::Label *>(s) == nullptr
           && "Invariant: Internal Label found. Labels must only appear at the "
              "start.");
    assert(!dynamic_cast<ir::Phi *>(s)
           && "Invariant: Phi found after normal statements. Phis must precede "
              "all normal code.");
    it++;
  }

  // the final statement must be the Terminator
  assert(it != stmts_.end() && "Invariant: Block is missing a terminator.");
  assert(it->get()->is_terminator()
         && "Invariant: Expected a terminator at the end of the block.");

  // Ensure there is NOTHING after the terminator
  it++;
  assert(it == stmts_.end()
         && "Invariant: Statements found after the terminator.");
}

std::string BasicBlock::to_string() {
  std::ostringstream out;
  for (auto &stmt : stmts_) {
    out << stmt->to_string() << "\n";
  }
  return out.str();
};

BlockList build_blocks(StmList stmts) {
  BlockList blocks;
  std::unique_ptr<BasicBlock> current = std::make_unique<BasicBlock>();

  auto begin_synthetic_block = [&]() {
    // Every block must begin with a label to make control-flow edges explicit.
    // If source IR falls into unlabeled statements, we synthesize one.
    current->set_label(temp::Label::make());
    current->push_back(std::make_unique<Label>(current->label()));
  };

  auto close_current_block = [&]() {
    if (!current->empty()) {
      blocks.push_back(std::move(current));
      current = std::make_unique<BasicBlock>();
    }
  };

  for (auto &stmt : stmts) {
    if (!stmt) {
      continue;
    }

    if (auto *label = dynamic_cast<Label *>(stmt.get())) {
      // A new label starts a new basic block.
      // If the current block is still "fall-through", terminate it with an
      // explicit jump to preserve control-flow when we later reorder blocks.

      if (!current->empty()) {
        if (!current->has_terminator()) {
          current->push_back(Jump::make(Name::make(label->inner())));
        }
        close_current_block();
      }
      close_current_block();

      current->set_label(label->inner());
      current->push_back(std::move(stmt));
      continue;
    }

    // Unlabeled leading statements still need to live in a labeled block.
    if (current->empty()) {
      begin_synthetic_block();
    }

    current->push_back(std::move(stmt));

    // Terminators close blocks immediately.
    if (current->has_terminator()) {
      close_current_block();
    }
  }

  if (!current->empty()) {
    // Ensure the final block has explicit control transfer.
    if (!current->has_terminator()) {
      current->push_back(std::make_unique<Return2>());
    }
    close_current_block();
  }

  for (auto &b : blocks) {
    BLOCK_CHECK(b);
    _unused(b);
  }

  return blocks;
};

StmList block_to_stmt(BlockList blocks) {
  StmList out;
  for (auto &block : blocks) {
    auto &stmts = block->give_stmt();
    out.splice(out.end(), stmts);
  }
  return out;
}

} // namespace eta::canon