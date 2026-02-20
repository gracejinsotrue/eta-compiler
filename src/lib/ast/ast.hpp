#pragma once

#ifndef __AST_HPP__
#define __AST_HPP__

#include "ast_visitor.hpp"
#include <cassert>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#define WITH_ACCEPT()                                                          \
    void accept(ASTVisitor &visitor) const { visitor.visit(*this); }

namespace eta {

class ASTNode {
  public:
    virtual ~ASTNode() = default;
    // virtual const std::string to_string() const = 0;

    virtual void accept(ASTVisitor &visitor) const = 0;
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
    const uint64_t value() const { return value_; }
    // const std::string to_string() const override {
    //     return std::to_string(value_);
    // }
    WITH_ACCEPT()
};

class BoolNode : public LiteralNode {
  private:
    bool value_;

  public:
    explicit BoolNode(bool value) : value_(value) {};
    const bool value() const { return value_; }
    // const std::string to_string() const override {
    //     return value_ ? "true" : "false";
    // }
    WITH_ACCEPT()
};

class CharNode : public LiteralNode {
  private:
    std::string value_;  // Display form (e.g. "\\n", "\\t") matching lexer output

  public:
    explicit CharNode(std::string value) : value_(std::move(value)) {};
    const std::string &value() const { return value_; }
    // const std::string to_string() const override {
    //     return std::string(1, value_);
    // }
    WITH_ACCEPT()
};

class StrNode : public LiteralNode {
  private:
    std::string value_;

  public:
    explicit StrNode(std::string value) : value_(value) {};
    const std::string value() const { return value_; }
    // const std::string to_string() const override { return value_; }
    WITH_ACCEPT()
};

class IdNode : public ExprNode {
  private:
    std::string name_;

  public:
    explicit IdNode(std::string name) : name_(name) {}
    const std::string name() const { return name_; }
    // const std::string to_string() const override { return name_; }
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
static inline const std::string binop_tostring(BinOp op) {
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

    const BinOp op() const { return op_; }
    const ExprNode &left() const { return *left_; }
    const ExprNode &right() const { return *right_; }

    // const std::string to_string() const override {
    //     return std::format("({} {} {})", binop_tostring(op_),
    //                        left_->to_string(), right_->to_string());
    // }
    WITH_ACCEPT()
};

enum class UnOp { UMINUS, NOT, LENGTH };

// clang-format off
static inline const std::string unop_tostring(UnOp op) {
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

    const UnOp op() const { return op_; }
    const ExprNode &operand() const { return *operand_; }

    // const std::string to_string() const override {
    //     return std::format("({} {})", unop_tostring(op_),
    //                        operand_->to_string());
    // }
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

    const IdNode &id() const { return *id_; }
    const std::vector<std::unique_ptr<ExprNode>> &args() const { return args_; }

    // const std::string to_string() const override {
    //     std::ostringstream ss;
    //     for (size_t i = 0; i < args_.size(); i++) {
    //         if (i != 0) {
    //             ss << " ";
    //         }
    //         ss << args_[i]->to_string();
    //     }
    //     return std::format("({} {})", id_->to_string(), ss.str());
    // }
    WITH_ACCEPT()
};

class ArrayNode : public ExprNode {
  private:
    std::vector<std::unique_ptr<ExprNode>> elements_;

  public:
    ArrayNode(std::vector<std::unique_ptr<ExprNode>> elements)
        : elements_(std::move(elements)) {}

    const std::vector<std::unique_ptr<ExprNode>> &elements() const {
        return elements_;
    }

    // const std::string to_string() const override {
    //     std::ostringstream ss;
    //     for (size_t i = 0; i < elements_.size(); i++) {
    //         if (i != 0) {
    //             ss << " ";
    //         }
    //         ss << elements_[i]->to_string();
    //     }
    //     return std::format("({})", ss.str());
    // }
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

    const ExprNode &arr() const { return *arr_; }
    const ExprNode &index() const { return *index_; }

    WITH_ACCEPT()
};

// #########
// # TYPES #
// #########

class TypeAnnotationNode : public ASTNode {};

class IntAnnotationNode : public TypeAnnotationNode {
    WITH_ACCEPT()
};

class BoolAnnotationNode : public TypeAnnotationNode {
    WITH_ACCEPT()
};

class ArrayAnnotationNode : public TypeAnnotationNode {
  private:
    std::unique_ptr<TypeAnnotationNode> inner_type_;
    std::optional<std::unique_ptr<ExprNode>> size_;

  public:
    ArrayAnnotationNode(std::unique_ptr<TypeAnnotationNode> inner_type,
                        std::optional<std::unique_ptr<ExprNode>> size = std::nullopt)
        : inner_type_(std::move(inner_type)), size_(std::move(size)) {}

