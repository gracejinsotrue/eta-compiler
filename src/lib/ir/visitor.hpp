#ifndef __IR_VISITOR_HPP__
#define __IR_VISITOR_HPP__

namespace eta::ir {

class Const;
class Temp;
class Mem;
class Name;
class BinOp;
class ESeq;
class ECall;
class ExpStmt;
class Move;
class CJump;
class Jump;
class Label;
class Return;
class Return2;
class SSeq;
class SCall;
class Phi;
class FuncDecl;
class Data;
class CompUnit;

class Visitor { // ir::Visitor
public:
  virtual ~Visitor() = default;

  // TODO: should these visits be public?
  virtual void visit(Const &node) = 0;
  virtual void visit(Temp &node) = 0;
  virtual void visit(Mem &node) = 0;
  virtual void visit(Name &node) = 0;
  virtual void visit(BinOp &node) = 0;
  virtual void visit(ESeq &node) = 0;
  virtual void visit(ECall &node) = 0;
  virtual void visit(ExpStmt &node) = 0;
  virtual void visit(Move &node) = 0;
  virtual void visit(CJump &node) = 0;
  virtual void visit(Jump &node) = 0;
  virtual void visit(Label &node) = 0;
  virtual void visit(Return &node) = 0;
  virtual void visit(Return2 &node) = 0;
  virtual void visit(SSeq &node) = 0;
  virtual void visit(SCall &node) = 0;
  virtual void visit(Phi &node) = 0;
  virtual void visit(FuncDecl &node) = 0;
  virtual void visit(Data &node) = 0;
  virtual void visit(CompUnit &node) = 0;
};
} // namespace eta::ir

#endif
