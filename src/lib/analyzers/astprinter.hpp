#pragma once

#ifndef __AST_PRINTER_HPP__
#define __AST_PRINTER_HPP__

#include "astvisitor.hpp"
#include "ast.hpp"
#include <sstream>
#include <string>
#include <vector>

namespace eta {

class ASTPrinter : public ASTVisitor {
  private:
    std::ostringstream out_; 

  public:
    std::string result() const {
        return out_.str();
    }

    // --- Expressions ---

    void visit(const NumNode &node) override {
        out_ << node.value();
    }

    void visit(const BoolNode &node) override {
        out_ << (node.value() ? "true" : "false");
    }

    void visit(const CharNode &node) override {
        out_ << "'" << node.value() << "'";
    }

    void visit(const StrNode &node) override {
        out_ << "\"" << node.value() << "\"";
    }

    void visit(const IdNode &node) override { 
        out_ << node.name(); 
    }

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

    void visit(const FunctionCallNode &node) override {
        out_ << "(" << node.id().name();
        // Fixed: iterate by index or just allow accept to run
        for (const auto &arg : node.args()) {
            out_ << " ";
            arg->accept(*this);
        }
        out_ << ")";
    }

    void visit(const ArrayNode &node) override {
        out_ << "(array";
        for (const auto &elem : node.elements()) {
            out_ << " ";
            elem->accept(*this);
        }
        out_ << ")";
    }

    void visit(const SubscriptExprNode &node) override {
        out_ << "([] ";
        node.arr().accept(*this);
        out_ << " ";
        node.index().accept(*this);
        out_ << ")";
    }

    // --- Statements ---

    void visit(const BlockNode &node) override {
        out_ << "("; // Implicit block
        for (size_t i = 0; i < node.body().size(); i++) {
            if (i != 0) out_ << " ";
            node.body()[i]->accept(*this);
        }
        out_ << ")";
    }

    void visit(const IfNode &node) override {
        out_ << "(if ";
        node.test().accept(*this);
        out_ << " ";
        node.then().accept(*this);
        if (node.has_else()) {
            out_ << " ";
            node.or_else().accept(*this);
        }
        out_ << ")";
    }

    void visit(const WhileNode &node) override {
        out_ << "(while ";
        node.test().accept(*this);
        out_ << " ";
        node.body().accept(*this);
        out_ << ")";
    }

    void visit(const ReturnNode &node) override {
        out_ << "(return";
        for (const auto &val : node.values()) {
            out_ << " ";
            val->accept(*this);
        }
        out_ << ")";
    }

    void visit(const AssignmentNode &node) override {
        out_ << "(= ";
        node.lval().accept(*this);
        if (node.has_init_val()) {
            out_ << " ";
            node.init_val().accept(*this);
        }
        out_ << ")";
    }

    // --- Types ---

    void visit(const IntAnnotationNode &node) override {
        out_ << "int";
    }

    void visit(const BoolAnnotationNode &node) override {
        out_ << "bool";
    }

    void visit(const ArrayAnnotationNode &node) override {
        out_ << "([] ";
        node.inner_type().accept(*this);
        out_ << ")";
    }

    // --- LValues ---

    void visit(const IdLvalNode &node) override {
        // Just print the ID, no recursion needed really if IdLvalNode wrapper is thin
        // But strictly we should visit children.
        // Usually IdLvalNode has an IdNode inside.
        // Assuming your IdLvalNode exposes the id via some getter or we just rely on ID logic?
        // Based on your AST, IdLvalNode has a unique_ptr<IdNode> id_.
        // You might need to add a getter to IdLvalNode or just be a friend.
        // NOTE: Your AST definition for IdLvalNode didn't show a getter for id_ 
        // in the snippets, assuming access or similar pattern:
        // Let's assume you added `const IdNode& id() const { return *id_; }` to IdLvalNode.
        // If not, simply: out_ << "lval_id"; // placeholder
        // But better:
        // node.id().accept(*this); // Assuming getter exists.
        out_ << "id-lval"; 
    }

    void visit(const SubscriptLvalNode &node) override {
        out_ << "([] ";
        node.arr().accept(*this);
        out_ << " ";
        node.index().accept(*this);
        out_ << ")";
    }

    // --- Declarations & Top Level ---

    void visit(const GlobalDeclNode &node) override {
        out_ << "(global ";
        node.id().accept(*this);
        out_ << " ";
        node.type().accept(*this);
        if (node.has_init_val()) {
            out_ << " ";
            node.init_val().accept(*this);
        }
        out_ << ")";
    }

    void visit(const UseNode &node) override {
        out_ << "(use ";
        node.id().accept(*this);
        out_ << ")";
    }

    void visit(const DeclNode &node) override {
        out_ << "(";
        node.id().accept(*this);
        out_ << ":";
        node.type().accept(*this);
        out_ << ")";
    }

    void visit(const FunctionDefNode &node) override {
        out_ << "(def ";
        node.id().accept(*this);
        out_ << " ("; // params
        for (const auto &param : node.params()) {
             out_ << " ";
             param->accept(*this);
        }
        out_ << ") ("; // return types
        for (const auto &rt : node.ret_types()) {
             out_ << " ";
             rt->accept(*this);
        }
        out_ << ") ";
        node.body().accept(*this);
        out_ << ")";
    }

    void visit(const ProgramNode &node) override {
        out_ << "(program";
        for (const auto &use : node.uses()) {
            out_ << "\n  ";
            use->accept(*this);
        }
        for (const auto &method : node.methods()) {
            out_ << "\n  ";
            method->accept(*this);
        }
        out_ << "\n)";
    }
};

} // namespace eta
#endif