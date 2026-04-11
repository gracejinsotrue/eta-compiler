#ifndef __CODEGEN_ASSEMBLY_HPP__
#define __CODEGEN_ASSEMBLY_HPP__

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

/* A type for register operand */
struct RegOper {
  std::string name;
  std::string to_string() const { return name; }
};

/* A type for immediate operand */
struct ImmOper {
  int64_t imm;
  std::string to_string() const { return std::to_string(imm); }
};

/* A type for memory operand: [base + index*scale + disp] */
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

/* Type alias for three operands */
using Operand = std::variant<RegOper, ImmOper, MemOper>;

/* A single instruction of assembly */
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

/* An assembly for label. */
struct AsmLabel {
  std::string name;
  std::string to_string() const { return name + ":"; }
};


// Factory functions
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
