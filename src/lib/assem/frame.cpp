#include "frame.hpp"
#include "assembly.hpp"

namespace eta::codegen {

using RegType = std::variant<temp::Temp, PhysicalReg>;
using RegList = std::vector<RegType>;
using enum PhysicalReg;

void proc_entry_exit_3(std::vector<Instruction &> &body) {
  // function label
  // push rbp
  // mov rbp, rsp
  // sub rsp, <frame size> -- 16 byte aligned
  // push callee-saved registers
}

// arg_index = 1 to n;
Location Frame::get_arg_location(size_t arg_index) const {
  if (arg_index <= 0)
    throw std::runtime_error("arg_index is less than 0");
  if (arg_index - 1 < arg_regs.size()) {
    return arg_reg(arg_index - 1);
  } else {
    long long offset = 16 + (static_cast<long long>(arg_index) - 7) * 8;
    return MemOper{RegOper{rbp}, std::nullopt, 1, offset};
  }
}

MemOper Frame::alloc_spill_slot() {
  spill_slots++;
  long long offset = -8LL * spill_slots;
  return MemOper{RegOper{rbp}, std::nullopt, 1, offset};
}

// TODO: increase frame size for returns.
size_t Frame::get_frame_size() const {
  size_t size = spill_slots * 8;        // spilled Temps
  size += used_callee_saved.size() * 8; // callee-saved registers
  return (size + 15) & ~15;             // 16 byte alignment requirement.
}

const RegList Frame::get_implicit_uses(OpCode op) {
  switch (op) {
  case OpCode::IDIV:
    return {rax, rdx};
  default:
    return {};
  }
};

const RegList Frame::get_implicit_defs(OpCode op) {
  switch (op) {
  case OpCode::IDIV:
    return {rax, rdx};

  case OpCode::IMUL:
    return {rax, rdx};

    //  for shifts the allocator needs to know that rcx gets clobbored

  case OpCode::SHL:
  case OpCode::SHR:
  case OpCode::SAR:
    return {rcx};

  case OpCode::CQO:
    return {rdx};
  case OpCode::CALL:
    return {rax, rcx, rdx, rsi, rdi, r8, r9, r10, r11};
  default:
    return {};
  }
};

} // namespace eta::codegen