#include "trace.hpp"
#include <list>

namespace eta::canon {

using BlockList = std::list<std::unique_ptr<BasicBlock>>;

std::optional<std::string> TraceScheduler::jump_target_label(Jump &jump) {
  // In our lowered IR, jump destinations should be symbolic labels (NAME).
  // We keep this helper defensive so unexpected destinations do not crash.
  if (auto *name = dynamic_cast<Name *>(&jump.label_dest())) {
    return name->name();
  }
  return std::nullopt;
}

BlockList TraceScheduler::trace(BlockList blocks) {
    if (blocks.empty()) return {};

    BlockList ordered;
    // Map of Label -> Iterator in the 'blocks' list
    std::unordered_map<std::string, BlockList::iterator> label_to_it;

    // 1. Initialize the map with all available blocks
    for (auto it = blocks.begin(); it != blocks.end(); ++it) {
        label_to_it[(*it)->label()] = it;
    }

    // 2. Greedy Trace Construction
    while (!blocks.empty()) {
        // Start a new trace with the first available block in the original list
        auto current_it = blocks.begin();
        std::string current_label = (*current_it)->label();
        
        // Move to ordered list and remove from lookup map
        ordered.splice(ordered.end(), blocks, current_it);
        label_to_it.erase(current_label);

        // Follow the trace
        while (true) {
            BasicBlock* last_placed = ordered.back().get();
            auto& terminator = *last_placed->stmts().back();
            std::optional<std::string> next_target = std::nullopt;

            // Determine preference (CJUMP False -> CJUMP True -> JUMP)
            if (auto* cjump = dynamic_cast<ir::CJump*>(&terminator)) {
                if (auto f = cjump->label_f(); f && label_to_it.count(*f)) {
                    next_target = *f;
                } else if (label_to_it.count(cjump->label_t())) {
                    next_target = cjump->label_t();
                }
            } else if (auto* jump = dynamic_cast<ir::Jump*>(&terminator)) {
                if (auto t = jump_target_label(*jump); t && label_to_it.count(*t)) {
                    next_target = *t;
                }
            }

            // Fall-through (Lexical Successor) logic: 
            // In a std::list, if the next block in 'blocks' is the original 
            // successor, it's already at blocks.begin().
            if (!next_target && !blocks.empty()) {
                // You can optionally check if the new blocks.begin() was the 
                // original lexical successor, but greedily taking blocks.begin() 
                // is often the intended behavior for "unconditional" fall-through.
                break; // Or: continue with next_target = blocks.begin()->label
            }

            if (next_target) {
                auto it = label_to_it[*next_target];
                ordered.splice(ordered.end(), blocks, it);
                label_to_it.erase(*next_target);
            } else {
                break; // End of this trace
            }
        }
    }

    return ordered;
}

void TraceScheduler::repair_jumps(BlockList& blocks) {
    for (auto it = blocks.begin(); it != blocks.end(); ++it) {
        auto& current_block = *it;
        if (current_block->empty()) {
            continue;
        }

        // 1. Get the label of the next block (if any) for fall-through checks
        std::string next_label = "";
        auto next_it = std::next(it);
        if (next_it != blocks.end()) {
            next_label = (*next_it)->label();
        }

        auto &terminator_ptr = current_block->give_stmt().back();

        // 2. Handle CJUMP repair
        if (auto *cjump = dynamic_cast<ir::CJump*>(terminator_ptr.get())) {
            auto false_label = cjump->label_f();
            if (!false_label.has_value()) {
                continue; // Already canonicalized or handled
            }

            auto true_label = cjump->label_t();

            if (false_label.value() == next_label) {
                // Case: CJUMP(cond, T, F), Label F  =>  CJUMP(cond, T, null)
                terminator_ptr = CJump::make(std::move(cjump->test_ptr()), true_label, 
                                             std::nullopt);
            } 
            else if (true_label == next_label) {
                // Case: CJUMP(cond, T, F), Label T  =>  CJUMP(!cond, F, null)
                auto negated = BinOp::make(OpType::XOR, std::move(cjump->test_ptr()), 
                                           Const::make(1));
                terminator_ptr = CJump::make(std::move(negated), false_label.value(), 
                                             std::nullopt);
            } 
            else {
                // Case: CJUMP(cond, T, F), Label X  =>  CJUMP(cond, T, null), JUMP(F)
                terminator_ptr = CJump::make(std::move(cjump->test_ptr()), true_label, 
                                             std::nullopt);
                current_block->push_back(Jump::make(Name::make(false_label.value())));
            }
            continue;
        }

        // 3. Handle JUMP repair
        if (auto *jump = dynamic_cast<ir::Jump*>(terminator_ptr.get())) {
            auto target = jump_target_label(*jump);
            // If the jump targets the very next block, it's a redundant fall-through
            if (target.has_value() && target.value() == next_label) {
                current_block->give_stmt().pop_back();
            }
        }
    }
}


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
      std::vector<std::unique_ptr<eta::ir::Stmt>> stm_vec = std::move(seq->stmts());

      std::list<std::unique_ptr<eta::ir::Stmt>> stm_lst(
          std::make_move_iterator(stm_vec.begin()),
          std::make_move_iterator(stm_vec.end())
      );

      auto block_lst = eta::canon::build_blocks(std::move(stm_lst)); //transfer owner

      auto traced = trace(std::move(block_lst)); //transfer owner
      repair_jumps(traced);
      
      func->body_ptr() = std::make_unique<eta::ir::SSeq>(eta::canon::block_to_stmt(std::move(traced)));
    }
  }
}
}