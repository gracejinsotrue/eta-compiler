#ifndef __CODEGEN_ASSEMBLY_HPP__
#define __CODEGEN_ASSEMBLY_HPP__

#include "frame.hpp"
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_set>
#include <variant>
#include <vector>

namespace eta::codegen {
using TempList = std::vector<std::string>;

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

struct RegOper {
  std::string name;
  std::string to_string() const { return name; }
};

struct ImmOper {
  int64_t imm;
  std::string to_string() const { return std::to_string(imm); }
};

// Memory operand: [base + index*scale + disp]
// When label is non-empty, represents RIP-relative: [label + rip + disp]
struct MemOper {
  RegOper base;
  std::optional<RegOper> index;
  uint8_t scale;
  int64_t disp;
  std::string to_string() const {
    std::string res = "[";
    if (!base.name.empty()) {
      res += base.name;
    }

    if (index.has_value()) {
      if (!base.name.empty())
        res += " + ";
      res += index.value().name;
      if (scale > 1) {
        res += "*" + std::to_string(scale);
      }
    }

    if (disp != 0) {
      if (disp > 0 && (!base.name.empty() || index.has_value())) {
        res += " + ";
      } else if (disp < 0) {
        res += " - ";
      }
      res += std::to_string(std::abs(disp));
    }

    res += "]";
    return res;
  }
};

using Operand = std::variant<RegOper, ImmOper, MemOper>;
struct AsmInstr {
  OpCode op;
  std::vector<Operand> src_operands;
  std::vector<Operand> dst_operands;
  std::optional<std::string> comment;

  TempList def();
  TempList use();

  AsmInstr(OpCode op, std::vector<Operand> dst = {},
           std::vector<Operand> src = {},
           std::optional<std::string> cmt = std::nullopt)
      : op(op), src_operands(std::move(src)), dst_operands(std::move(dst)),
        comment(std::move(cmt)) {}

  std::string to_string();
};

struct AsmLabel {
  std::string name;
  std::string to_string() const { return name + ":"; }
};

// Abstract assembly for one function
using Instruction = std::variant<AsmInstr, AsmLabel>;
class AsmFunction {
public:
  Frame frame;
  std::vector<Instruction> instrs;
  size_t num_temps = 0; // filled in by register allocator
  std::string name() const { return frame.name; }
};

// Abstract assembly for a full compilation unit
struct AsmUnit {
  std::vector<AsmFunction> functions;
  // data segments: (label, values)
  std::vector<std::pair<std::string, std::vector<uint64_t>>> data;
  std::vector<std::pair<std::string, std::vector<uint64_t>>> constants;
};

// Factory
inline Operand reg(std::string name) { return RegOper{std::move(name)}; }

inline Operand imm(int64_t val) { return ImmOper{val}; }

// [base + disp]
inline Operand mem(std::string base, int64_t disp = 0) {
  return MemOper{RegOper{std::move(base)}, std::nullopt, 1, disp};
}

// [base + index*scale + disp]
inline Operand mem(std::string base, std::string index, uint8_t scale,
                   int64_t disp = 0) {
  return MemOper{RegOper{std::move(base)}, RegOper{std::move(index)}, scale,
                 disp};
}

} // namespace eta::codegen

#endif
