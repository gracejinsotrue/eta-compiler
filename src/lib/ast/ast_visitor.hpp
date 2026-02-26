#pragma once

#ifndef __ASTVISITOR_HPP__
#define __ASTVISITOR_HPP___

// implement the abstract class for a visitor
// visit function for every type of node class for ast.hpp
// void
// virtual function = 0 at the end of function declaration for it to be proper

// reference the to string in each ast node class for the PRINTER VISITOR

namespace eta {

class NumNode;
class BoolNode;
class CharNode;
class StrNode;
class IdNode;
class BinaryExprNode;
class UnaryExprNode;
class FunctionCallNode;
class ArrayNode;
class BlockNode;
class IfNode;
class WhileNode;
class SubscriptExprNode;
class IntAnnotationNode;
class BoolAnnotationNode;
class ArrayAnnotationNode;
class IdLvalNode;
class SubscriptLvalNode;
class ReturnNode;
class AssignmentNode;
class CallStmtNode;
class GlobalDeclNode;
class UseNode;
class DeclNode;
class FunctionDefNode;
class MethodDeclNode;
class InterfaceNode;
class ProgramNode;

class ExprStmtNode;

class ASTVisitor {
  public:
    virtual ~ASTVisitor() = default;

    virtual void visit(NumNode &node) = 0;
    virtual void visit(BoolNode &node) = 0;
    virtual void visit(CharNode &node) = 0;
    virtual void visit(StrNode &node) = 0;
    virtual void visit(IdNode &node) = 0;
    virtual void visit(BinaryExprNode &node) = 0;
    virtual void visit(UnaryExprNode &node) = 0;
    virtual void visit(FunctionCallNode &node) = 0;
    virtual void visit(ArrayNode &node) = 0;
    virtual void visit(BlockNode &node) = 0;
    virtual void visit(IfNode &node) = 0;
    virtual void visit(WhileNode &node) = 0;
    virtual void visit(SubscriptExprNode &node) = 0;
    virtual void visit(IntAnnotationNode &node) = 0;
    virtual void visit(BoolAnnotationNode &node) = 0;
    virtual void visit(ArrayAnnotationNode &node) = 0;
    virtual void visit(IdLvalNode &node) = 0;
    virtual void visit(SubscriptLvalNode &node) = 0;
    virtual void visit(ReturnNode &node) = 0;
    virtual void visit(AssignmentNode &node) = 0;
    virtual void visit(CallStmtNode &node) = 0;
    virtual void visit(GlobalDeclNode &node) = 0;
    virtual void visit(UseNode &node) = 0;
    virtual void visit(DeclNode &node) = 0;
    virtual void visit(FunctionDefNode &node) = 0;
    virtual void visit(MethodDeclNode &node) = 0;
    virtual void visit(InterfaceNode &node) = 0;
    virtual void visit(ProgramNode &node) = 0;
    virtual void visit(ExprStmtNode &node) = 0;
};
} // namespace eta

#endif // __ASTVISITOR_HPP___
