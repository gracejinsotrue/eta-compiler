#ifndef __ASTVISITOR_HPP__
#define __ASTVISITOR_HPP___
#include "ast.hpp"

// implement the abstract class for a visitor
// visit function for every type of node class for ast.hpp
// void
// virtual function = 0 at the end of functin declaration for it to be proper

// reference the to string in each ast node class for the PRINTER VISITOR

//

namespace eta {

class ASTVisitor {
  public:
    virtual ~ASTVisitor() = default;

    virtual void
    visit(const NumNode &node) = 0; // each is just an abstract class with pure
                                    // virtual void visit.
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
};
} // namespace eta
namespace eta

#endif // __ASTVISITOR_HPP___