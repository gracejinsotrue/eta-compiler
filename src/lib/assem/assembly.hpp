#ifndef __CODEGEN_ASSEMBLY_HPP__
#define __CODEGEN_ASSEMBLY_HPP__

#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include <variant>
#include <unordered_set>
#include "frame.hpp"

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
  std::string to_string() { return name; }
};

struct ImmOper {
  int64_t imm;
  std::string to_string() { return std::to_string(imm); }
};

// Memory operand: [base + index*scale + disp]
// When label is non-empty, represents RIP-relative: [label + rip + disp]
struct MemOper {
  RegOper base;
  std::optional<RegOper> index;
  uint8_t scale;
  int64_t disp;
  std::string to_string() { return "[??]"; } //TODO
};

using Operand = std::variant<RegOper, ImmOper, MemOper>;
struct AsmInstr {
  OpCode op;
  std::vector<Operand> src_operands;
  std::vector<Operand> dst_operands;
  std::optional<std::string> comment;

  TempList def() {
    TempList result = Frame::get_implicit_defs(op);

    for (const auto& oper : dst_operands) {
      std::visit([&](const auto& o) {
        using T = std::decay_t<decltype(o)>; //boilerplate
        if constexpr (std::is_same_v<T, RegOper>) {
          result.push_back(o.name);
        }
      }, oper);
    }

    return result;
  }

  TempList use() {
    TempList result = Frame::get_implicit_uses(op);
    //sources
    for (const auto& oper : src_operands) {
        std::visit([&](const auto& o) {
            using T = std::decay_t<decltype(o)>;
            if constexpr (std::is_same_v<T, RegOper>) {
                result.push_back(o.name);
            } else if constexpr (std::is_same_v<T, MemOper>) {
                if (!o.base.name.empty())  result.push_back(o.base.name);
                if (o.index.has_value()) result.push_back(o.index.value().name);
            }
        }, oper);
    }
    //mem dest uses
    for (const auto& oper : dst_operands) {
        std::visit([&](const auto& o) {
            using T = std::decay_t<decltype(o)>;
            if constexpr (std::is_same_v<T, MemOper>) {
                if (!o.base.name.empty())  result.push_back(o.base.name);
                if (o.index.has_value()) result.push_back(o.index.value().name);
            }
        }, oper);
    }

    return result;
  }
  TempList jumps() { return {}; } //TODO

};


struct AsmLabel {
  std::string name;
  std::string to_string() { return name + ":"; }
};

// Abstract assembly for one function
using Instruction = std::variant<AsmInstr, AsmLabel>;
struct AsmFunction {
  Frame frame;
  std::vector<Instruction> instrs;
  size_t num_temps = 0; // filled in by register allocator
  std::string name() { return frame.name; }
};

// Abstract assembly for a full compilation unit
struct AsmUnit {
  std::vector<AsmFunction> functions;
  // data segments: (label, values)
  std::vector<std::pair<std::string, std::vector<uint64_t>>> data;
  std::vector<std::pair<std::string, std::vector<uint64_t>>> constants;
};

} // namespace eta::codegen

#endif
