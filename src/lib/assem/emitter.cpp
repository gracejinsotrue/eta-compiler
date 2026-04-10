#include "assem/frame.hpp"
#include <assem/emitter.hpp>
#include <format>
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

std::string directive(const std::string &command) {
  std::ostringstream s;
  s << "." << command << std::endl;
  return s.str();
}

template <typename First, typename... Args>
std::string directive(const std::string &command, First &&first,
                      Args &&...rest) {
  static_assert((std::is_convertible_v<First, std::string>)
                    && (std::is_convertible_v<Args, std::string> && ...),
                "input must be all strings");
  std::ostringstream s;
  s << std::setw(7) << std::left << ("." + command) << " " << first;
  ((s << ", " << std::string(rest)), ...);
  s << std::endl;
  return s.str();
}

std::generator<const std::string> Emitter::build() {
  co_yield directive("file", "test.eta");
  co_yield directive(".intel_syntax", "noprefix");
  co_yield directive("text");

  // build data headers idk what this looks like yet
  for (const auto &data : unit->data) {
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
                       return INDENT
                              + std::string(
                                  "THIS IS MY INSTRUCTION ok awesome");
                     }},
          instr);
    }
  }
}

void Emitter::write(std::ostream out) {
  for (const auto &line : build()) {
    out << line << std::endl;
  }
}
} // namespace eta::codegen
