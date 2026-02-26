#pragma once

#ifndef __AST_HPP__
#define __AST_HPP__

#include "ast_visitor.hpp"
#include "location_t.hpp"
#include "type.hpp"
#include <cassert>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#define WITH_ACCEPT()                                                          \
    void accept(ASTVisitor &visitor) { visitor.visit(*this); }

namespace eta {

class ASTNode {
  public:
    Type *type = nullptr;
    location_t loc;

    virtual ~ASTNode() = default;

    virtual void accept(ASTVisitor &visitor) = 0;
};

// ###############
// # EXPRESSIONS #
// ###############

class ExprNode : public ASTNode {};

class LiteralNode : public ExprNode {};

class NumNode : public LiteralNode {
  private:
    uint64_t value_;

  public:
    explicit NumNode(uint64_t value) : value_(value) {};
    uint64_t value() { return value_; }
    WITH_ACCEPT()
};

class BoolNode : public LiteralNode {
  private:
    bool value_;

  public:
    explicit BoolNode(bool value) : value_(value) {};
    bool value() { return value_; }
    WITH_ACCEPT()
};

class CharNode : public LiteralNode {
  private:
    std::string
        value_; // Display form (e.g. "\\n", "\\t") matching lexer output

  public:
    explicit CharNode(std::string value) : value_(std::move(value)) {};
    std::string &value() { return value_; }
    WITH_ACCEPT()
};

class StrNode : public LiteralNode {
  private:
    std::string value_;

  public:
    explicit StrNode(std::string value) : value_(value) {};
    std::string value() { return value_; }
    WITH_ACCEPT()
};

class IdNode : public ExprNode {
  private:
    std::string name_;

  public:
    explicit IdNode(std::string name) : name_(name) {}
    std::string name() { return name_; }
    WITH_ACCEPT()
};

enum class BinOp {
    PLUS,
    MINUS,
    TIMES,
    HIGH_MULT,
    DIV,
    MOD,
    EQ,
    NEQ,
    LT,
    LEQ,
    GEQ,
    GT,
    AND,
    OR
};

// clang-format off
static inline  std::string binop_tostring(BinOp op) {
  switch (op) {
    case BinOp::PLUS: return "+";
    case BinOp::MINUS: return "-";
    case BinOp::TIMES: return "*";
    case BinOp::HIGH_MULT: return "*>>";
    case BinOp::DIV: return "/";
    case BinOp::MOD: return "%";
    case BinOp::EQ: return "==";
    case BinOp::NEQ: return "!=";
    case BinOp::LT: return "<";
    case BinOp::LEQ: return "<=";
    case BinOp::GT: return ">";
    case BinOp::GEQ: return ">=";
    case BinOp::AND: return "&";
    case BinOp::OR: return "|";
  }
  return "";
};
// clang-format on

class BinaryExprNode : public ExprNode {
  private:
    BinOp op_;
    std::unique_ptr<ExprNode> left_;
    std::unique_ptr<ExprNode> right_;

  public:
    BinaryExprNode(BinOp op, std::unique_ptr<ExprNode> left,
                   std::unique_ptr<ExprNode> right)
        : op_(op), left_(std::move(left)), right_(std::move(right)) {}

    BinOp op() { return op_; }
    ExprNode &left() { return *left_; }
    ExprNode &right() { return *right_; }
    WITH_ACCEPT()
};

enum class UnOp { UMINUS, NOT, LENGTH };

// clang-format off
static inline  std::string unop_tostring(UnOp op) {
  switch (op) {
    case UnOp::UMINUS: return "-";
    case UnOp::NOT: return "!";
    case UnOp::LENGTH: return "length";
  }
  return "";
};
// clang-format on

class UnaryExprNode : public ExprNode {
  private:
    UnOp op_;
    std::unique_ptr<ExprNode> operand_;

  public:
    UnaryExprNode(UnOp op, std::unique_ptr<ExprNode> operand)
        : op_(op), operand_(std::move(operand)) {}