    const TypeAnnotationNode &inner_type() const { return *inner_type_; }
    bool has_size() const { return size_.has_value(); }
    const ExprNode &size() const { return **size_; }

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
    const IdNode &id() const { return *id_; }

    WITH_ACCEPT()
};

class SubscriptLvalNode : public LvalNode {
  private:
    std::unique_ptr<LvalNode> arr_;
    std::unique_ptr<ExprNode> index_;
    std::optional<std::unique_ptr<ExprNode>> size_;

  public:
    SubscriptLvalNode(std::unique_ptr<LvalNode> arr,
                      std::unique_ptr<ExprNode> index,
                      std::optional<std::unique_ptr<ExprNode>> size)
        : arr_(std::move(arr)), index_(std::move(index)),
          size_(std::move(size)) {}

    const LvalNode &arr() const { return *arr_; }
    const ExprNode &index() const { return *index_; }
    // Returns the size specified by this subscript lval, if it exists. It is on
    // the caller to ensure it exists with has_size().
    const ExprNode &size() const { return *size_->get(); }

    inline const bool has_size() const { return size_.has_value(); }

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

    const std::vector<std::unique_ptr<StmtNode>> &body() const { return body_; }

    // const std::string to_string() const override {
    //     std::ostringstream ss;
    //     for (size_t i = 0; i < body_.size(); i++) {
    //         if (i != 0) {
    //             ss << " ";
    //         }
    //         ss << body_[i]->to_string();
    //     }
    //     return std::format("({})", ss.str());
    // }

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

    const ExprNode &test() const { return *test_; }
    const StmtNode &then() const { return *then_; }
    // Returns the else branch for the if-statement. It is on the caller to
    // ensure that this exists with has_else().
    const StmtNode &or_else() const {
        assert(or_else_);
        return **or_else_;
    }

    const bool has_else() const { return or_else_.has_value(); }
    // const std::string to_string() const override {
    //     if (or_else_.has_value()) {
    //         return std::format("(if {} {} {})", test_->to_string(),
    //                            then_->to_string(),
    //                            or_else_->get()->to_string());
    //     } else {
    //         return std::format("(if {} {})", test_->to_string(),
    //                            then_->to_string());
    //     }
    // }

    WITH_ACCEPT()
};

class WhileNode : public StmtNode {
  private:
    std::unique_ptr<ExprNode> test_;
    std::unique_ptr<StmtNode> body_;

  public:
    WhileNode(std::unique_ptr<ExprNode> test, std::unique_ptr<StmtNode> body)
        : test_(std::move(test)), body_(std::move(body)) {}

    const ExprNode &test() const { return *test_; }
    const StmtNode &body() const { return *body_; }

    // const std::string to_string() const override {
    //     return std::format("(while {} {})", test_->to_string(),
    //                        body_->to_string());
    // }

    WITH_ACCEPT()
};

class ReturnNode : public StmtNode {
  private:
    std::vector<std::unique_ptr<ExprNode>> values_;

  public:
    ReturnNode(std::vector<std::unique_ptr<ExprNode>> values)
        : values_(std::move(values)) {}

    const std::vector<std::unique_ptr<ExprNode>> &values() const {
        return values_;
    }

    WITH_ACCEPT()
};

class AssignmentNode : public StmtNode {
  private:
    std::vector<std::unique_ptr<ASTNode>> lhs_;
    std::optional<std::unique_ptr<ExprNode>> init_val_;

  public:
    AssignmentNode(std::vector<std::unique_ptr<ASTNode>> lhs,
                   std::optional<std::unique_ptr<ExprNode>> init_val)
        : lhs_(std::move(lhs)), init_val_(std::move(init_val)) {}

    const std::vector<std::unique_ptr<ASTNode>> &lhs() const { return lhs_; }

    // Returns the initialiser value node in this assignment, if it exists. It's
    // on the caller to ensure this with has_init_val().
    const ExprNode &init_val() const { return *init_val_->get(); }

    const bool has_init_val() const { return init_val_.has_value(); }

    WITH_ACCEPT()
};

/** Procedure call as a statement (e.g. print("hi");). Printed as (id args), not (= _ (id args)). */
class CallStmtNode : public StmtNode {
  private:
    std::unique_ptr<FunctionCallNode> call_;

  public:
    explicit CallStmtNode(std::unique_ptr<FunctionCallNode> call)
        : call_(std::move(call)) {}

    const FunctionCallNode &call() const { return *call_; }

