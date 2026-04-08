#include <assem/emitter.hpp>
#include <generator>

namespace eta::codegen {
std::generator<const std::string> Emitter::build() {
  for (const auto &instr : unit->functions) {
    co_yield "lea 67 67";
  }
}

void Emitter::emit(std::ostream out) {
  for (const auto &line : build()) {
    out << line << std::endl;
  }
}
} // namespace eta::codegen
