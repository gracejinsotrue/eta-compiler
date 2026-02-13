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

class ASTVisitor {
  public:
    virtual ~ASTVisitor() = default;

    virtual void visit(const NumNode &node) = 0;
    virtual void visit(const BoolNode &node) = 0;
    virtual void visit(const CharNode &node) = 0;
    virtual void visit(const StrNode &node) = 0;
    virtual void visit(const IdNode &node) = 0;
    virtual void visit(const BinaryExprNode &node) = 0;
    virtual void visit(const UnaryExprNode &node) = 0;
    virtual void visit(const FunctionCallNode &node) = 0;
    virtual void visit(const ArrayNode &node) = 0;
    virtual void visit(const BlockNode &node) = 0;
    virtual void visit(const IfNode &node) = 0;
    virtual void visit(const WhileNode &node) = 0;
    virtual void visit(const SubscriptExprNode &node) = 0;
    virtual void visit(const IntAnnotationNode &node) = 0;
    virtual void visit(const BoolAnnotationNode &node) = 0;
    virtual void visit(const ArrayAnnotationNode &node) = 0;
    virtual void visit(const IdLvalNode &node) = 0;
    virtual void visit(const SubscriptLvalNode &node) = 0;
    virtual void visit(const ReturnNode &node) = 0;
    virtual void visit(const AssignmentNode &node) = 0;
    virtual void visit(const CallStmtNode &node) = 0;
    virtual void visit(const GlobalDeclNode &node) = 0;
    virtual void visit(const UseNode &node) = 0;
    virtual void visit(const DeclNode &node) = 0;
    virtual void visit(const FunctionDefNode &node) = 0;
    virtual void visit(const MethodDeclNode &node) = 0;
    virtual void visit(const InterfaceNode &node) = 0;
    virtual void visit(const ProgramNode &node) = 0;
};
} // namespace eta

#endif // __ASTVISITOR_HPP___
