#ifndef __CODEGEN_ASSEMBLY_HPP__
#define __CODEGEN_ASSEMBLY_HPP__

#include "backend-utils/fresh_gen.hpp"
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_set>
#include <variant>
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

enum class PhysicalReg : uint8_t {
  rax,
  rbx,
  rcx,
  rdx,
  rsi,
  rdi,
  rbp,
  rsp,
  r8,
  r9,
  r10,
  r11,
  r12,
  r13,
  r14,
  r15,
  VIRTUAL
};

inline constexpr std::string_view reg_to_string(PhysicalReg r) {
  constexpr std::array<std::string_view, 16> names
      = {"rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rbp", "rsp",
         "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15"};
  if (r == PhysicalReg::VIRTUAL)
    return "VIRTUAL";
  return names[static_cast<uint8_t>(r)];
}

using RegType = std::variant<temp::Temp, PhysicalReg>;
using RegList = std::vector<RegType>;

/* A type for register operand */
struct RegOper {
  std::variant<temp::Temp, PhysicalReg> reg;

  std::string to_string() const {
    return std::visit(
        [](auto &&arg) -> std::string {
          using T = std::decay_t<decltype(arg)>;
          if constexpr (std::is_same_v<T, temp::Temp>) {
            return arg.to_string();
          } else if constexpr (std::is_same_v<T, PhysicalReg>) {
            std::string s{codegen::reg_to_string(arg)};
            return s;
          }
          return "";
        },
        reg);
  }
};

/* A type for immediate operand */
struct ImmOper {
  int64_t imm;
  std::string to_string() const { return std::to_string(imm); }
};

/* A type for memory operand: [base + index*scale + disp] */
struct MemOper {
  std::optional<RegOper> base;
  std::optional<RegOper> index;
  uint8_t scale = 1;
  int64_t disp = 0;
  std::optional<std::string> label;

  std::string to_string() const {
    if(label){
      if(disp > 0){
        return "[" + label.value() + std::to_string(disp) + "]";
      } else {
        return "[" + label.value() + "]";
      }
    };

    std::string res = "[";
    bool has_reg = false;

    if (base) {
      res += base->to_string();
      has_reg = true;
    }

    if (index) {
      if (has_reg)
        res += " + ";
      res += index->to_string();
      if (scale > 1)
        res += "*" + std::to_string(scale);
      has_reg = true;
    }

    if (disp != 0) {
      if (disp > 0 && has_reg) {
        res += " + " + std::to_string(disp);
      } else if (disp < 0 && has_reg) {
        res += " - " + std::to_string(std::abs(disp));
      } else {
        // Handles absolute addresses like [-8] or [0x123]
        res += std::to_string(disp);
      }
    } else if (!has_reg) {
      res += "0"; // Case for [0]
    }

    return res + "]";
  }
};
struct LabelOper {
  std::string name;
  std::string to_string() const { return name; }
};

/* Type alias for three operands */
using Operand = std::variant<RegOper, ImmOper, MemOper, LabelOper>;

/* A single instruction of assembly */
struct AsmInstr {
  OpCode op;
  std::vector<Operand> src_operands;
  std::vector<Operand> dst_operands;
  std::optional<std::string> comment; // more canonically label

  RegList def();
  RegList use();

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
inline Operand reg(RegType r) { return RegOper{std::move(r)}; }

inline Operand imm(int64_t val) { return ImmOper{val}; }

inline Operand mem(std::optional<RegType> base, std::optional<RegType> index,
                   uint8_t scale, int64_t disp) {

  auto wrap = [](std::optional<RegType> &r) -> std::optional<RegOper> {
    if (!r)
      return std::nullopt;
    return RegOper{std::move(*r)};
  };

  return MemOper{
      .base = wrap(base), .index = wrap(index), .scale = scale, .disp = disp};
}

} // namespace eta::codegen

#endif
