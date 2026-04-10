#include "assem/frame.hpp"
#include <assem/emitter.hpp>
#include <generator>
#include <iomanip>
#include <ir/ir.hpp>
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
  s << "." << command << std::endl;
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
  s << std::endl;
  return INDENT + s.str();
}

std::string Emitter::build_instr(const AsmInstr &instr) {
  std::ostringstream s;
  if (instr.comment.has_value()) {
    s << INDENT << ";" << *instr.comment << std::endl;
  }
  s << std::setw(7) << std::left << op_tostring(instr.op) << " ";
  std::vector<std::string> str_operands;
  auto update_operands = [&str_operands](std::vector<Operand> ops) -> void {
    for (const auto &o : ops) {
      str_operands.emplace_back(std::visit(
          overloaded{
              [](const RegOper &operand) { return operand.to_string(); },
              [](const ImmOper &operand) { return operand.to_string(); },
              [](const MemOper &operand) { return operand.to_string(); }},
          o));
    }
  };
  update_operands(instr.dst_operands);
  update_operands(instr.src_operands);
  s << eta::ir::join(str_operands) << std::endl;
  return INDENT + s.str();
}

std::generator<const std::string> Emitter::build() {
  co_yield directive("file", "test.eta");
  co_yield directive(".intel_syntax", "noprefix");
  co_yield directive("text");

  // build data headers idk what this looks like yet
  for (const auto &data : unit->data) {
    auto a = data; // TODO: no more
    // do something i dont knowwwwwwwwwwwwwwwww
  }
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
}

void Emitter::write(std::ostream out) {
  for (const auto &line : build()) {
    out << line;
  }
  out << std::endl;
}
} // namespace eta::codegen
