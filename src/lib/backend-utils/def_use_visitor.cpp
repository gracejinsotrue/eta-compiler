#include "def_use_visitor.hpp"

namespace eta::util {

void DefUseVisitor::visit(ir::Temp& node){
    if(node.is_special()) return;
    if(in_def){
        defs_.insert(node.name());
    } else {
        uses_.insert(node.name());
    }
}

void DefUseVisitor::visit(ir::Mem& node){
    node.expr().accept(*this);
}

void DefUseVisitor::visit(ir::BinOp& node){
    node.left().accept(*this);
    node.right().accept(*this);
}

void DefUseVisitor::visit(ir::Move& node){
    if (auto* temp = node.dest().get_temp()) {
        in_def = true;
        temp->accept(*this);
    } else {
        // If it's a Mem, the interior is a USE, even though it's on the LHS
        in_def = false;
        node.dest().accept(*this);
    }

    // Handle Source (always a use)
    in_def = false;
    node.source().accept(*this);
}

void DefUseVisitor::visit(ir::CJump& node){
    in_def = false;
    node.test().accept(*this);
}

void DefUseVisitor::visit(ir::Return2& node){
    for(auto& e : node.exprs()){
        in_def = false;
        e->accept(*this);
    }
}

void DefUseVisitor::visit(ir::SCall& node){
    // defs_.insert("_RV1");
    for(auto& e : node.args()){
        in_def = false;
        e->accept(*this);
    }
}

void DefUseVisitor::visit(ir::Phi& node){
    defs_.insert(node.dest_);
    for(auto& var : node.vars_){
        in_def = false;
        var->accept(*this);
    }
}

std::pair<std::unordered_set<std::string>, std::unordered_set<std::string>> DefUseVisitor::get_def_use(ir::Stmt& node){
    defs_.clear();
    uses_.clear();
    in_def = false;
    node.accept(*this);
    return {std::move(defs_), std::move(uses_)};
}

}