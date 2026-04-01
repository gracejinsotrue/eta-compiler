#include "trace.hpp"

namespace eta::canon {

using BlockList = std::vector<std::unique_ptr<BasicBlock>>;

std::optional<std::string> TraceScheduler::jump_target_label(Jump &jump) {
  // In our lowered IR, jump destinations should be symbolic labels (NAME).
  // We keep this helper defensive so unexpected destinations do not crash.
  if (auto *name = dynamic_cast<Name *>(&jump.label_dest())) {
    return name->name();
  }
  return std::nullopt;
}

BlockList TraceScheduler::trace(BlockList blocks){
  if (blocks.empty()) {
    return {};
  }

  // Build a quick index for label -> block lookups when following CFG edges.
  std::unordered_map<std::string, size_t> label_to_index;
  label_to_index.reserve(blocks.size());
  for (size_t i = 0; i < blocks.size(); ++i) {
    label_to_index.emplace(blocks[i]->label, i);
  }

  std::vector<bool> placed(blocks.size(), false);
  BlockList ordered;
  ordered.reserve(blocks.size());

  auto next_successor = [&](size_t idx) -> std::optional<size_t> {
    auto &terminator = *blocks[idx]->stmts.back();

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

void TraceScheduler::repair_jumps(BlockList& blocks){
  for (size_t i = 0; i < blocks.size(); ++i) {
    if (blocks[i]->stmts.empty()) {
      continue;
    }

    std::string next_label = "";
    if (i + 1 < blocks.size()) {
      next_label = blocks[i + 1]->label;
    }

    auto &terminator_ptr = blocks[i]->stmts.back();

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
        blocks[i]->stmts.push_back(Jump::make(Name::make(false_label.value())));
      }
      continue;
    }

    if (auto *jump = dynamic_cast<Jump *>(terminator_ptr.get())) {
      // Remove jumps that simply target the next label; fall-through is enough.
      auto target = jump_target_label(*jump);
      if (target.has_value() && target.value() == next_label) {
        blocks[i]->stmts.pop_back();
      }
    }
  }
};


void TraceScheduler::trace_schedule(CompUnit& unit){
  for(auto& [_, func] : unit.functions()){
    if(func){
      auto body = std::move(func->body_ptr()); //transfer owner
      if(!body){
        continue;
      }
      auto* seq = dynamic_cast<eta::ir::SSeq*>(body.get());
      if(!seq){
        throw std::runtime_error("Reorder failed as function body is not SSeq: " + func->name());
      }
      std::vector<std::unique_ptr<eta::ir::Stmt>> linear_stmts = std::move(seq->stmts()); //transfer owner
      auto blocks = eta::canon::build_blocks(std::move(linear_stmts)); //transfer owner
      auto traced = trace(std::move(blocks)); //transfer owner
      repair_jumps(traced);
      func->body_ptr() = std::make_unique<eta::ir::SSeq>(eta::canon::block_to_stmt(std::move(traced)));
    }
  }
}
}