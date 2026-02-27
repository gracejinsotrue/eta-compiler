#ifndef __TYPECHECKER_HPP__
#define __TYPECHECKER_HPP__

#include "ast.hpp"
#include "ast_visitor.hpp"
#include "context.hpp"
#include "exceptions.hpp"
#include "libcache.hpp"
#include "location_t.hpp"
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace eta {

class TypeChecker : public ASTVisitor {
  private:
    std::unique_ptr<Context> root_ctx_;
    std::unique_ptr<Context> interface_ctx_;
    Context *current_ctx_;

    Type result_;
    Type stmt_result_;

    std::vector<Type> current_return_types_;

    std::unordered_map<std::string, std::string> interface_origins_;

    bool in_function_ = false;
    bool in_interface_ = false;
    std::string current_eti_ = "";

    Type check_expr(ASTNode &node);
    Type check_stmt(StmtNode &node);
    void check_annotation_sizes(AnnotationNode &ann);
    [[noreturn]] void error(const location_t &loc, const std::string &msg);
    [[nodiscard]] Context *context();

  public:
    TypeChecker()
        : root_ctx_(std::make_unique<Context>(nullptr)),
          interface_ctx_(std::make_unique<Context>(nullptr)),
          current_ctx_(root_ctx_.get()), result_(Type::make_unit()),
          stmt_result_(Type::make_unit()) {}

    void build(InterfaceNode &interface);
    void check(ProgramNode &program);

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
#endif
