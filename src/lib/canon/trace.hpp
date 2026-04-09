#ifndef __IR_REORDER_HPP__
#define __IR_REORDER_HPP__

#include "basicblock.hpp"
#include <optional>

namespace eta::canon {

using namespace eta::ir;

/** Reorders function IR into canonical traces so control flow is easier to
 * analyze and accepted by the PA4 canonical IR checker.
 *
 * This pass is intentionally function-body scoped: it rewrites only `FuncDecl`
 * nodes and leaves data/constants untouched.
 */
class TraceScheduler {
  using BlockList = std::list<std::unique_ptr<BasicBlock>>;

private:
  // helper
  std::optional<std::string> jump_target_label(Jump &jump);
  BlockList trace(BlockList blocks);
  void repair_jumps(BlockList &blocks);

public:
  void trace_schedule(CompUnit &unit);
};

} // namespace eta::canon

#endif
