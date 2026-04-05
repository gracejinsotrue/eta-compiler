#include "renamer.hpp"

namespace eta::util{

void RenameVisitor::visit(ir::Temp &node) { 
    if(node.is_special()) return;
    if(node.name() == original_ && in_def_ == rename_defs_) {
        node.change_name(replacement_); 
    }
};
void RenameVisitor::visit(ir::Mem& node){
    node.expr().accept(*this);
}

void RenameVisitor::visit(ir::BinOp& node){
    node.left().accept(*this);
    node.right().accept(*this);
}

void RenameVisitor::visit(ir::Move& node){
    if (auto* temp = node.dest().get_temp()) {
            in_def_ = true;
            temp->accept(*this);
    } else {
        // If it's a Mem, the interior is a USE, even though it's on the LHS
        in_def_ = false;
        node.dest().accept(*this);
    }

    // Handle Source (always a use)
    in_def_ = false;
    node.source().accept(*this);
}

void RenameVisitor::visit(ir::CJump& node){
    in_def_ = false;
    node.test().accept(*this);
}

void RenameVisitor::visit(ir::Return2& node){
    in_def_ = false;
    for(auto& e : node.exprs()){
        e->accept(*this);
    }
}

void RenameVisitor::visit(ir::SCall& node){
    in_def_ = false;
    for(auto& e : node.args()){
        e->accept(*this);
    }
}

//Change dest if renaming def.
void RenameVisitor::visit(ir::Phi& node){
    if(rename_defs_ && original_ == node.dest_) node.dest_ = replacement_;
    else if(!rename_defs_){
        for(size_t i = 0; i < node.vars_.size(); i++){
            in_def_ = false;
            ir::Expr* operand = node.vars_[i].get();
            if(operand->is_temp()){
                operand->accept(*this);
            }
        }
    }
}

}
