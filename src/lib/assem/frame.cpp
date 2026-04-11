#include "frame.hpp"
#include "assembly.hpp"

namespace eta::codegen {

using RegType = std::variant<temp::Temp, PhysicalReg>;
using RegList = std::vector<RegType>;
using enum PhysicalReg;

std::vector<Instruction> Frame::proc_entry_exit_3(std::vector<Instruction>& body){
  std::vector<Instruction> result;
  result.push_back(AsmLabel{name});
  result.push_back(AsmInstr{OpCode::PUSH, {}, {reg(rbp)}});
  result.push_back(AsmInstr{OpCode::MOV, {reg(rbp)}, {reg(rsp)}});
  result.push_back(AsmInstr{OpCode::SUB, {reg(rsp)}, {imm(get_frame_size())}});
  int offset = -8; // start just below rbp
  for (auto& r : used_callee_saved) {
    result.push_back(AsmInstr{OpCode::MOV, {mem(rbp, std::nullopt, 1, offset)}, {reg(r)}});
    offset -= 8;
  }
  //function label
  //push rbp
  //mov rbp, rsp
  //sub rsp, <frame size> -- 16 byte aligned
}

//Note that location of argument also depends on the number of
//return values of a subroutine this function calls.
//arg_index = 1 to n;
Location Frame::get_arg_location(size_t arg_index) const {
  if(arg_index <= 0) throw std::runtime_error("arg_index <= 0");

  if(num_extra_returns > 0){ //start at rsi;
    //arg1 = rsi, arg2 = rdx, ... , arg5 = r9
    if(arg_index <= 5) return arg_regs[arg_index];

    //arg6 = [rbp + 16], arg7 = [rbp + 24] ...
    long long offset = 16 + (static_cast<long long>(arg_index) - 6) * 8;
    return MemOper{ RegOper{rbp}, std::nullopt, 1, offset };
  }

  //arg1 = rdi, arg2 = rsi, ... , arg6 = r9
  if(arg_index-1 < arg_regs.size()) return arg_regs[arg_index-1];

  //arg7 = [rbp+16], arg8 = [rbp+24] ...
  long long offset = 16 + (static_cast<long long>(arg_index) - 7) * 8;
  return MemOper{ RegOper{rbp}, std::nullopt, 1, offset };
}


Location Frame::get_return_location(size_t ret_index) const {
  if(ret_index <= 0) throw std::runtime_error("ret_index <= 0");
  if(ret_index == 1) return rax;
  if(ret_index == 2) return rdx;
  else {
    //RV3 = [rdi + 8(m-1)], RV4 = [rdi + 8(m-2)], RVm = [rdi] ...
    long long offset = static_cast<long long>(num_extra_returns - 1 - ret_index + 3) * 8;
    return MemOper{ RegOper{rdi}, std::nullopt, 1, offset} ;
  }
}

MemOper Frame::alloc_spill_slot() {
  spill_slots++;
  long long offset = -8LL * spill_slots;
  return MemOper{RegOper{rbp}, std::nullopt, 1, offset};
}

size_t Frame::get_frame_size() const {
  size_t size = spill_slots * 8; //spilled Temps
  size += used_callee_saved.size() * 8; //callee-saved registers
  size += num_extra_returns * 8;
  size += num_extra_args * 8;
  return (size + 15) & ~15; //16 byte alignment requirement.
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