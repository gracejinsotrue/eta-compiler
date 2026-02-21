#include "ast_visitor.hpp"
#include "context.hpp"
#include <memory>

namespace eta {
class TypeChecker : public ASTVisitor {
  private:
    std::unique_ptr<Context> root_ctx;
    Context *current_ctx;

  public:
    TypeChecker()
        : root_ctx(std::make_unique<Context>(nullptr)),
          current_ctx(root_ctx.get()) {};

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
} // namespace eta
