#pragma once

#include "assembly.hpp"
#include "ir/ir.hpp"
#include "backend-utils/fresh_gen.hpp"

namespace eta::codegen {

class Tiler {
private:
    std::vector<Instruction> ilist_;
    size_t temp_counter_ = 0;

    void emit(Instruction instr) {
        ilist_.push_back(std::move(instr));
    }

    std::string munchExpr(ir::Expr* e);
    void munchStmt(ir::Stmt* s);

public:
    //entry point
    std::vector<Instruction> munch(const std::vector<std::unique_ptr<ir::Stmt>>& stmts) {
        for (const auto& stmt : stmts) {
            munchStmt(stmt.get());
        }
        return std::move(ilist_);
    }
};

}