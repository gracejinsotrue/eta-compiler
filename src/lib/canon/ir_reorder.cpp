#include "ir_reorder.hpp"
#include <optional>
#include <unordered_map>
#include <utility>

namespace eta::canon {

using namespace eta::ir;

std::string IRReorderer::fresh_label() {
  // Generate synthetic labels that cannot collide with user-generated labels.
  // We reuse the same set used to track labels already present in the function.
  while (true) {
    std::string candidate = "_reorder" + std::to_string(label_counter_++);
    if (!used_labels_.contains(candidate)) {
      used_labels_.insert(candidate);
      return candidate;
    }
  }
}

bool IRReorderer::is_block_terminator(Stmt &stmt) {
  // Block boundaries are determined by explicit control-transfer statements.
  return stmt.is<CJump>() || stmt.is<Jump>() || stmt.is<Return2>();
}

std::optional<std::string> IRReorderer::jump_target_label(Jump &jump) {
  // In our lowered IR, jump destinations should be symbolic labels (NAME).
  // We keep this helper defensive so unexpected destinations do not crash.
  if (auto *name = dynamic_cast<Name *>(&jump.label_dest())) {
    return name->name();
  }
  return std::nullopt;
}


/**
 * --Not used anymore because linearizer already does this--
 * Normalization step: recursively flatten nested SSeq trees into one linear
 * statement stream. This allows basic-block formation to reason over a single
 * list without carrying tree-shape complexity.
 */
void IRReorderer::flatten_stmt(std::unique_ptr<Stmt> stmt,
                               std::vector<std::unique_ptr<Stmt>> &out) {
  if (!stmt) {
    return;
  }

  if (auto *seq = dynamic_cast<SSeq *>(stmt.get())) {
    for (auto &inner : seq->stmts()) {
      flatten_stmt(std::move(inner), out);
    }
    return;
  }

  out.push_back(std::move(stmt));
}

void IRReorderer::collect_existing_labels(
    const std::vector<std::unique_ptr<Stmt>> &stmts) {
  used_labels_.clear();

  // Track all labels already present in this function so fresh labels never
  // shadow user labels and never collide with each other.
  for (const auto &stmt : stmts) {
    if (auto *label = dynamic_cast<Label *>(stmt.get())) {
      used_labels_.insert(label->name());
    }
  }
}

std::vector<IRReorderer::BasicBlock>
IRReorderer::build_blocks(std::vector<std::unique_ptr<Stmt>> stmts) {
  std::vector<BasicBlock> blocks;
  BasicBlock current;

  auto begin_synthetic_block = [&]() {
    // Every block must begin with a label to make control-flow edges explicit.
    // If source IR falls into unlabeled statements, we synthesize one.
    current.label = fresh_label();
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
}

std::vector<IRReorderer::BasicBlock>
IRReorderer::reorder_blocks(std::vector<BasicBlock> blocks) {
  if (blocks.empty()) {
    return {};
  }

  // Build a quick index for label -> block lookups when following CFG edges.
  std::unordered_map<std::string, size_t> label_to_index;
  label_to_index.reserve(blocks.size());
  for (size_t i = 0; i < blocks.size(); ++i) {
    label_to_index.emplace(blocks[i].label, i);
  }

  std::vector<bool> placed(blocks.size(), false);
  std::vector<BasicBlock> ordered;
  ordered.reserve(blocks.size());

  auto next_successor = [&](size_t idx) -> std::optional<size_t> {
    auto &terminator = *blocks[idx].stmts.back();

    // Trace preference:
    //  1) false edge of CJUMP
    //  2) true edge of CJUMP
    //  3) target of JUMP
    //  4) lexical successor
    if (auto *cjump = dynamic_cast<CJump *>(&terminator)) {
      auto false_label = cjump->label_f();
      if (false_label.has_value()) {
        auto it = label_to_index.find(false_label.value());
        if (it != label_to_index.end() && !placed[it->second]) {
          return it->second;
        }
      }

      auto it = label_to_index.find(cjump->label_t());
      if (it != label_to_index.end() && !placed[it->second]) {
        return it->second;
      }
    } else if (auto *jump = dynamic_cast<Jump *>(&terminator)) {
      auto target = jump_target_label(*jump);
      if (target.has_value()) {
        auto it = label_to_index.find(target.value());
        if (it != label_to_index.end() && !placed[it->second]) {
          return it->second;
        }
      }
    }

    if (idx + 1 < blocks.size() && !placed[idx + 1]) {
      return idx + 1;
    }

    return std::nullopt;
  };

  // Build traces greedily from each unplaced block.
  for (size_t start = 0; start < blocks.size(); ++start) {
    if (placed[start]) {
      continue;
    }

    size_t current = start;
    while (!placed[current]) {
      auto successor = next_successor(current);
      placed[current] = true;
      ordered.push_back(std::move(blocks[current]));

      if (!successor.has_value() || placed[successor.value()]) {
        break;
      }
      current = successor.value();
    }
  }

  return ordered;
}

void IRReorderer::canonicalize_terminators(std::vector<BasicBlock> &blocks) {
  for (size_t i = 0; i < blocks.size(); ++i) {
    if (blocks[i].stmts.empty()) {
      continue;
    }

    std::string next_label = "";
    if (i + 1 < blocks.size()) {
      next_label = blocks[i + 1].label;
    }

    auto &terminator_ptr = blocks[i].stmts.back();

    if (auto *cjump = dynamic_cast<CJump *>(terminator_ptr.get())) {
      // We only need canonicalization when CJUMP has both true and false labels.
      auto false_label = cjump->label_f();
      if (!false_label.has_value()) {
        continue;
      }

      auto true_label = cjump->label_t();

      if (false_label.value() == next_label) {
        // False branch falls through naturally; omit explicit false label.
        terminator_ptr = CJump::make(std::move(cjump->test_ptr()), true_label,
                                     std::nullopt);
      } else if (true_label == next_label) {
        // True branch falls through. Convert to "if !cond goto false".
        // We preserve the requested XOR-based negation strategy.
        auto negated = BinOp::make(OpType::XOR, std::move(cjump->test_ptr()),
                                   Const::make(1));
        terminator_ptr = CJump::make(std::move(negated), false_label.value(),
                                     std::nullopt);
      } else {
        // Neither target is the immediate fall-through. Canonical form keeps
        // one explicit CJUMP target, then emits a JUMP for the other edge.
        terminator_ptr = CJump::make(std::move(cjump->test_ptr()), true_label,
                                     std::nullopt);
        blocks[i].stmts.push_back(Jump::make(Name::make(false_label.value())));
      }
      continue;
    }

    if (auto *jump = dynamic_cast<Jump *>(terminator_ptr.get())) {
      // Remove jumps that simply target the next label; fall-through is enough.
      auto target = jump_target_label(*jump);
      if (target.has_value() && target.value() == next_label) {
        blocks[i].stmts.pop_back();
      }
    }
  }
}

std::vector<std::unique_ptr<Stmt>>
IRReorderer::flatten_blocks(std::vector<BasicBlock> blocks) {
  std::vector<std::unique_ptr<Stmt>> out;
  for (auto &block : blocks) {
    for (auto &stmt : block.stmts) {
      out.push_back(std::move(stmt));
    }
  }
  return out;
}

void IRReorderer::reorder(CompUnit &unit) {
  // Label counter is reset per compilation unit for deterministic output.
  label_counter_ = 0;
  unit.accept(*this);
}

void IRReorderer::visit(Const&) {}
void IRReorderer::visit(Temp&) {}
void IRReorderer::visit(Mem&) {}
void IRReorderer::visit(Name&) {}
void IRReorderer::visit(BinOp&) {}
void IRReorderer::visit(ESeq&) {}
void IRReorderer::visit(ECall&) {}
void IRReorderer::visit(Move&) {}
void IRReorderer::visit(CJump&) {}
void IRReorderer::visit(Jump&) {}
void IRReorderer::visit(Label&) {}
void IRReorderer::visit(Return&) {}
void IRReorderer::visit(Return2&) {}
void IRReorderer::visit(SSeq&) {}
void IRReorderer::visit(SCall&) {}
void IRReorderer::visit(Data&) {}

void IRReorderer::visit(FuncDecl &node) {
  auto body = std::move(node.body_ptr());
  if (!body) {
    return;
  }

  auto* seq = dynamic_cast<SSeq*>(body.get());
  if(!seq){
    throw std::runtime_error("Reorder failed as function body is not SSeq: " + node.name());
    return;
  }

  std::vector<std::unique_ptr<Stmt>> linear_stmts = std::move(seq->stmts()); // Destroys previous IR.
  // flatten_stmt(std::move(body), linear_stmts);

  // if (linear_stmts.empty()) {
  //   linear_stmts.push_back(std::make_unique<Return2>());
  //   // node.body_ptr() = std::make_unique<SSeq>(std::vector<std::unique_ptr<Stmt>>{});
  //   // return;
  // }

  collect_existing_labels(linear_stmts);
  auto blocks = build_blocks(std::move(linear_stmts));
  auto reordered = reorder_blocks(std::move(blocks));
  canonicalize_terminators(reordered);

  node.body_ptr() = std::make_unique<SSeq>(flatten_blocks(std::move(reordered)));
}

void IRReorderer::visit(CompUnit &node) {
  for (auto &[_, func] : node.functions()) {
    if (func) {
      func->accept(*this);
    }
  }
}

} // namespace eta::ir
