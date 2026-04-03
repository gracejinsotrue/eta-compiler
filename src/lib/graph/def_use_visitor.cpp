#include "def_use_visitor.hpp"

namespace eta::graph {

void DefUseVisitor::visit(ir::Temp& node){
    if(node.name().starts_with("_ARG")) return;
    if(node.name().starts_with("_RV")) return;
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
    if (auto* temp = dynamic_cast<ir::Temp*>(node.dest_ptr().get())) {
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
    in_def = false;
    for(auto& e : node.exprs()){
        e->accept(*this);
    }
}

void DefUseVisitor::visit(ir::SCall& node){
    for(auto& e : node.args()){
        e->accept(*this);
    }
}

void DefUseVisitor::visit(ir::Phi& node){
    defs_.insert(node.dest_);
    for(auto& var : node.vars_){
        if(auto* tmp = var->get_temp()){
            uses_.insert(tmp->name());
        }
    }
}

std::pair<std::unordered_set<std::string>, std::unordered_set<std::string>> DefUseVisitor::get_def_use(ir::Stmt& node){
    node.accept(*this);
    return {std::move(defs_), std::move(uses_)};
}

}