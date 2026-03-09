#include "constant_folder.hpp"
#include <cstdint>

namespace eta::ir {
//take reference to smart poiter so it can replace da node in da tree
// we reset, visit, check if anything is folded, swap
void ConstantFolder::fold_child(std::unique_ptr<Expr> &child) {
  replacement_ = nullptr; //clear any previous folding result
  child->accept(*this); 
  if (replacement_) { // if visiting produced a simpler node then swap it in, replace the old child
    child = std::move(replacement_);
  }
}

// EXPRESSION NODES
// do nothing for these. temp and name cannot be simplified so we dgaf
void ConstantFolder::visit(Const &node) {} 
void ConstantFolder::visit(Temp &node) {}
void ConstantFolder::visit(Name &node) {}
//MEM(ADD(CONST 6, CONST 7)) 
//can't fold memory itself, but the inner address may be foldable
// so just fold the inner address 
void ConstantFolder::visit(Mem &node) { 
  fold_child(node.expr_ptr());
}

//i am in hell
void ConstantFolder::visit(BinOp &node) {
// fold the children
// for example:
//ADD(MUL(CONST 6, CONST 7)) CONST 4) , the MUL has to be folded to CONST 42 first
// then we get ADD(CONST 42, CONST 4)
  fold_child(node.left_ptr());
  fold_child(node.right_ptr());

  // both children must be Const to fold
  auto *lc = dynamic_cast<Const *>(&node.left());
  auto *rc = dynamic_cast<Const *>(&node.right());
  if (!lc || !rc)
    return;

  }

  replacement_ = Const::make(result);
}

// dont do ts 
void ConstantFolder::visit(ESeq &node) {} //ts has side effects 
void ConstantFolder::visit(ECall &node) {} //ecall is just function call and cant be computed

// STATEMENT NODES 

// assingment like dest = source. both sides can contain expressions so just fold both
void ConstantFolder::visit(Move &node) {
  fold_child(node.dest_ptr());
  fold_child(node.source_ptr());
}

//
void ConstantFolder::visit(CJump &node) {
  fold_child(node.test_ptr()); 
}

void ConstantFolder::visit(Jump &node) {} //just goes to label name 
void ConstantFolder::visit(Label &node) {} // just a marker in the code
void ConstantFolder::visit(Return &node) {} // return in ir.hpp has no children

// just go through each sequence of satetement
void ConstantFolder::visit(SSeq &node) {
  for (auto &stmt : node.stmts()) {
    stmt->accept(*this);
  }
}

void ConstantFolder::visit(SCall &node) {
  fold_child(node.target_ptr());
  for (auto &arg : node.args()) {
    fold_child(arg);
  }
}

// top level ndoes

void ConstantFolder::visit(FuncDecl &node) {
  node.body().accept(*this); // just calls visit with correct type
}

void ConstantFolder::visit(Data &node) {}

void ConstantFolder::visit(CompUnit &node) {
  for (auto &[_, func] : node.functions()) { // for every entry in the program map
    // do shit
    // go through every function in the program and const fold it
    func->accept(*this);
  }
}

} // namespace eta::ir