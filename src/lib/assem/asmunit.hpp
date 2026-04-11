#pragma once

#include "assembly.hpp"
#include "frame.hpp"
#include <variant>

namespace eta::codegen {
using Instruction = std::variant<AsmInstr, AsmLabel>;
class AsmFunction {
public:
  Frame frame;
  std::vector<Instruction> instrs;
  size_t num_temps = 0; // filled in by register allocator
  std::string name() const { return frame.name; }
};

// Abstract assembly for a full compilation unit
struct AsmUnit {
  std::vector<AsmFunction> functions;
  // data segments: (label, values)
  std::vector<std::pair<std::string, std::vector<uint64_t>>> data;
};
} // namespace eta::codegen