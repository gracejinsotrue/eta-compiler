/**
 * Frame class represents the activation record of a single function invocation.
 * It accumulates stack-related informations *specific to the target machine and
 * ABI rules*.
 *
 * FYI: The reason static const vectors are inside functions is to avoide
 * undefined behavior when the static members are accessed before initialization
 * (C++ niche thing). Probably doesn't matter.
 */

#pragma once

#include <algorithm>
#include <string>
#include <unordered_set>
#include <vector>
#include <variant>
#include <array>
#include "assembly.hpp"


namespace eta::codegen {
  
/* Location of a value: abstract temporary or inside the memory. */  
using Instruction = std::variant<codegen::AsmInstr, codegen::AsmLabel>;
using RegType = std::variant<temp::Temp, PhysicalReg>;
using RegList = std::vector<RegType>;
using enum PhysicalReg;
using Location = std::variant<RegType, codegen::MemOper>;


class Frame {
private:
  int spill_slots = 0;
  int num_returns = 0;
  std::unordered_set<PhysicalReg> used_callee_saved;

  static constexpr std::array<PhysicalReg, 6> callee_saved = {
        rbx, r12, r13, r14, r15, rbp
  };

  static constexpr std::array<PhysicalReg, 9> caller_saved = {
      rax, rcx, rdx, rsi, rdi, 
      r8,  r9,  r10, r11
  };

  static constexpr std::array<PhysicalReg, 14> allocatable = {
      rax, rbx, rcx, rdx, rsi, rdi,
      r8,  r9,  r10, r11, r12, r13, 
      r14, r15
  };

  static constexpr std::array<PhysicalReg, 6> arg_regs = {
      rdi, rsi, rdx, rcx, r8, r9
  };

public:
  std::string name; 

  Frame(std::string n) : name(n) {}

  /* Get the location of argument: abstract temporary or memory. Called by Tiler. */
  Location get_arg_location(int arg_index) const;

  /* Returns where in memory to spill a temporary. Called by Register allocator. */
  MemOper alloc_spill_slot();

  /* Setter for the set of callee saved registers used. */
  void set_used_callee_saved(std::unordered_set<PhysicalReg>& regs) { used_callee_saved = std::move(regs); }

  /* Returns the size of this frame. */
  size_t get_frame_size() const;

  /* Returns the assembly instructions to replace abstract _ARG temporaries with physical ones.*/
  std::vector<Instruction> proc_entry_exit_1(int num_args);

  void proc_entry_exit_2(std::vector<Instruction>& instrs);

  /* Inserts epilogue and prologue */
  std::vector<Instruction> proc_entry_exit_3(const std::vector<Instruction>& body);
  
  static const RegList get_implicit_defs(OpCode op);

  static const RegList get_implicit_uses(OpCode op);

  static constexpr bool is_real_register(PhysicalReg temp) {
    return temp != VIRTUAL && temp != rsp; 
  }

  static constexpr PhysicalReg arg_reg(size_t i) { 
      return arg_regs[i]; 
  }

  static constexpr int max_reg_args() { 
      return arg_regs.size(); 
  }
};
} // namespace eta::codegen