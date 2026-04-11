#include "assembly.hpp"
#include "frame.hpp"

namespace eta::codegen {

using RegType = std::variant<temp::Temp, PhysicalReg>;
using RegList = std::vector<RegType>;

RegList AsmInstr::def() {
  RegList result = Frame::get_implicit_defs(op);

  for (const auto &oper : dst_operands) {
    std::visit(
        [&]<typename T>(const T &o) {
          if constexpr (std::is_same_v<T, RegOper>) {
            result.push_back(o.reg);
          }
        },
        oper);
  }

  return result;
}

RegList AsmInstr::use() {
    RegList result = Frame::get_implicit_uses(op);

    // 1. Helper for extracting registers from MemOper
    auto add_mem_uses = [&](const MemOper& m) {
        if (m.base.has_value()) {
            result.push_back(m.base->reg);
        }
        if (m.index.has_value()) {
            result.push_back(m.index->reg);
        }
    };

    // 2. Explicit Source Operands
    for (const auto &oper : src_operands) {
        std::visit([&](auto&& o) {
            using T = std::decay_t<decltype(o)>;
            if constexpr (std::is_same_v<T, RegOper>) {
                result.push_back(o.reg);
            } else if constexpr (std::is_same_v<T, MemOper>) {
                add_mem_uses(o);
            }
        }, oper);
    }

    // 3. Identify Two-Address (Read-Modify-Write) instructions
    bool is_rmw = false;
    switch (op) {
        case OpCode::ADD:  case OpCode::SUB: case OpCode::IMUL:
        case OpCode::AND:  case OpCode::OR:  case OpCode::XOR:
        case OpCode::SHL:  case OpCode::SHR: case OpCode::SAR:
        case OpCode::INC:  case OpCode::DEC: case OpCode::NEG:
        case OpCode::NOT:
            is_rmw = true;
            break;
        default:
            is_rmw = false;
    }

    // 4. Check Destination Operands for hidden uses
    for (const auto &oper : dst_operands) {
        std::visit([&](auto&& o) {
            using T = std::decay_t<decltype(o)>;
            if constexpr (std::is_same_v<T, MemOper>) {
                // Address calculation ALWAYS uses the registers
                add_mem_uses(o);
            } else if constexpr (std::is_same_v<T, RegOper>) {
                // If it's ADD rax, rbx -> rax is both used and defined
                if (is_rmw) {
                    result.push_back(o.reg);
                }
            }
        }, oper);
    }

    return result;
};

} // namespace eta::codegen