    UnOp op() { return op_; }
    ExprNode &operand() { return *operand_; }
    WITH_ACCEPT()
};

class FunctionCallNode : public ExprNode {
  private:
    std::unique_ptr<IdNode> id_;
    std::vector<std::unique_ptr<ExprNode>> args_;

  public:
    FunctionCallNode(std::unique_ptr<IdNode> id,
                     std::vector<std::unique_ptr<ExprNode>> args)
        : id_(std::move(id)), args_(std::move(args)) {};

    IdNode &id() { return *id_; }
    std::vector<std::unique_ptr<ExprNode>> &args() { return args_; }
    WITH_ACCEPT()
};

class ArrayNode : public ExprNode {
  private:
    std::vector<std::unique_ptr<ExprNode>> elements_;

  public:
    ArrayNode(std::vector<std::unique_ptr<ExprNode>> elements)
        : elements_(std::move(elements)) {}

    std::vector<std::unique_ptr<ExprNode>> &elements() { return elements_; }
    WITH_ACCEPT()
};

class SubscriptExprNode : public ExprNode {
  private:
    std::unique_ptr<ExprNode> arr_;
    std::unique_ptr<ExprNode> index_;

  public:
    SubscriptExprNode(std::unique_ptr<ExprNode> arr,
                      std::unique_ptr<ExprNode> index)
        : arr_(std::move(arr)), index_(std::move(index)) {}

    ExprNode &arr() { return *arr_; }
    ExprNode &index() { return *index_; }
    WITH_ACCEPT()
};

// #########
// # TYPES #
// #########

class AnnotationNode : public ASTNode {};

class IntAnnotationNode : public AnnotationNode {
    WITH_ACCEPT()
};

class BoolAnnotationNode : public AnnotationNode {
    WITH_ACCEPT()
};

class ArrayAnnotationNode : public AnnotationNode {
  private:
    std::unique_ptr<AnnotationNode> inner_type_;
    std::optional<std::unique_ptr<ExprNode>> size_;

  public:
    ArrayAnnotationNode(
        std::unique_ptr<AnnotationNode> inner_type,
        std::optional<std::unique_ptr<ExprNode>> size = std::nullopt)
        : inner_type_(std::move(inner_type)), size_(std::move(size)) {}

    AnnotationNode &inner_type() { return *inner_type_; }
    bool has_size() { return size_.has_value(); }
    ExprNode &size() { return **size_; }
    WITH_ACCEPT()
};

// ###########
// # LVALUES #
// ###########

class LvalNode : public ASTNode {};

class IdLvalNode : public LvalNode {
  private:
    std::unique_ptr<IdNode> id_;

  public:
    IdLvalNode(std::unique_ptr<IdNode> id) : id_(std::move(id)) {}
    IdNode &id() { return *id_; }
    WITH_ACCEPT()
};

class SubscriptLvalNode : public LvalNode {
  private:
    // This is an ASTNode instead
    // of LvalNode because g1()[0] = RHS is legal
    std::unique_ptr<ASTNode> arr_;
    std::unique_ptr<ExprNode> index_;
    std::optional<std::unique_ptr<ExprNode>> size_;

  public:
    SubscriptLvalNode(std::unique_ptr<ASTNode> arr,
                      std::unique_ptr<ExprNode> index,
                      std::optional<std::unique_ptr<ExprNode>> size)
        : arr_(std::move(arr)), index_(std::move(index)),
          size_(std::move(size)) {}

    ASTNode &arr() { return *arr_; }
    ExprNode &index() { return *index_; }
    // Returns the size specified by this subscript lval, if it exists. It is on
    // the caller to ensure it exists with has_size().
    ExprNode &size() { return *size_->get(); }

    inline bool has_size() { return size_.has_value(); }
    WITH_ACCEPT()
};

// ##############
// # STATEMENTS #
// ##############

class StmtNode : public ASTNode {};

class BlockNode : public StmtNode {
  private:
    std::vector<std::unique_ptr<StmtNode>> body_;

  public:
    BlockNode(std::vector<std::unique_ptr<StmtNode>> body)
        : body_(std::move(body)) {}

