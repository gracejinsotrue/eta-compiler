#ifndef __CODEGEN_ASSEMBLY_HPP__
#define __CODEGEN_ASSEMBLY_HPP__

#include <cstdint>
#include <string>
#include <vector>

namespace eta::codegen {

// x86-64 opcodes used in abstract assembly
enum class OpCode {
  MOV,
  ADD,
  SUB,
  IMUL,
  IDIV,
  CQO,
  LEA,
  CMP,
  TEST,
  AND,
  OR,
  XOR,
  SHL,
  SHR,
  SAR,
  NEG,
  NOT,
  PUSH,
  POP,
  CALL,
  RET,
  JMP,
  JE,
  JNE,
  JL,
  JLE,
  JG,
  JGE,
  JB,
  JBE,
  JA,
  JAE,
  SETE,
  SETNE,
  SETL,
  SETLE,
  SETG,
  SETGE,
  SETB,
  LABEL,
  LEAVE,
  MOVZX,
  INC,
  DEC,
};

// Memory operand: [base + index*scale + disp]
// When label is non-empty, represents RIP-relative: [label + rip + disp]
struct MemOperand {
  std::string base;  // register name, or empty
  std::string index; // register name, or empty
  int scale = 1;     // 1, 2, 4, or 8
  int64_t disp = 0;
  std::string label; // symbolic label for RIP-relative addressing
};

// A single operand in an instruction
struct Operand {
  enum Kind { REG, IMM, MEM, LABEL_REF };
  Kind kind;

  std::string name;   // for REG (register name) and LABEL_REF (label name)
  int64_t imm = 0;    // for IMM
  MemOperand mem;      // for MEM

  static Operand reg(const std::string &name) {
    return {REG, name, 0, {}};
  }
  static Operand imm_val(int64_t val) {
    return {IMM, "", val, {}};
  }
  static Operand mem_op(const MemOperand &m) {
    return {MEM, "", 0, m};
  }
  static Operand label(const std::string &name) {
    return {LABEL_REF, name, 0, {}};
  }

  // Convenience: simple memory [base + disp]
  static Operand mem_base_disp(const std::string &base, int64_t disp) {
    return {MEM, "", 0, {base, "", 1, disp}};
  }
  // Convenience: scaled memory [base + index*scale + disp]
  static Operand mem_full(const std::string &base, const std::string &index,
                          int scale, int64_t disp) {
    return {MEM, "", 0, {base, index, scale, disp}};
  }
  // Convenience: simple memory [base]
  static Operand mem_base(const std::string &base) {
    return mem_base_disp(base, 0);
  }
  // Convenience: RIP-relative memory [label + rip + disp]
  static Operand mem_label(const std::string &label, int64_t disp = 0) {
    return {MEM, "", 0, {"", "", 1, disp, label}};
  }
};

// A single abstract assembly instruction
struct Instruction {
  OpCode op;
  std::vector<Operand> operands; // Intel order: dest, src
  std::string comment;           // optional debug comment

  // Convenience constructors
  static Instruction make(OpCode op) { return {op, {}, ""}; }
  static Instruction make(OpCode op, Operand a) { return {op, {a}, ""}; }
  static Instruction make(OpCode op, Operand a, Operand b) {
    return {op, {a, b}, ""};
  }
  static Instruction with_comment(OpCode op, std::vector<Operand> ops,
                                  const std::string &comment) {
    return {op, std::move(ops), comment};
  }
  static Instruction make_label(const std::string &name) {
    return {OpCode::LABEL, {Operand::label(name)}, ""};
  }
};

// Abstract assembly for one function
struct AsmFunction {
  std::string name;
  std::vector<Instruction> instrs;
  size_t num_temps = 0; // filled in by register allocator
};

// Abstract assembly for a full compilation unit
struct AsmUnit {
  std::vector<AsmFunction> functions;
  // data segments: (label, values)
  std::vector<std::pair<std::string, std::vector<uint64_t>>> data;
  std::vector<std::pair<std::string, std::vector<uint64_t>>> constants;
};

// Set of real x86-64 register names
inline bool is_real_register(const std::string &name) {
  static const char *regs[] = {
      "rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rsp", "rbp",
      "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15",
      "al",  "bl",  "cl",  "dl",  "sil", "dil", "spl", "bpl",
      "r8b", "r9b", "r10b","r11b","r12b","r13b","r14b","r15b",
      "eax", "ebx", "ecx", "edx", "esi", "edi", "esp", "ebp",
  };
  for (auto *r : regs) {
    if (name == r)
      return true;
  }
  return false;
}

// Argument registers in System V order
inline const std::string &arg_reg(size_t i) {
  static const std::string regs[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
  return regs[i];
}

constexpr size_t MAX_REG_ARGS = 6;

} // namespace eta::codegen

#endif
