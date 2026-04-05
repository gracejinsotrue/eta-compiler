#include "quadruple.hpp"
#include "node_factory.hpp"
#include "backend-utils/fresh_gen.hpp"
#include <vector>
#include <memory>

namespace eta::ir{
using namespace eta::ir::node_factory;

static bool is_atomic(Expr& e){ return e.is_temp() || e.is_const() || e.is_name(); }

std::unique_ptr<Expr> QuadrupleVisitor::do_eseq(std::unique_ptr<Expr>& e){
    std::string t = VarGen::make_temp();
    return eseq(mov(temp(t), std::move(e)), temp(t));
}


void QuadrupleVisitor::quadruple(CompUnit& root) {
    for(auto& [name, func] : root.functions()){
        func->accept(*this);
    }
};

void QuadrupleVisitor::visit(Mem &node) {
    node.expr().accept(*this);
    if(!is_atomic(node.expr())) {
        node.change_address(do_eseq(node.expr_ptr())); // Assuming set_expr exists
    }
};

void QuadrupleVisitor::visit(BinOp &node) {
    node.left().accept(*this);
    node.right().accept(*this);
    if(node.left().is_binop()){
        node.set_left(do_eseq(node.left_ptr()));
    }
    if(node.right().is_binop()){
        node.set_right(do_eseq(node.right_ptr()));
    }
};

void QuadrupleVisitor::visit(ESeq &node) {
    node.stmt().accept(*this);
    node.expr().accept(*this);
}

void QuadrupleVisitor::visit(Move &node) {
    node.dest().accept(*this);
    node.source().accept(*this);
    if(node.dest().is_mem()){
        if(!node.source().is_temp() && !node.source().is_const()){
            node.change_source(do_eseq(node.source_ptr()));
        }
    }
};

void QuadrupleVisitor::visit(CJump &node) {
    node.test().accept(*this);
};

void QuadrupleVisitor::visit(ECall &node) {
    node.target().accept(*this);
    if (!is_atomic(node.target())) {
        node.set_target(do_eseq(node.target_ptr())); 
    }

    for(size_t i = 0; i < node.args().size(); ++i){
        auto& arg = node.args()[i];
        arg->accept(*this);
        
        if(!is_atomic(*arg)){
            node.set_arg(i, do_eseq(node.args()[i])); 
        }
    }
};


void QuadrupleVisitor::visit(Return2 &node) {
    for(size_t i = 0; i < node.exprs().size(); ++i){
        auto& arg = node.exprs()[i];
        arg->accept(*this);
        if(!is_atomic(*arg)){
            node.set_value(i, do_eseq(node.exprs()[i]));
        }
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
    for(size_t i = 0; i < node.args().size(); ++i){
        auto& arg = node.args()[i];
        arg->accept(*this);
        if(!is_atomic(*arg)){
            node.set_arg(i, do_eseq(node.args()[i]));
        }
    }
};

void QuadrupleVisitor::visit(FuncDecl &node){
    node.body().accept(*this);
}


}