    std::vector<std::unique_ptr<StmtNode>> &body() { return body_; }
    WITH_ACCEPT()
};

class IfNode : public StmtNode {
  private:
    std::unique_ptr<ExprNode> test_;
    std::unique_ptr<StmtNode> then_;
    std::optional<std::unique_ptr<StmtNode>> or_else_;

  public:
    IfNode(std::unique_ptr<ExprNode> test, std::unique_ptr<StmtNode> then,
           std::optional<std::unique_ptr<StmtNode>> or_else)
        : test_(std::move(test)), then_(std::move(then)),
          or_else_(std::move(or_else)) {}

    ExprNode &test() { return *test_; }
    StmtNode &then() { return *then_; }
    // Returns the else branch for the if-statement. It is on the caller to
    // ensure that this exists with has_else().
    StmtNode &or_else() {
        assert(or_else_);
        return **or_else_;
    }

    bool has_else() { return or_else_.has_value(); }
    WITH_ACCEPT()
};

class WhileNode : public StmtNode {
  private:
    std::unique_ptr<ExprNode> test_;
    std::unique_ptr<StmtNode> body_;

  public:
    WhileNode(std::unique_ptr<ExprNode> test, std::unique_ptr<StmtNode> body)
        : test_(std::move(test)), body_(std::move(body)) {}

    ExprNode &test() { return *test_; }
    StmtNode &body() { return *body_; }
    WITH_ACCEPT()
};

class ReturnNode : public StmtNode {
  private:
    std::vector<std::unique_ptr<ExprNode>> values_;

  public:
    std::shared_ptr<Type> type = nullptr;

    ReturnNode(std::vector<std::unique_ptr<ExprNode>> values)
        : values_(std::move(values)) {}

    std::vector<std::unique_ptr<ExprNode>> &values() { return values_; }
    WITH_ACCEPT()
};

class AssignmentNode : public StmtNode {
  private:
    std::vector<std::unique_ptr<ASTNode>> lhs_;
    std::vector<std::unique_ptr<ExprNode>> init_vals_;

  public:
    AssignmentNode(std::vector<std::unique_ptr<ASTNode>> lhs,
                   std::vector<std::unique_ptr<ExprNode>> init_vals)
        : lhs_(std::move(lhs)), init_vals_(std::move(init_vals)) {}

    std::vector<std::unique_ptr<ASTNode>> &lhs() { return lhs_; }
    std::vector<std::unique_ptr<ExprNode>> &init_vals() { return init_vals_; }

    bool has_init_vals() { return !init_vals_.empty(); }
    WITH_ACCEPT()
};

/** Procedure call as a statement (e.g. print("hi");). Printed as (id args), not
 * (= _ (id args)). */
class CallStmtNode : public StmtNode {
  private:
    std::unique_ptr<FunctionCallNode> call_;

  public:
    explicit CallStmtNode(std::unique_ptr<FunctionCallNode> call)
        : call_(std::move(call)) {}

    FunctionCallNode &call() { return *call_; }
    WITH_ACCEPT()
};

// after crashing out, this is my current solution.
// i make a exprstatement class to let some edge case expressions "be" a
// statement node but hold expression node
//  whatever some stmt produces, it is a unique_ptr<StmtNode>
// so sometjing like length(a) is an unary expression (or that is how OUR
//  compiler treats it). so we declare a new class to inherit from stmt node,
//  but it holds a pointer to expression node (the unary expr node)
//
class ExprStmtNode : public StmtNode {
  private:
    std::unique_ptr<ExprNode> expr_;

  public:
    explicit ExprStmtNode(std::unique_ptr<ExprNode> expr)
        : expr_(std::move(expr)) {}

    ExprNode &expr() { return *expr_; }
    WITH_ACCEPT()
};

class GlobalDeclNode : public ASTNode {
  private:
    std::unique_ptr<IdNode> id_;
    std::unique_ptr<AnnotationNode> annotation_;
    std::optional<std::unique_ptr<ExprNode>> init_val_;

  public:
    GlobalDeclNode(std::unique_ptr<IdNode> id,
                   std::unique_ptr<AnnotationNode> annotation,
                   std::optional<std::unique_ptr<ExprNode>> init_val)
        : id_(std::move(id)), annotation_(std::move(annotation)),
          init_val_(std::move(init_val)) {}

