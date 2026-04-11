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
using Location = std::variant<std::string, codegen::MemOper>;
using Instruction = std::variant<codegen::AsmInstr, codegen::AsmLabel>;

enum class Reg : uint8_t {
  rax, rbx, rcx, rdx, rsi, rdi, rbp, rsp,
  r8,  r9,  r10, r11, r12, r13, r14, r15,
  VIRTUAL
};


class Frame {
private:
  int spill_slots = 0;
  int num_returns = 0;
  std::unordered_set<std::string> used_callee_saved;

  static constexpr std::array<Reg, 6> callee_saved = {
        Reg::rbx, Reg::r12, Reg::r13, Reg::r14, Reg::r15, Reg::rbp
  };

  static constexpr std::array<Reg, 9> caller_saved = {
      Reg::rax, Reg::rcx, Reg::rdx, Reg::rsi, Reg::rdi, 
      Reg::r8,  Reg::r9,  Reg::r10, Reg::r11
  };

  static constexpr std::array<Reg, 14> allocatable = {
      Reg::rax, Reg::rbx, Reg::rcx, Reg::rdx, Reg::rsi, Reg::rdi,
      Reg::r8,  Reg::r9,  Reg::r10, Reg::r11, Reg::r12, Reg::r13, 
      Reg::r14, Reg::r15
  };

  static constexpr std::array<Reg, 6> arg_regs = {
      Reg::rdi, Reg::rsi, Reg::rdx, Reg::rcx, Reg::r8, Reg::r9
  };

public:
  std::string name; 

  Frame(std::string n) : name(n) {}

  /* Get the location of argument: abstract temporary or memory. Called by Tiler. */
  Location get_arg_location(int arg_index) const;

  /* Returns where in memory to spill a temporary. Called by Register allocator. */
  MemOper alloc_spill_slot();

  /* Setter for the set of callee saved registers used. */
  void set_used_callee_saved(std::unordered_set<std::string> regs);

  /* Returns the size of this frame. */
  size_t get_frame_size() const;

  /* Returns the assembly instructions to replace abstract _ARG temporaries with physical ones.*/
  std::vector<Instruction> proc_entry_exit_1(int num_args);

  void proc_entry_exit_2(std::vector<Instruction>& instrs);

  /* Inserts epilogue and prologue */
  std::vector<Instruction> proc_entry_exit_3(const std::vector<Instruction>& body);
  
  static const std::vector<std::string> get_implicit_defs(OpCode op);

  static const std::vector<std::string> get_implicit_uses(OpCode op);

  static constexpr bool is_real_register(Reg temp) {
    return temp != Reg::VIRTUAL && temp != Reg::rsp; 
  }

  static constexpr Reg arg_reg(size_t i) { 
      return arg_regs[i]; 
  }

  static constexpr size_t max_reg_args() { 
      return arg_regs.size(); 
  }

  static constexpr std::string_view to_string(Reg r) {
    constexpr std::array<std::string_view, 16> names = {
        "rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rbp", "rsp",
        "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15"
    };
    if (r == Reg::VIRTUAL) return "VIRTUAL";
    return names[static_cast<uint8_t>(r)];
  }
};
} // namespace eta::codegen