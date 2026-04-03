#pragma once

#include "ir/visitor.hpp"
#include "ir/ir.hpp"
#include <string>

namespace eta::optim {
using namespace eta::ir;

class Substitutor : public ir::Visitor{
private:
    std::string target_;
    uint64_t constant_;
public:
    /* Substitutes constant `c` into uses of temporary v */
    void substitute(Stmt& stm, std::string v, uint64_t c);

    //Nodes where a temporary can appear.
    void visit(Mem &node) override;
    void visit(Move &node) override;
    void visit(CJump &node) override;
    void visit(BinOp &node) override;
    void visit(Phi &node) override;
    void visit(Return2 &node) override;

    void visit(Const &node) override {};
    void visit(Temp &node) override {};
    void visit(Name &node) override {};
    void visit(ESeq &node) override {};
    void visit(ECall &node) override {};
    void visit(ExpStmt &node) override {};
    void visit(Jump &node) override {};
    void visit(Label &node) override {};
    void visit(Return &node) override {};
    void visit(SSeq &node) override {};
    void visit(SCall &node) override {};
    void visit(FuncDecl &node) override {};
    void visit(Data &node) override {};
    void visit(CompUnit &node) override {};
};
}