#ifndef __IR_REORDER_HPP__
#define __IR_REORDER_HPP__

#include <optional>
#include "basicblock.hpp"

namespace eta::canon {

using namespace eta::ir;


/** Reorders function IR into canonical traces so control flow is easier to
 * analyze and accepted by the PA4 canonical IR checker.
 *
 * This pass is intentionally function-body scoped: it rewrites only `FuncDecl`
 * nodes and leaves data/constants untouched.
 */
class TraceScheduler {
private:
  //helper
  std::optional<std::string> jump_target_label(Jump &jump);
  std::vector<BasicBlock> trace(std::vector<BasicBlock> blocks);
  void repair_jumps(std::vector<BasicBlock>& blocks);

public:
  void trace_schedule(CompUnit& unit); 
};

}

#endif
