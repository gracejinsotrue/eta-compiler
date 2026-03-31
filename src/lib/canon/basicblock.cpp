#include "basicblock.hpp"
#include "backend-utils/fresh_gen.hpp"
#include "ir/ir.hpp"
#include <sstream>

namespace eta::canon {
using namespace eta::ir;


std::string BasicBlock::to_string(){
  std::ostringstream out;
  for(auto& stmt : stmts){
    out << stmt->to_string() << "\n";
  }
  return out.str();
}

static bool is_block_terminator(Stmt &stmt) {
  return stmt.is<CJump>() || stmt.is<Jump>() || stmt.is<Return2>();
};

std::vector<BasicBlock> build_blocks(std::vector<std::unique_ptr<ir::Stmt>> stmts){
      std::vector<BasicBlock> blocks;
  BasicBlock current;

  auto begin_synthetic_block = [&]() {
    // Every block must begin with a label to make control-flow edges explicit.
    // If source IR falls into unlabeled statements, we synthesize one.
    current.label = VarGen::make_label();
    current.stmts.push_back(std::make_unique<Label>(current.label));
  };

  auto close_current_block = [&]() {
    if (!current.stmts.empty()) {
      blocks.push_back(std::move(current));
      current = BasicBlock{};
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
      if (!current.stmts.empty()) {
        if (!is_block_terminator(*current.stmts.back())) {
          current.stmts.push_back(Jump::make(Name::make(label->name())));
        }
        close_current_block();
      }

      current.label = label->name();
      current.stmts.push_back(std::move(stmt));
      continue;
    }

    // Unlabeled leading statements still need to live in a labeled block.
    if (current.stmts.empty()) {
      begin_synthetic_block();
    }

    current.stmts.push_back(std::move(stmt));

    // Terminators close blocks immediately.
    if (is_block_terminator(*current.stmts.back())) {
      close_current_block();
    }
  }

  if (!current.stmts.empty()) {
    // Ensure the final block has explicit control transfer.
    if (!is_block_terminator(*current.stmts.back())) {
      current.stmts.push_back(std::make_unique<Return2>());
    }
    close_current_block();
  }

  return blocks;
};

std::vector<std::unique_ptr<Stmt>> block_to_stmt(std::vector<BasicBlock> blocks){
    std::vector<std::unique_ptr<Stmt>> out;
    for (auto &block : blocks) {
        for (auto &stmt : block.stmts) {
            out.push_back(std::move(stmt));
        }
    }
    return out;
};

}