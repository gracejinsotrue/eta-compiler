// printer code where i am inheriting from the visitor interface
// reference the to string in each ast node class for the PRINTER VISITOR

#ifndef __AST_PRINTER_HPP__
#define __AST_PRINTER_HPP__

#include "astvisitor.hpp"
#include <sstream>
#include <string>

namespace eta {

class ASTPrinter : public ASTVisitor {
  private:
    std::ostringstream out_;

  public:
    std::string result() const { return out_.str(); }

    void visit(const NumNode &node) override { out_ << node.value(); }

    void visit(const BoolNode &node) override {
        out_ << (node.value() ? "true" : "false");
    }

    void visit(const CharNode &node) override {
        out_ << "'" << node.value() << "'";
    }

    void visit(const StrNode &node) override {
        out_ << "\"" << node.value() << "\"";
    }

    void visit(const IdNode &node) override { out_ << node.name(); }

    void visit(const BinaryExprNode &node) override {
        out_ << "(" << binop_tostring(node.op()) << " ";
        node.left().accept(*this);
        out_ << " ";
        node.right().accept(*this);
        out_ << ")";
    }

    void visit(const UnaryExprNode &node) override {
        out_ << "(" << unop_tostring(node.op()) << " ";
        node.operand().accept(*this);
        out_ << ")";
    }

    void visit(const FunctionCallNode &node) override;
    void visit(const ArrayNode &node) override;
    void visit(const BlockNode &node) override;
    void visit(const IfNode &node) override;
    void visit(const WhileNode &node) override;
};

} // namespace eta
#endif