#ifndef __CODEGEN_ASSEMBLY_HPP__
#define __CODEGEN_ASSEMBLY_HPP__

#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include <variant>
#include <unordered_set>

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
  RegOper index;
  uint8_t scale;
  int64_t disp;
  std::string to_string() { return "[]"; }
};

using Operand = std::variant<RegOper, ImmOper, MemOper>;
struct AsmInstr {
  OpCode op;
  std::vector<Operand> src_operands;
  std::vector<Operand> dst_operands;
  std::optional<std::string> comment;

  TempList def() {
    TempList result = ImplicitRegisterInfo::get_implicit_defs(op);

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
    TempList result = ImplicitRegisterInfo::get_implicit_uses(op);
    //sources
    for (const auto& oper : src_operands) {
        std::visit([&](const auto& o) {
            using T = std::decay_t<decltype(o)>;
            if constexpr (std::is_same_v<T, RegOper>) {
                result.push_back(o.name);
            } else if constexpr (std::is_same_v<T, MemOper>) {
                if (!o.base.name.empty())  result.push_back(o.base.name);
                if (!o.index.name.empty()) result.push_back(o.index.name);
            }
        }, oper);
    }
    //mem dest uses
    for (const auto& oper : dst_operands) {
        std::visit([&](const auto& o) {
            using T = std::decay_t<decltype(o)>;
            if constexpr (std::is_same_v<T, MemOper>) {
                if (!o.base.name.empty())  result.push_back(o.base.name);
                if (!o.index.name.empty()) result.push_back(o.index.name);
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
    static const std::unordered_set<std::string> regs = {
        "rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rsp", "rbp",
        "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15",
        "al",  "bl",  "cl",  "dl",  "sil", "dil", "spl", "bpl",
        "r8b", "r9b", "r10b","r11b","r12b","r13b","r14b","r15b",
        "eax", "ebx", "ecx", "edx", "esi", "edi", "esp", "ebp"
    };
    return regs.find(name) != regs.end();
}

// Argument registers in System V order
inline const std::string &arg_reg(size_t i) {
  static const std::string regs[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
  return regs[i];
}

struct ImplicitRegisterInfo {
    static TempList get_implicit_defs(OpCode op) {
        switch (op) {
            case OpCode::IDIV: 
                return {"rax", "rdx"};
            case OpCode::CQO:  
                return {"rdx"};
            case OpCode::CALL: 
                return {"rax", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11"};
            default: 
                return {};
        }
    }

    static TempList get_implicit_uses(OpCode op) {
        switch (op) {
            case OpCode::IDIV: 
                return {"rax", "rdx"};
            default: 
                return {}; 
        }
    }
};

constexpr size_t MAX_REG_ARGS = 6;

} // namespace eta::codegen

#endif
