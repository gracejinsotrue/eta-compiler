#ifndef __CONSTANT_FOLDER_HPP__
#define __CONSTANT_FOLDER_HPP__

#include "ir.hpp"
#include "visitor.hpp"
#include <memory>

namespace eta::ir {

class ConstantFolder : public Visitor { // we make class constantfolder here
private:
  // make visitor class. then,
  // after visiting an Expr, if it folded to something simpler,
  // like for example (ADD (CONST 6) (CONST 7)) = (CONST 13)
  // the replacement is stored here.
  //  nullptr means no folding happened.
  std::unique_ptr<Expr> replacement_;

  // visit an expression child, and if is it folded, swap the replacement in.
  // we need ts
  void fold_child(std::unique_ptr<Expr> &child);

public:
  // six seven skibidi methods
  // exprseison nodes
  void visit(Const &node) override; // no op. this isa constant
  void visit(Temp &node) override;  // no op
  void visit(Mem &node) override;   // no op
  void visit(Name &node) override;  // fold child on inner expr?
  void visit(BinOp &node) override; // fold children, and then fold self?
  void visit(ESeq &node) override;
  void visit(ECall &node) override;

  // statement nodes
  void visit(ExpStmt &node) override { node.expr().accept(*this); }
  void visit(Move &node) override;    // fold child on dest and source
  void visit(CJump &node) override;   // fold_ child on test
  void visit(Jump &node) override;    // no op. target is always just a name
  void visit(Label &node) override;   // no op
  void visit(Return &node) override;  // no op
  void visit(Return2 &node) override; // no op
  void visit(SSeq &node) override;
  void visit(SCall &node) override;
  void visit(Phi &node) override {};

  // top level nodes
  void visit(FuncDecl &node) override;
  void visit(Data &node) override; // this one is a no op
  void visit(CompUnit &node) override;

  void fold(CompUnit &unit) {
    unit.accept(*this);
  } // easier to call this->visit(CompUnit) now my bad
};

} // namespace eta::ir

#endif