    IdNode &id() { return *id_; }
    AnnotationNode &annotation() { return *annotation_; }
    // Returns the initialiser value for this GlobalDeclNode, if it exists. It's
    // on the caller to ensure this via has_init_val().
    ExprNode &init_val() { return *init_val_->get(); }

    inline bool has_init_val() { return init_val_.has_value(); }
    WITH_ACCEPT()
};

// ##############
// # STANDALONE #
// ##############

class UseNode : public ASTNode {
  private:
    std::unique_ptr<IdNode> id_;

  public:
    UseNode(std::unique_ptr<IdNode> id) : id_(std::move(id)) {}

    IdNode &id() { return *id_; }
    WITH_ACCEPT()
};

class DeclNode : public StmtNode {
  private:
    std::unique_ptr<IdNode> id_;
    std::unique_ptr<AnnotationNode> type_;

  public:
    DeclNode(std::unique_ptr<IdNode> id, std::unique_ptr<AnnotationNode> type)
        : id_(std::move(id)), type_(std::move(type)) {}

    IdNode &id() { return *id_; }
    AnnotationNode &type() { return *type_; }
    WITH_ACCEPT()
};

// ###############
// # DEFINITIONS #
// ###############

class FunctionDefNode : public ASTNode {
  private:
    std::unique_ptr<IdNode> id_;
    std::vector<std::unique_ptr<DeclNode>> params_;
    std::vector<std::unique_ptr<AnnotationNode>> ret_types_;
    std::unique_ptr<BlockNode> body_;

  public:
    FunctionDefNode(std::unique_ptr<IdNode> id,
                    std::vector<std::unique_ptr<DeclNode>> params,
                    std::vector<std::unique_ptr<AnnotationNode>> ret_types,
                    std::unique_ptr<BlockNode> body)
        : id_(std::move(id)), params_(std::move(params)),
          ret_types_(std::move(ret_types)), body_(std::move(body)) {}

    IdNode &id() { return *id_; }
    decltype(params_) &params() { return params_; }
    decltype(ret_types_) &ret_types() { return ret_types_; }
    BlockNode &body() { return *body_; }
    WITH_ACCEPT()
};

/** Method signature only (for .eti interface files; no body). */
class MethodDeclNode : public ASTNode {
  private:
    std::unique_ptr<IdNode> id_;
    std::vector<std::unique_ptr<DeclNode>> params_;
    std::vector<std::unique_ptr<AnnotationNode>> ret_types_;

  public:
    MethodDeclNode(std::unique_ptr<IdNode> id,
                   std::vector<std::unique_ptr<DeclNode>> params,
                   std::vector<std::unique_ptr<AnnotationNode>> ret_types)
        : id_(std::move(id)), params_(std::move(params)),
          ret_types_(std::move(ret_types)) {}

    IdNode &id() { return *id_; }
    decltype(params_) &params() { return params_; }
    decltype(ret_types_) &ret_types() { return ret_types_; }
    WITH_ACCEPT()
};

/** Root node for .eti interface files: list of method declarations. */
class InterfaceNode : public ASTNode {
  private:
    std::vector<std::unique_ptr<MethodDeclNode>> methods_;

  public:
    explicit InterfaceNode(std::vector<std::unique_ptr<MethodDeclNode>> methods)
        : methods_(std::move(methods)) {}
    decltype(methods_) &methods() { return methods_; }
    WITH_ACCEPT()
};

class ProgramNode : public ASTNode {
  private:
    std::vector<std::unique_ptr<UseNode>> uses_;
    std::vector<std::unique_ptr<ASTNode>> decls_;

  public:
    ProgramNode(std::vector<std::unique_ptr<UseNode>> uses,
                decltype(decls_) decls)
        : uses_(std::move(uses)), decls_(std::move(decls)) {}
    decltype(uses_) &uses() { return uses_; }
    decltype(decls_) &decls() { return decls_; }
    WITH_ACCEPT()
};

} // namespace eta
#endif
