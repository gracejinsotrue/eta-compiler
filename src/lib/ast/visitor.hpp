#pragma once

#ifndef __ASTVISITOR_HPP__
#define __ASTVISITOR_HPP___

// implement the abstract class for a visitor
// visit function for every type of node class for ast.hpp
// void
// virtual function = 0 at the end of function declaration for it to be proper

// reference the to string in each ast node class for the PRINTER VISITOR

namespace eta::ast {

class Num;
class Bool;
class Char;
class Str;
class Id;
class BinaryExpr;
class UnaryExpr;
class FunctionCall;
class Array;
class Block;
class If;
class While;
class SubscriptExpr;
class IntAnnotation;
class BoolAnnotation;
class ArrayAnnotation;
class IdLval;
class SubscriptLval;
class Return;
class Assignment;
class CallStmt;
class GlobalDecl;
class Use;
class Decl;
class FunctionDef;
class MethodDecl;
class Interface;
class Program;

class Visitor {
  public:
    virtual ~Visitor() = default;

    virtual void visit(Num &node) = 0;
    virtual void visit(Bool &node) = 0;
    virtual void visit(Char &node) = 0;
    virtual void visit(Str &node) = 0;
    virtual void visit(Id &node) = 0;
    virtual void visit(BinaryExpr &node) = 0;
    virtual void visit(UnaryExpr &node) = 0;
    virtual void visit(FunctionCall &node) = 0;
    virtual void visit(Array &node) = 0;
    virtual void visit(Block &node) = 0;
    virtual void visit(If &node) = 0;
    virtual void visit(While &node) = 0;
    virtual void visit(SubscriptExpr &node) = 0;
    virtual void visit(IntAnnotation &node) = 0;
    virtual void visit(BoolAnnotation &node) = 0;
    virtual void visit(ArrayAnnotation &node) = 0;
    virtual void visit(IdLval &node) = 0;
    virtual void visit(SubscriptLval &node) = 0;
    virtual void visit(Return &node) = 0;
    virtual void visit(Assignment &node) = 0;
    virtual void visit(CallStmt &node) = 0;
    virtual void visit(GlobalDecl &node) = 0;
    virtual void visit(Use &node) = 0;
    virtual void visit(Decl &node) = 0;
    virtual void visit(FunctionDef &node) = 0;
    virtual void visit(MethodDecl &node) = 0;
    virtual void visit(Interface &node) = 0;
    virtual void visit(Program &node) = 0;
};
} // namespace eta::ast

#endif // __ASTVISITOR_HPP___
