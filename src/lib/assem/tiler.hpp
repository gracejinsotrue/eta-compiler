#pragma once

#include <string>
#include <optional>
#include <unordered_set>
#include "ir/ir.hpp"
#include "assembly.hpp"

namespace eta::codegen {
using namespace eta::ir;

class Tiler : ir::Visitor {
private:
    std::vector<codegen::Instruction> ilist_;
    std::string temp_;

    void munchStm(Stmt& stm){
        stm.accept(*this);
    }
    
    std::string munchExpr(Expr& e){
        e.accept(*this);
        return temp_;
    }

    void emit(codegen::Instruction& instr) {
        ilist_.push_back(std::move(instr));
    }

public:
    std::vector<codegen::Instruction> munch(std::vector<std::unique_ptr<Stmt>> stmts);

    void visit(Const &node) override;
    void visit(Temp &node) override;
    void visit(Mem &node) override;
    void visit(Name &node) override;
    void visit(BinOp &node) override;
    void visit(ESeq &node) override;
    void visit(ECall &node) override;
    void visit(ExpStmt &node) override;
    void visit(Move &node) override;
    void visit(CJump &node) override;
    void visit(Jump &node) override;
    void visit(Label &node) override;
    void visit(Return &node) override;
    void visit(Return2 &node) override;
    void visit(SSeq &node) override;
    void visit(SCall &node) override;
    void visit(Phi &node) override;
    void visit(FuncDecl &node) override;
    void visit(Data &node) override;
    void visit(CompUnit &node) override;
};

}