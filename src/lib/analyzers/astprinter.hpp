#pragma once

#ifndef __AST_PRINTER_HPP__
#define __AST_PRINTER_HPP__

#include "ast.hpp"
#include "astvisitor.hpp"
#include <sstream>
#include <string>

/// you have a program node, you call program node.visit on the ast printer
/// visitor, and it will recursively keep calling node.accept
// accept passes in ast visitor, and it calls visitor.visit on itself.

// note to self how to test: construct variables to construct my own ast object
// in test file and print it using visistor

namespace eta {

class ASTPrinter : public ASTVisitor { // astprinter inherits from astvisitor so
                                       // it must implement each pure virtual
  private:
    std::ostringstream
        out_; // buffer where each visit method appends to ts rather tahn return
              // string because we are returning void
  public:
    // error mesage format:
    // cout<<ASTPrinter::format syntax error (1,1 unexpected token +"")
    // <<std::endl;

    static std::string error_type(int line, int col,
                                  const std::string &message) {
        std::ostringstream err;
        // format is"1:1 error:Unexpected token [something here]"
        err << line << ":" << col << " error:" << message;
        return err.str();
    }
    std::string result() const {
        return out_.str();
    } // extract final sexpression after we are done
    //

    void visit(const NumNode &node)
        override { // just write value directly to out_ so real
        out_ << node.value();
    }

    void visit(const BoolNode &node)
        override { // override tells the compiler that the method is supposed to
                   // override a virtual method from the parent class.
        out_ << (node.value() ? "true" : "false");
    }

    void visit(const CharNode &node) override {
        out_ << "'" << escape_for_char(node.value()) << "'";
    }

    void visit(const StrNode &node) override {
        out_ << "\"" << escape_for_string(node.value()) << "\"";
    }

  private:
    /** Escape special chars for output inside single quotes (char literal). */
    static std::string escape_for_char(const std::string &s) {
        std::string r;
        r.reserve(s.size() + 4);
        for (unsigned char c : s) {
            if (c == '\\') r += "\\\\";
            else if (c == '\'') r += "\\'";
            else r += static_cast<char>(c);
        }
        return r;
    }
    /** Escape special chars for output inside double quotes (string literal). */
    static std::string escape_for_string(const std::string &s) {
        std::string r;
        r.reserve(s.size() + 4);
        for (unsigned char c : s) {
            if (c == '\\') r += "\\\\";
            else if (c == '"') r += "\\\"";
            else r += static_cast<char>(c);
        }
        return r;
    }

    void visit(const IdNode &node) override { out_ << node.name(); }

    void visit(const BinaryExprNode &node)
        override { // we decided that these are recursive visitors
        out_ << "(" << binop_tostring(node.op())
             << " "; // first we write the open paren and the node operator
        node.left().accept(
            *this); // then, we accept this on the left children first. then the
                    // child calls back to the correct visit overload on this
                    // printer and appends to the out stream. then we do the
                    // right child. for example the result for 1+2 is (+1 2)

        out_ << " ";
        node.right().accept(*this);
        out_ << ")";
    }

    void visit(const UnaryExprNode &node) override {
        out_ << "(" << unop_tostring(node.op()) << " ";
        node.operand().accept(*this);
        out_ << ")";
    }

    // void visit(const FunctionCallNode &node) override;

    // op ::= (⟨op⟩ arg*)
    // print("Hello, World!\n")  →  (print "Hello, World!\n")
    // foo()                      →  (foo)
    // for example foo(1, x+1) produces (foo 1 (+ x 1))
    // we don't need accept because we just need the string, and then we iterate
    // over args method, where each arg is a std::unique_ptr<ExprNode>
    // (therefore it can be anything), and then we call accept.
    void visit(const FunctionCallNode &node) override {
        out_ << "(" << node.id().name();
        for (const auto &arg : node.args()) {
            out_ << " ";
            arg->accept(*this);
        }
        out_ << ")";
    }

