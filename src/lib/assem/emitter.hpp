#ifndef ETA_CODEGEN_EMITTER_HPP
#define ETA_CODEGEN_EMITTER_HPP

#include "asmunit.hpp"
#include <cstdint>
#include <generator>
#include <memory>
#include <ostream>

namespace eta::codegen {

class Emitter {
private:
  std::unique_ptr<AsmUnit> unit;
  uint16_t file_id;

  /// Build the assembly code and output it via a generator
  std::generator<const std::string> build();

  static std::string directive(const std::string &command);
  // Create a string representing a directive with variadic parameters
  template <typename First, typename... Args>
  static std::string directive(const std::string &command, First &&first,
                               Args &&...rest);

  // Convert an ASM opcode into a string representation
  static std::string op_tostring(OpCode op);
  // Convert a whole ASM instruction into a string
  static std::string build_instr(const AsmInstr &instr);

public:
  // Make an emitter from the given file ID and ASM Unit
  Emitter(uint16_t file_id, std::unique_ptr<AsmUnit> unit)
      : unit(std::move(unit)), file_id(file_id) {};

  /// Emit generated assembly code into the target stream
  void write(std::ostream &out);
};

} // namespace eta::codegen

#endif
