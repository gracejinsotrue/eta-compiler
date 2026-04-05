#pragma once
#include "visitor.hpp"
#include "ir/ir.hpp"
#include <vector>
#include <memory>

namespace eta::ir{
class QuadrupleVisitor : public Visitor {
private:
    std::unique_ptr<Expr> do_eseq(std::unique_ptr<Expr>& e);
    
public:
    void quadruple(CompUnit& root);    
    void visit(Mem &node) override;
    void visit(BinOp &node) override;
    void visit(ESeq &node) override;
    void visit(ECall &node) override;
    void visit(ExpStmt &node) override;
    void visit(Move &node) override;
    void visit(CJump &node) override;
    void visit(Return2 &node) override;
    void visit(SSeq &node) override;
    void visit(SCall &node) override;
    void visit(FuncDecl &node) override;
    
    void visit(CompUnit &node) override{};
    void visit(Const &node) override {};
    void visit(Temp &node) override {};
    void visit(Name &node) override {};
    void visit(Jump &node) override {};
    void visit(Label &node) override {};
    void visit(Return &node) override {};
    void visit(Phi &node) override {};
    void visit(Data &node) override {};
};
}