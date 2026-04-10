#pragma once

#include "assembly.hpp"
#include "backend-utils/fresh_gen.hpp"
#include "ir/ir.hpp"

namespace eta::codegen {

class Tiler {
private:
  std::vector<Instruction> ilist_;
  size_t temp_counter_ = 0;

  void emit(Instruction instr) { ilist_.push_back(std::move(instr)); }

  std::string munchExpr(ir::Expr *e);
  void munchStmt(ir::Stmt *s);

public:
  // entry point
  std::vector<Instruction>
  munch(const std::vector<std::unique_ptr<ir::Stmt>> &stmts) {
    for (const auto &stmt : stmts) {
      munchStmt(stmt.get());
    }
    return std::move(ilist_);
  }

  std::unique_ptr<codegen::AsmUnit> tile(ir::CompUnit& comp){
    auto root = std::make_unique<codegen::AsmUnit>();

    for(auto& [name, val] : comp.data()){
      root->data.push_back({val.name(), val.data()});
    };

    for(auto& [og_name, decl] : comp.functions()){
      auto& body = decl->body();
      auto* seq = dynamic_cast<eta::ir::SSeq *>(&body);
      std::vector<std::unique_ptr<eta::ir::Stmt>>& linear_stmts = seq->stmts();
      auto ilist = munch(linear_stmts);
      codegen::AsmFunction func = {.frame = {decl->name()}, .instrs=std::move(ilist)};
      std::cout << decl->name() << std::endl;
      root->functions.push_back(std::move(func));
    }

    return root;
  }
};

} // namespace eta::codegen