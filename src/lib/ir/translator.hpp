#ifndef __TRANSLATOR_HPP__
#define __TRANSLATOR_HPP__

#include "ast_visitor.hpp"
#include "ir.hpp"
#include <unordered_set>

namespace eta::ir {

// FOR WHOEVER USES THIS CODE NEXT
// ===============================
// root -> the CompUnit we're working on with this translator. update it for
// stuff like function declarations and global declarations
//
// result -> the output of the most recent node visited. update it every time a
// new IR node is constructed, so that the visitor's caller can use it to build
// its node
//
// string_const_idx -> the (1-indexed) current string constant index. updated
// every time a new string constant is added to data
//
// glob_names -> a set of all (canonical, not mangled) global names in the
// program. used to check if an IDNode should be translated to a TEMP, or a MEM
// lookup
//
// i've done some of the translations already, just follow my example and it
// should be good i hope

class IRTranslator : ASTVisitor {
  private:
    std::unique_ptr<CompUnit> root;
    std::unique_ptr<Node> result;

    size_t string_const_idx = 1;
    std::unordered_set<std::string> glob_names;

  public:
    IRTranslator(ProgramNode &program);

    void visit(NumNode &node) override;
    void visit(BoolNode &node) override;
    void visit(CharNode &node) override;
    void visit(StrNode &node) override;
    void visit(IdNode &node) override;
    void visit(BinaryExprNode &node) override;
    void visit(UnaryExprNode &node) override;
    void visit(FunctionCallNode &node) override;
    void visit(ArrayNode &node) override;
    void visit(BlockNode &node) override;
    void visit(IfNode &node) override;
    void visit(WhileNode &node) override;
    void visit(SubscriptExprNode &node) override;
    void visit(IntAnnotationNode &node) override;
    void visit(BoolAnnotationNode &node) override;
    void visit(ArrayAnnotationNode &node) override;
    void visit(IdLvalNode &node) override;
    void visit(SubscriptLvalNode &node) override;
    void visit(ReturnNode &node) override;
    void visit(AssignmentNode &node) override;
    void visit(CallStmtNode &node) override;
    void visit(GlobalDeclNode &node) override;
    void visit(UseNode &node) override;
    void visit(DeclNode &node) override;
    void visit(FunctionDefNode &node) override;
    void visit(MethodDeclNode &node) override;
    void visit(InterfaceNode &node) override;
    void visit(ProgramNode &node) override;
};

} // namespace eta::ir
#endif
