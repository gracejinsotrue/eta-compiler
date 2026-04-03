#include "renamer.hpp"

namespace eta::ssa{

void RenameVisitor::visit(ir::Temp &node) { 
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
    if (auto* temp = dynamic_cast<ir::Temp*>(node.dest_ptr().get())) {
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

//Change dest if renaming def. Don't change the operands, as they are manually set and have special meaning.
void RenameVisitor::visit(ir::Phi& node){
    if(rename_defs_ && original_ == node.dest_) node.dest_ = replacement_;
}

}
