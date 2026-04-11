#include "assembly.hpp"
#include "frame.hpp"

namespace eta::codegen {

TempList AsmInstr::def() {
  TempList result = Frame::get_implicit_defs(op);

  for (const auto &oper : dst_operands) {
    std::visit(
        [&]<typename T>(const T &o) {
          if constexpr (std::is_same_v<T, RegOper>) {
            result.push_back(o.name);
          }
        },
        oper);
  }

  return result;
}

TempList AsmInstr::use() {
  TempList result = Frame::get_implicit_uses(op);

  // 1. Explicit Source Operands are always uses.
  for (const auto &oper : src_operands) {
    std::visit(
        [&]<typename T>(const T &o) {
          if constexpr (std::is_same_v<T, RegOper>) {
            result.push_back(o.name);
          } else if constexpr (std::is_same_v<T, MemOper>) {
            if (!o.base.name.empty())
              result.push_back(o.base.name);
            if (o.index.has_value())
              result.push_back(o.index.value().name);
          }
        },
        oper);
  }

  // 2. Identify if the opcode is a Two-Address (Read-Modify-Write) instruction.
  // For these, the destination operand is ALSO read before it is written.
  bool is_rmw = false;
  switch (op) {
  case OpCode::ADD:
  case OpCode::SUB:
  case OpCode::IMUL:
  case OpCode::AND:
  case OpCode::OR:
  case OpCode::XOR:
  case OpCode::SHL:
  case OpCode::SHR:
  case OpCode::SAR:
  case OpCode::INC:
  case OpCode::DEC:
  case OpCode::NEG:
  case OpCode::NOT:
    is_rmw = true;
    break;
  default:
    is_rmw = false;
    break;
  }

  // 3. Check Destination Operands
  for (const auto &oper : dst_operands) {
    std::visit(
        [&]<typename T>(const T &o) {
          if constexpr (std::is_same_v<T, MemOper>) {
            // Address calculation ALWAYS requires reading the base and index
            // registers, even if we are only writing to that memory location
            // (e.g., MOV [rax], rbx).
            if (!o.base.name.empty())
              result.push_back(o.base.name);
            if (o.index.has_value())
              result.push_back(o.index.value().name);
          } else if constexpr (std::is_same_v<T, RegOper>) {
            // A register destination is only a use if the instruction modifies
            // it based on its prior value.
            if (is_rmw) {
              result.push_back(o.name);
            }
          }
        },
        oper);
  }

  return result;
}
} // namespace eta::codegen