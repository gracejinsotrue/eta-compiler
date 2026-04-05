#include "subsitutor.hpp"

namespace eta::util {

void Substitutor::substitute(Stmt& stm, std::string v, uint64_t c){
    if(target_.starts_with("_ARG")) return;
    if(target_.starts_with("_RV")) return;
    target_ = v;
    constant_ = c;
    stm.accept(*this);
}

void Substitutor::visit(Move& node){
    if(auto* tmp = node.source().get_temp()){
        if(tmp->name() == target_) node.change_source(ir::Const::make(constant_));
    } else {
        node.source().accept(*this);
    }

    if (!node.dest().is_temp()) { //mem
        node.dest().accept(*this);
    }
}

void Substitutor::visit(Mem& node){
    if (auto* tmp = node.expr().get_temp()) {
        if (tmp->name() == target_) node.change_address(ir::Const::make(constant_));
    } else {
        node.expr().accept(*this);
    }
}

void Substitutor::visit(BinOp& node){
    if (auto* tmp = node.left().get_temp()) {
        if (tmp->name() == target_) node.set_left(ir::Const::make(constant_));
    } else {
        node.left().accept(*this);
    }

    if (auto* tmp = node.right().get_temp()) {
        if (tmp->name() == target_) node.set_right(ir::Const::make(constant_));
    } else {
        node.right().accept(*this);
    }
}


void Substitutor::visit(Phi &node) {
    // Phi functions have multiple operands. We check all of them.
    for (size_t i = 0; i < node.vars_.size(); ++i) {
        if (auto* tmp = node.vars_[i]->get_temp()) {
            if (tmp->name() == target_) {
                node.set_oper(ir::Const::make(constant_), i);
            }
        } else {
            node.vars_[i]->accept(*this);
        }
    }
}

void Substitutor::visit(Return2 &node){
    auto& exprs = node.exprs();
    for(size_t i = 0; i < exprs.size(); i++){
        ir::Expr* e = exprs[i].get();
        if (auto* tmp = e->get_temp()) {
            if (tmp->name() == target_) node.set_value(ir::Const::make(constant_), i);
        } else {
            e->accept(*this);
        }
    }
}

void Substitutor::visit(CJump &node){
    if(auto* tmp = node.test().get_temp()){
        if (tmp->name() == target_) node.change_test(ir::Const::make(constant_));
    } else {
        node.test().accept(*this);
    }
}

void Substitutor::visit(SCall &node){
    auto& args = node.args();
    for(size_t i = 0; i < args.size(); i++){
        if(auto* tmp = args[i]->get_temp()){
            if (tmp->name() == target_) node.set_arg(ir::Const::make(constant_), i);
        } else {
            args[i]->accept(*this);
        }
    }
}

// void visit(Const &node) override {};
// void visit(Temp &node) override {};
// void visit(Mem &node) override {};
// void visit(Name &node) override {};
// void visit(BinOp &node) override {};
// void visit(ESeq &node) override {};
// void visit(ECall &node) override {};
// void visit(ExpStmt &node) override {};
// void visit(Move &node) override {};
// void visit(CJump &node) override {};
// void visit(Jump &node) override {};
// void visit(Label &node) override {};
// void visit(Return &node) override {};
// void visit(Return2 &node) override {};
// void visit(SSeq &node) override {};
// void visit(SCall &node) override {};
// void visit(Phi &node) override {};
// void visit(FuncDecl &node) override {};
// void visit(Data &node) override {};
// void visit(CompUnit &node) override {};

}