#include "frame.hpp"
#include "assembly.hpp"

namespace eta::codegen {
MemOper Frame::alloc_local() {
  frame_size += 8;
  return {"rbp", std::nullopt, 0, -frame_size};
};

void Frame::proc_entry_exit(AsmFunction &func,
                            const std::unordered_set<std::string> &used_regs) {

};

const TempList Frame::get_implicit_uses(OpCode op) {
  switch (op) {
  case OpCode::IDIV:
    return {"rax", "rdx"};
  default:
    return {};
  }
};

const TempList Frame::get_implicit_defs(OpCode op) {
  switch (op) {
  case OpCode::IDIV:
    return {"rax", "rdx"};

  case OpCode::IMUL:
    return {"rax", "rdx"};

    //  for shifts the allocator needs to know that rcx gets clobbored

  case OpCode::SHL:
  case OpCode::SHR:
  case OpCode::SAR:
    return {"rcx"};

  case OpCode::CQO:
    return {"rdx"};
  case OpCode::CALL:
    return {"rax", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11"};
  default:
    return {};
  }
};

} // namespace eta::codegen