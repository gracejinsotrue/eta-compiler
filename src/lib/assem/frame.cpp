#include "frame.hpp"
#include "assembly.hpp"

namespace eta::codegen {

using RegType = std::variant<temp::Temp, PhysicalReg>;
using RegList = std::vector<RegType>;
using enum PhysicalReg;

Location Frame::get_arg_location(int arg_index) const {
  throw std::runtime_error("get_arg_location not implemented");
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