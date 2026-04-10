#ifndef ETA_CODEGEN_EMITTER_HPP
#define ETA_CODEGEN_EMITTER_HPP

#include <assem/assembly.hpp>
#include <generator>
#include <memory>
#include <ostream>

namespace eta::codegen {

class Emitter {
private:
  std::unique_ptr<AsmUnit> unit;

  /// Build the assembly code and output it via a generator
  std::generator<const std::string> build();

  static std::string directive(const std::string &command);
  template <typename First, typename... Args>
  static std::string directive(const std::string &command, First &&first,
                               Args &&...rest);

  static std::string op_tostring(const OpCode &op);
  static std::string build_instr(const AsmInstr &instr);

public:
  Emitter(std::unique_ptr<AsmUnit> unit) : unit(std::move(unit)) {};

  /// Emit generated assembly code into the target stream
  void write(std::ostream out);
};

} // namespace eta::codegen

#endif
