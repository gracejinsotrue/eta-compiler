#ifndef __TYPECHECKER_HPP__
#define __TYPECHECKER_HPP__

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "context.hpp"
#include "location_t.hpp"
#include <memory>
#include <string>
#include <vector>

namespace eta {

// clang-format off
template <typename T>
concept FunctionalNode = requires(T t) {
    { t.params() } -> std::same_as<std::vector<std::unique_ptr<ast::Decl>> &>;
    { t.ret_annotations() } -> std::same_as<std::vector<std::unique_ptr<ast::Annotation>> &>;
};
// clang-format on

class TypeChecker : public ast::Visitor {
  private:
    std::unique_ptr<Context> root_ctx_;
    std::unique_ptr<Context> interface_ctx_;
    std::unique_ptr<Context> write_ctx_ = nullptr;
    Context *current_ctx_;

    std::unordered_map<std::string, std::string> interface_origins_;
    std::vector<IType *> current_return_types_;
    bool in_function_ = false;
    bool in_interface_ = false;
    std::string current_eti_ = "";

    Function *check_fn_call(ast::FunctionCall *call_node);
    [[noreturn]] void error(const location_t &loc, const std::string &msg);
    template <FunctionalNode T>
    [[nodiscard]] inline std::unique_ptr<Function> build_fn_type(T &f_node);
    bool check_assignment(ast::Node *node, const IType *expect_t);

  public:
    TypeChecker()
        : root_ctx_(std::make_unique<Context>(nullptr)),
          interface_ctx_(std::make_unique<Context>(nullptr)),
          current_ctx_(root_ctx_.get()) {}

    void build(ast::Interface &interface);
    void check(ast::Program &program);

    void visit(ast::Num &node) override;
    void visit(ast::Bool &node) override;
    void visit(ast::Char &node) override;
    void visit(ast::Str &node) override;
    void visit(ast::Id &node) override;
    void visit(ast::BinaryExpr &node) override;
    void visit(ast::UnaryExpr &node) override;
    void visit(ast::FunctionCall &node) override;
    void visit(ast::Array &node) override;
    void visit(ast::Block &node) override;
    void visit(ast::If &node) override;
    void visit(ast::While &node) override;
    void visit(ast::SubscriptExpr &node) override;
    void visit(ast::IntAnnotation &node) override;
    void visit(ast::BoolAnnotation &node) override;
    void visit(ast::ArrayAnnotation &node) override;
    void visit(ast::IdLval &node) override;
    void visit(ast::SubscriptLval &node) override;
    void visit(ast::Return &node) override;
    void visit(ast::Assignment &node) override;
    void visit(ast::CallStmt &node) override;
    void visit(ast::GlobalDecl &node) override;
    void visit(ast::Use &node) override;
    void visit(ast::Decl &node) override;
    void visit(ast::FunctionDef &node) override;
    void visit(ast::MethodDecl &node) override;
    void visit(ast::Interface &node) override;
    void visit(ast::Program &node) override;
};

} // namespace eta
#endif
