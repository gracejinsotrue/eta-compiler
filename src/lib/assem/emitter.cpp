#include "ir/ir.hpp"
#include "location_t.hpp"
#include <assem/emitter.hpp>
#include <cstdint>
#include <generator>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <type_traits>
#include <variant>

namespace eta::codegen {

#define SEP "    "
#define INDENT "        "

template <class... Ts> struct overloaded : Ts... {
  using Ts::operator()...;
};
template <class... Ts> overloaded(Ts...) -> overloaded<Ts...>;

inline std::string Emitter::directive(const std::string &command) {
  std::ostringstream s;
  s << INDENT << "." << command;
  return s.str();
}

template <typename First, typename... Args>
std::string Emitter::directive(const std::string &command, First &&first,
                               Args &&...rest) {
  static_assert((std::is_convertible_v<First, std::string>)
                    && (std::is_convertible_v<Args, std::string> && ...),
                "input must be all strings");
  std::ostringstream s;
  s << std::setw(7) << std::left << ("." + command) << " " << first;
  ((s << ", " << std::string(rest)), ...);
  return INDENT + s.str();
}

// clang-format off
inline std::string Emitter::op_tostring(OpCode op) {
  switch (op) {
    case OpCode::MOV: return "mov";
    case OpCode::ADD: return "add";
    case OpCode::SUB: return "sub";
    case OpCode::IMUL: return "imul";
    case OpCode::IDIV: return "idiv";
    case OpCode::CQO: return "cqo";
    case OpCode::LEA: return "lea";
    case OpCode::CMP: return "cmp";
    case OpCode::TEST: return "test";
    case OpCode::AND: return "and";
    case OpCode::OR: return "or";
    case OpCode::XOR: return "xor";
    case OpCode::SHL: return "shl";
    case OpCode::SHR: return "shr";
    case OpCode::SAR: return "sar";
    case OpCode::NEG: return "neg";
    case OpCode::NOT: return "not";
    case OpCode::PUSH: return "push";
    case OpCode::POP: return "pop";
    case OpCode::CALL: return "call";
    case OpCode::RET: return "ret";
    case OpCode::JMP: return "jmp";
    case OpCode::JE: return "je";
    case OpCode::JNE: return "jne";
    case OpCode::JL: return "jl";
    case OpCode::JLE: return "jle";
    case OpCode::JG: return "jg";
    case OpCode::JGE: return "jge";
    case OpCode::JB: return "jb";
    case OpCode::JBE: return "jbe";
    case OpCode::JA: return "ja";
    case OpCode::JAE: return "jae";
    case OpCode::SETE: return "sete";
    case OpCode::SETNE: return "setne";
    case OpCode::SETL: return "setl";
    case OpCode::SETLE: return "setle";
    case OpCode::SETG: return "setg";
    case OpCode::SETGE: return "setge";
    case OpCode::SETB: return "setb";
    case OpCode::LABEL: return "label";
    case OpCode::LEAVE: return "leave";
    case OpCode::MOVZX: return "movzx";
    case OpCode::INC: return "inc";
    case OpCode::DEC: return "dec";  
    default: return "unknown";
  };
}
// clang-format on

std::string Emitter::build_instr(const AsmInstr &instr) {
  std::ostringstream s;
  if (instr.comment.has_value()) {
    s << "# " << *instr.comment << std::endl;
  }
  s << std::setw(7) << std::left
    << ((instr.comment.has_value() ? INDENT : "") + op_tostring(instr.op))
    << " ";
  std::vector<std::string> str_operands;
  auto update_operands = [&str_operands](std::vector<Operand> ops) -> void {
    for (const auto &o : ops) {
      str_operands.emplace_back(std::visit(
          overloaded{
              [](const RegOper &operand) { return operand.to_string(); },
              [](const ImmOper &operand) { return operand.to_string(); },
              [](const MemOper &operand) { return operand.to_string(); },
              [](const LabelOper &operand) { return operand.to_string(); }},
          o));
    }
  };
  update_operands(instr.dst_operands);
  update_operands(instr.src_operands);
  s << eta::ir::join(str_operands, ", ");
  return INDENT + s.str();
}

std::generator<const std::string> Emitter::build() {
  co_yield directive(
      "file",
      std::format("\"{}\"", location_t::get_filename_by_id(file_id, false)));
  co_yield directive("intel_syntax", "noprefix");
  co_yield directive("text");

  // build global & function decls
  for (const AsmFunction &fn : unit->functions) {
    co_yield directive("globl", fn.name());
    co_yield directive("type", fn.name(), "@function");
  }

  for (const AsmFunction &fn : unit->functions) {
    for (const auto &instr : fn.instrs) {
      co_yield std::visit(
          overloaded{[](const AsmLabel &i) -> const std::string {
                       return i.to_string();
                     },
                     [](const AsmInstr &i) -> const std::string {
                       return build_instr(i);
                     }},
          instr);
    }
  }

  co_yield "";
  co_yield directive("data");
  for (const auto &[name, data] : unit->data) {
    // make a label with the name of the global
    co_yield std::format("{}:", name);
    // emit a quad directive for each datum in the data
    for (const uint64_t &datum : data) {
      co_yield directive("quad", std::to_string(datum));
    }
  }
}

void Emitter::write(std::ostream &out) {
  for (const auto &line : build()) {
    out << line << std::endl;
  }
}
} // namespace eta::codegen