    // void visit(const ArrayNode &node) override;
    // array constructor like {x, y} becomes (x y)
    void visit(const ArrayNode &node) override {
        out_ << "("; // the same as functioncall but there is just no name at
                     // the front
        for (size_t i = 0; i < node.elements().size(); i++) {
            if (i != 0)
                out_ << " ";
            node.elements()[i]->accept(*this);
        }
        out_ << ")";
    }
    // block ::= (stmt*)
    //{ print("ok") x = 1 } -> ((print "ok") (= x 1)).
    void visit(const BlockNode &node) override {
        out_ << "(";
        for (size_t i = 0; i < node.body().size(); i++) {
            if (i != 0)
                out_ << " ";
            node.body()[i]->accept(*this);
        }
        out_ << ")";
    }
    // for ifnode:
    // if expr stmt - > (if expr stmt)
    // if expr stmt else stmt -> (if expr stmt stmt)
    //  if (expr <= 47) { }
    // else pred = !pred
    // -> (if (<= expr 47)
    //     ()
    //     (= pred (! pred))
    // )
    // if (pred) { expr = 59 } -> (if pred ((= expr 59)))
    // therefore the pattern is (->if followed by condition
    // expression->then-branch->else-branch-> clsoing
    void visit(const IfNode &node) override {
        out_ << "(if ";
        node.test().accept(*this); // test() returns const ExprNode&
        out_ << " ";
        node.then().accept(*this); // empty BlockNode
        if (node.has_else()) {
            out_ << " ";
            node.or_else().accept(*this);
        }
        out_ << ")";
    }

    // while expr stmt
    void visit(const WhileNode &node) override {
        out_ << "(while ";
        node.test().accept(*this);
        out_ << " ";
        node.body().accept(*this);
        out_ << ")";
    }
    // subscript expr node:  b[0] = {1, 0} -> (= ([] b 0) (1 0))
    // therefore array indexing uses [] as operator form followed by array
    // expression and then index expression
    void visit(const SubscriptExprNode &node) override {
        out_ << "([] ";
        node.arr().accept(*this);
        out_ << " ";
        node.index().accept(*this);
        out_ << ")";
    }
    // annotation node (c3po: int = ’x’ + 47;) -> (= (c3po int) (+ ’x’ 47))
    // args: int[][] -> (args ([] ([] int))
    // int and bool are just atoms, and array types wrawp recurrisvely as ([]
    // inner_type)
    void visit(const IntAnnotationNode &node) override { out_ << "int"; }
    void visit(const BoolAnnotationNode &node) override { out_ << "bool"; }
    void visit(const ArrayAnnotationNode &node) override {
        out_ << "([] ";
        node.inner_type().accept(*this);
        if (node.has_size()) {
            out_ << " ";
            node.size().accept(*this);
        }
        out_ << ")";
    }
    // pred = !pred -> (= pred (! pred))
    // b[0] = {1, 0}-> (= ([] b 0) (1 0))
    // idlvalnode is just wrapping an inode
    void visit(const IdLvalNode &node) override { node.id().accept(*this); }
    // subcriptlvalnode has arraylvalue, index expression and optional size,
    // therefore:
    void visit(const SubscriptLvalNode &node) override {
        out_ << "([] ";
        node.arr().accept(*this);
        out_ << " ";
        node.index().accept(*this);
        if (node.has_size()) {
            out_ << " ";
            node.size().accept(*this);
        }
        out_ << ")";
    }
    // return pred, expr; - > (return pred expr)

