#include "ast_visitor.hpp"
#include "context.hpp"
#include <memory>

namespace eta {
class TypeChecker : public ASTVisitor {
  private:
    std::unique_ptr<Context> root_scope;
    Context *current_scope;

  public:
    TypeChecker()
        : root_scope(std::make_unique<Context>(nullptr)),
          current_scope(root_scope.get()) {};

    void visit(const NumNode &node) override;
    void visit(const BoolNode &node) override;
    void visit(const CharNode &node) override;
    void visit(const StrNode &node) override;
    void visit(const IdNode &node) override;
    void visit(const BinaryExprNode &node) override;
    void visit(const UnaryExprNode &node) override;
    void visit(const FunctionCallNode &node) override;
    void visit(const ArrayNode &node) override;
    void visit(const BlockNode &node) override;
    void visit(const IfNode &node) override;
    void visit(const WhileNode &node) override;
    void visit(const SubscriptExprNode &node) override;
    void visit(const IntAnnotationNode &node) override;
    void visit(const BoolAnnotationNode &node) override;
    void visit(const ArrayAnnotationNode &node) override;
    void visit(const IdLvalNode &node) override;
    void visit(const SubscriptLvalNode &node) override;
    void visit(const ReturnNode &node) override;
    void visit(const AssignmentNode &node) override;
    void visit(const CallStmtNode &node) override;
    void visit(const GlobalDeclNode &node) override;
    void visit(const UseNode &node) override;
    void visit(const DeclNode &node) override;
    void visit(const FunctionDefNode &node) override;
    void visit(const MethodDeclNode &node) override;
    void visit(const InterfaceNode &node) override;
    void visit(const ProgramNode &node) override;
};
} // namespace eta
