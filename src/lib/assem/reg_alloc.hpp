#pragma once

#include "asmunit.hpp"
#include "frame.hpp"
#include "backend-utils/fresh_gen.hpp"
#include <string>
#include <unordered_map>
#include <vector>

namespace eta::codegen {

using RegType = std::variant<temp::Temp, PhysicalReg>;
using RegList = std::vector<RegType>;

// Trivial register allocator: spills every abstract temp to a stack slot and
// uses three scratch registers (r10, r11, r12) to shuttle values for each
// instruction. r12 is callee-saved, so it is saved at function entry and
// restored at function exit.
//
// Invariant: the tiler never emits r10, r11, or r12 explicitly.
class TrivialRegAlloc {
public:
  void allocate(AsmUnit &unit);

private:
  void allocate_func(AsmFunction &func);
  void rewrite_instr(AsmInstr &instr, std::vector<Instruction> &out);

  // Per-function state (reset at the start of each function)
  Frame *frame_ = nullptr;
  std::unordered_map<temp::Temp, MemOper> slot_map_;

  // Get or create a stack slot for an abstract register
  MemOper get_slot(const temp::Temp &name);

  // True if `name` is non-empty and not a physical register
  bool is_abstract(const RegType &reg) const;

  static constexpr std::array<PhysicalReg, 3> SCRATCH = {
    PhysicalReg::r10, PhysicalReg::r11, PhysicalReg::r12
};
  static constexpr size_t NUM_SCRATCH = 3;
};

} // namespace eta::codegen