    void visit(const ReturnNode &node) override {

        out_ << "(return";
        for (const auto &val : node.values()) {
            out_ << " ";
            val->accept(*this);
        }
        out_ << ")";
    }
    // Procedure call as statement: print("hi") -> (print "hi"), not (= _ (print "hi"))
    void visit(const CallStmtNode &node) override {
        node.call().accept(*this);
    }
    // c3po: int = 'x' + 47;
    //  -> (= (c3po int) (+ 'x' 47))
    // z:int -> (z int)
    void visit(const AssignmentNode &node) override {
        if (node.has_init_val()) {
            out_ << "(= ";
            // handle potentially multiple LHS items
            if (node.lhs().size() > 1)
                out_ << "(";
            for (size_t i = 0; i < node.lhs().size(); ++i) {
                if (i > 0)
                    out_ << " ";
                node.lhs()[i]->accept(*this);
            }
            if (node.lhs().size() > 1)
                out_ << ")";
            out_ << " ";
            node.init_val().accept(*this);
            out_ << ")";
        } else {
            // Standalone declarations or multiple assignments without init?
            out_ << "(";
            for (size_t i = 0; i < node.lhs().size(); ++i) {
                if (i > 0)
                    out_ << " ";
                node.lhs()[i]->accept(*this);
            }
            out_ << ")";
        }
    }
    // globdecl ::= (:global ⟨id⟩ type) | (:global ⟨id⟩ type ⟨value⟩)
    // therfore global like len: int = 100 becomes (:global len int 100)
    // points: int[] -> (:global points ([] int))
    void visit(const GlobalDeclNode &node) override {
        out_ << "(:global ";
        node.id().accept(*this);
        out_ << " ";
        node.type().accept(*this);
        if (node.has_init_val()) {
            out_ << " ";
            node.init_val().accept(*this);
        }
        out_ << ")";
    }
    // use ::= (use ⟨id⟩)
    // use io -> (use io)
    void visit(const UseNode &node) override {
        out_ << "(use ";
        node.id().accept(*this);
        out_ << ")";
    }

    // decl ::= (⟨id⟩ type)
    // a: int -> (a int)
    void visit(const DeclNode &node) override {
        out_ << "(";
        node.id().accept(*this);
        out_ << " ";
        node.type().accept(*this);
        out_ << ")";
    }
    // method ::= (⟨id⟩ (decl*) (type*) block)
    // main(args: int[][]) {...}
    //     (main ((args ([] ([] int)))) () (...))

    // foo(): bool, int { ... } -> (foo () (bool int) (...))
    void visit(const FunctionDefNode &node) override {
        out_ << "(";
        node.id().accept(*this);
        out_ << " (";
        for (size_t i = 0; i < node.params().size(); i++) {
            if (i != 0)
                out_ << " ";
            node.params()[i]->accept(*this);
        }

        out_ << ") (";
        for (size_t i = 0; i < node.ret_types().size(); i++) {
            if (i != 0)
                out_ << " ";
            node.ret_types()[i]->accept(*this);
        }
        out_ << ") ";
        node.body().accept(*this);
        out_ << ")";
    }

    // method interface ::= (⟨id⟩ (decl*) (type*))
    void visit(const MethodDeclNode &node) override {
        out_ << "(";
        node.id().accept(*this);
        out_ << " (";
        for (size_t i = 0; i < node.params().size(); i++) {
            if (i != 0)
                out_ << " ";
            node.params()[i]->accept(*this);
        }
        out_ << ") (";
        for (size_t i = 0; i < node.ret_types().size(); i++) {
            if (i != 0)
                out_ << " ";
            node.ret_types()[i]->accept(*this);
        }
        out_ << "))";
    }

    // interface ::= ((method interface*))
    void visit(const InterfaceNode &node) override {
        out_ << "((";
        for (size_t i = 0; i < node.methods().size(); i++) {
            if (i != 0)
                out_ << " ";
            node.methods()[i]->accept(*this);
        }
        out_ << "))";
    }

    // program ::= ((use*) (definition*))
    // use io
    // main(args: int[][]) { ... }};

    // -> ((use io) (main ((args ([] ([] int)))) () (...)))
    void visit(const ProgramNode &node) override {
        out_ << "((";
        // hrere we print the uses
        for (size_t i = 0; i < node.uses().size(); i++) {
            if (i != 0)
                out_ << " ";
            node.uses()[i]->accept(*this);
        }
        // close the uses list here and open the methods list
        out_ << ") (";

        // Print globals if any
        bool has_prev = false;
        for (size_t i = 0; i < node.globals().size(); i++) {
            if (i != 0)
                out_ << " ";
            node.globals()[i]->accept(*this);
            has_prev = true;
        }

        // Print methods
        for (size_t i = 0; i < node.methods().size(); i++) {
            if (i != 0 || has_prev)
                out_ << " ";
            node.methods()[i]->accept(*this);
        }
        out_ << "))"; // close method list AND the outer list oops
    }
};
} // namespace eta
#endif