    WITH_ACCEPT()
};

class GlobalDeclNode : public ASTNode {
  private:
    std::unique_ptr<IdNode> id_;
    std::unique_ptr<TypeAnnotationNode> type_;
    std::optional<std::unique_ptr<ExprNode>> init_val_;

  public:
    GlobalDeclNode(std::unique_ptr<IdNode> id,
                   std::unique_ptr<TypeAnnotationNode> type,
                   std::optional<std::unique_ptr<ExprNode>> init_val)
        : id_(std::move(id)), type_(std::move(type)),
          init_val_(std::move(init_val)) {}

    const IdNode &id() const { return *id_; }
    const TypeAnnotationNode &type() const { return *type_; }
    // Returns the initialiser value for this GlobalDeclNode, if it exists. It's
    // on the caller to ensure this via has_init_val().
    const ExprNode &init_val() const { return *init_val_->get(); }

    inline const bool has_init_val() const { return init_val_.has_value(); }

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

    const IdNode &id() const { return *id_; }

    WITH_ACCEPT()
};

class DeclNode : public StmtNode {
  private:
    std::unique_ptr<IdNode> id_;
    std::unique_ptr<TypeAnnotationNode> type_;

  public:
    DeclNode(std::unique_ptr<IdNode> id,
             std::unique_ptr<TypeAnnotationNode> type)
        : id_(std::move(id)), type_(std::move(type)) {}

    const IdNode &id() const { return *id_; }
    const TypeAnnotationNode &type() const { return *type_; }

    WITH_ACCEPT()
};

// ###############
// # DEFINITIONS #
// ###############

class FunctionDefNode : public ASTNode {
  private:
    std::unique_ptr<IdNode> id_;
    std::vector<std::unique_ptr<DeclNode>> params_;
    std::vector<std::unique_ptr<TypeAnnotationNode>> ret_types_;
    std::unique_ptr<BlockNode> body_;

  public:
    FunctionDefNode(std::unique_ptr<IdNode> id,
                    std::vector<std::unique_ptr<DeclNode>> params,
                    std::vector<std::unique_ptr<TypeAnnotationNode>> ret_types,
                    std::unique_ptr<BlockNode> body)
        : id_(std::move(id)), params_(std::move(params)),
          ret_types_(std::move(ret_types)), body_(std::move(body)) {}

    const IdNode &id() const { return *id_; }
    const decltype(params_) &params() const { return params_; }
    const decltype(ret_types_) &ret_types() const { return ret_types_; }
    const BlockNode &body() const { return *body_; }

    WITH_ACCEPT()
};

/** Method signature only (for .eti interface files; no body). */
class MethodDeclNode : public ASTNode {
  private:
    std::unique_ptr<IdNode> id_;
    std::vector<std::unique_ptr<DeclNode>> params_;
    std::vector<std::unique_ptr<TypeAnnotationNode>> ret_types_;

  public:
    MethodDeclNode(std::unique_ptr<IdNode> id,
                   std::vector<std::unique_ptr<DeclNode>> params,
                   std::vector<std::unique_ptr<TypeAnnotationNode>> ret_types)
        : id_(std::move(id)), params_(std::move(params)),
          ret_types_(std::move(ret_types)) {}

    const IdNode &id() const { return *id_; }
    const decltype(params_) &params() const { return params_; }
    const decltype(ret_types_) &ret_types() const { return ret_types_; }

    WITH_ACCEPT()
};

/** Root node for .eti interface files: list of method declarations. */
class InterfaceNode : public ASTNode {
  private:
    std::vector<std::unique_ptr<MethodDeclNode>> methods_;

  public:
    explicit InterfaceNode(
        std::vector<std::unique_ptr<MethodDeclNode>> methods)
        : methods_(std::move(methods)) {}

    const decltype(methods_) &methods() const { return methods_; }

    WITH_ACCEPT()
};

class ProgramNode : public ASTNode {
  private:
    std::vector<std::unique_ptr<UseNode>> uses_;
    std::vector<std::unique_ptr<GlobalDeclNode>> globals_;
    std::vector<std::unique_ptr<FunctionDefNode>> methods_;

  public:
    ProgramNode(std::vector<std::unique_ptr<UseNode>> uses,
                std::vector<std::unique_ptr<GlobalDeclNode>> globals,
                std::vector<std::unique_ptr<FunctionDefNode>> methods)
        : uses_(std::move(uses)), globals_(std::move(globals)),
          methods_(std::move(methods)) {}

    const decltype(uses_) &uses() const { return uses_; }
    const decltype(globals_) &globals() const { return globals_; }
    const decltype(methods_) &methods() const { return methods_; }

    WITH_ACCEPT()
};

} // namespace eta
#endif
