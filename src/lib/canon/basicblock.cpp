#include "basicblock.hpp"
#include "backend-utils/fresh_gen.hpp"
#include "ir/ir.hpp"
#include <sstream>
#include <ranges>

namespace eta::canon {
using namespace eta::ir;
using BlockList = std::vector<std::unique_ptr<BasicBlock>>;
using StmList = std::vector<std::unique_ptr<ir::Stmt>>;

std::string BasicBlock::to_string(){
  std::ostringstream out;
  out << stmts.at(0)->to_string() << "\n";
  for(auto& phi : phi_nodes){
    out << phi.to_string() << "\n";
  }
  for (auto& stmt : std::views::drop(stmts, 1)) {
    out << stmt->to_string() << "\n";
  }
  return out.str();
}


BlockList build_blocks(StmList stmts){
  BlockList blocks;
  std::unique_ptr<BasicBlock> current = std::make_unique<BasicBlock>();

  auto begin_synthetic_block = [&]() {
    // Every block must begin with a label to make control-flow edges explicit.
    // If source IR falls into unlabeled statements, we synthesize one.
    current->label = VarGen::make_label();
    current->stmts.push_back(std::make_unique<Label>(current->label));
  };

  auto close_current_block = [&]() {
    if (!current->stmts.empty()) {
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
      
      if (!current->stmts.empty()) {
        if (!current->has_terminator()) {
          current->stmts.push_back(Jump::make(Name::make(label->name())));
        }
        close_current_block();
      }
      close_current_block();
      

      current->label = label->name();
      current->stmts.push_back(std::move(stmt));
      continue;
    }

    // Unlabeled leading statements still need to live in a labeled block.
    if (current->stmts.empty()) {
      begin_synthetic_block();
    }

    current->stmts.push_back(std::move(stmt));

    // Terminators close blocks immediately.
    if (current->has_terminator()) {
      close_current_block();
    }
  }

  if (!current->stmts.empty()) {
    // Ensure the final block has explicit control transfer.
    if (!current->has_terminator()) {
      current->stmts.push_back(std::make_unique<Return2>());
    }
    close_current_block();
  }

  return blocks;
};

StmList block_to_stmt(BlockList blocks){
    StmList out;
    for (auto &block : blocks) {
        for (auto &stmt : block->stmts) {
            out.push_back(std::move(stmt));
        }
    }
    return out;
};

}