#include "quadruple.hpp"
#include "node_factory.hpp"
#include <vector>
#include <memory>

namespace eta::ir{

void QuadrupleVisitor::quadruple(CompUnit& root) {};

void QuadrupleVisitor::visit(Mem &node) {};
void QuadrupleVisitor::visit(BinOp &node) {};
void QuadrupleVisitor::visit(ESeq &node) {};
void QuadrupleVisitor::visit(Move &node) {};
void QuadrupleVisitor::visit(CJump &node) {};




void QuadrupleVisitor::visit(ECall &node) {
    node.target().accept(*this);
    for(auto& arg : node.args()){
        arg->accept(*this);
    }
};


void QuadrupleVisitor::visit(Return2 &node) {
    for(auto& arg : node.exprs()){
        arg->accept(*this);
    }
};

void QuadrupleVisitor::visit(ExpStmt &node) {
    node.expr().accept(*this);
};

void QuadrupleVisitor::visit(SSeq &node) {
    for(auto& s : node.stmts()){
        s->accept(*this);
    }
};

void QuadrupleVisitor::visit(SCall &node) {
    for(auto& arg : node.args()){
        arg->accept(*this);
    }
};

}