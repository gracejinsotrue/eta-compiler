#pragma once

#include "asmunit.hpp"
#include "backend-utils/fresh_gen.hpp"
#include "ir/ir.hpp"

namespace eta::codegen {

class Tiler {
private:
  std::vector<Instruction> ilist_;
  Frame* current_frame_ = nullptr;

  /* Appends instruction to the current list of instructions. */
  void emit(Instruction instr) { ilist_.push_back(std::move(instr)); }

  /* Emits instruction mapped to an IR expression tree and returns
   * the name of temporary that stores that result. */
  std::string munchExpr(ir::Expr *e);
  
  /* Emits instruction mapped to an IR statement. */
  void munchStmt(ir::Stmt *s);

    /* Returns a list of instructions for a sequence of IR statements. */
  std::vector<Instruction> munch(const std::vector<std::unique_ptr<ir::Stmt>> &stmts);
public:
  /* Creates an AsmUnit object from IR CompUnit. */
  std::unique_ptr<codegen::AsmUnit> tile(ir::CompUnit& comp);
};

} // namespace eta::codegen