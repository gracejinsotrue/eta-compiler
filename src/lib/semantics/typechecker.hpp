#ifndef __TYPECHECKER_HPP__
#define __TYPECHECKER_HPP__

#include "ast.hpp"
#include "ast_visitor.hpp"
#include "context.hpp"
#include "location_t.hpp"
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace eta {

typedef std::function<
    std::variant<std::unique_ptr<InterfaceNode>, std::string>()>
    EtiLazyLoader;
typedef std::unordered_map<std::string, EtiLazyLoader> EtiLoaderMap;

struct SemanticError : public std::runtime_error {
    location_t loc;
    SemanticError(const location_t &loc, const std::string &msg)
        : std::runtime_error(msg), loc(loc) {}
};

class TypeChecker : public ASTVisitor {
  private:
    // maintain a store of mappings from Eti module names to a lazy loader that
    // returns their AST
    EtiLoaderMap eti_map;
    std::unique_ptr<Context> root_ctx;
    std::unique_ptr<Context> interface_ctx;
    Context *current_ctx;

    Type result_;
    Type stmt_result_;

    std::vector<Type> current_return_types_;
    bool in_function_ = false;
    bool in_interface_ = false;
    std::string current_eti_ = "";

    Type check_expr(ASTNode &node);
    Type check_stmt(StmtNode &node);
    void check_annotation_sizes(AnnotationNode &ann);
    [[noreturn]] void error(const location_t &loc, const std::string &msg);
    [[nodiscard]] Context *context();

  public:
    TypeChecker(decltype(eti_map) eti_map)
        : eti_map(eti_map), root_ctx(std::make_unique<Context>(nullptr)),
          interface_ctx(std::make_unique<Context>(nullptr)),
          current_ctx(root_ctx.get()), result_(Type::make_unit()),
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
