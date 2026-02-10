#ifndef __AST_HPP__
#define __AST_HPP__

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <format>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace eta {

class ASTNode {
  public:
    virtual ~ASTNode() = default;
    virtual const std::string to_string() const = 0;
};

// ###############
// # EXPRESSIONS #
// ###############

class ExprNode : public ASTNode {};

// ###########################
// # EXPRESSIONS -> LITERALS #
// ###########################

template <typename T> class LiteralNode : public ExprNode {
  public:
    virtual ~LiteralNode() = default;
    virtual const T value() const = 0;
};

class NumNode : public LiteralNode<uint64_t> {
  private:
    uint64_t value_;

  public:
    explicit NumNode(uint64_t value) : value_(value) {};
    const uint64_t value() const override { return value_; }
    const std::string to_string() const override {
        return std::to_string(value_);
    }
};

class BoolNode : public LiteralNode<bool> {
  private:
    bool value_;

  public:
    explicit BoolNode(bool value) : value_(value) {};
    const bool value() const override { return value_; }
    const std::string to_string() const override {
        return value_ ? "true" : "false";
    }
};

class CharNode : public LiteralNode<char> {
  private:
    char value_;

  public:
    explicit CharNode(char value) : value_(value) {};
    const char value() const override { return value_; }
    const std::string to_string() const override {
        return std::string(1, value_);
    }
};

class StrNode : public LiteralNode<std::string> {
  private:
    std::string value_;

  public:
    explicit StrNode(std::string value) : value_(value) {};
    const std::string value() const override { return value_; }
    const std::string to_string() const override { return value_; }
};

// ##############################
// # EXPRESSIONS -> IDENTIFIERS #
// ##############################

class IdNode : public ExprNode {
  private:
    std::string name_;

  public:
    explicit IdNode(std::string name) : name_(name) {}
    const std::string name() const { return name_; }
    const std::string to_string() const override { return name_; }
};

// #########################
// # EXPRESSIONS -> BINOPS #
// #########################

enum BinOp {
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
    case PLUS: return "+";
    case MINUS: return "-";
    case TIMES: return "*";
    case HIGH_MULT: return "*>>";
    case DIV: return "/";
    case MOD: return "%";
    case EQ: return "==";
    case NEQ: return "!=";
    case LT: return "<";
    case LEQ: return "<=";
    case GT: return ">";
    case GEQ: return ">=";
    case AND: return "&";
    case OR: return "|";
  }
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

    const std::string to_string() const override {
        return std::format("({} {} {})", binop_tostring(op_),
                           left_->to_string(), right_->to_string());
    }
};

// ########################
// # EXPRESSIONS -> UNOPS #
// ########################

enum UnOp { UMINUS, NOT, LENGTH };

// clang-format off
static inline const std::string unop_tostring(UnOp op) {
  switch (op) {
    case UMINUS: return "-";
    case NOT: return "!";
    case LENGTH: return "length";
  }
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

    const std::string to_string() const override {
        return std::format("({} {})", unop_tostring(op_),
                           operand_->to_string());
    }
};

// #################################
// # EXPRESSIONS -> FUNCTION CALLS #
// #################################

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

    const std::string to_string() const override {
        std::ostringstream ss;
        for (size_t i = 0; i < args_.size(); i++) {
            if (i != 0) {
                ss << " ";
            }
            ss << args_[i]->to_string();
        }
        return std::format("({} {})", id_->to_string(), ss.str());
    }
};

// #########################
// # EXPRESSIONS -> ARRAYS #
// #########################

class ArrayNode : public ExprNode {
  private:
    std::vector<std::unique_ptr<ExprNode>> elements_;

  public:
    ArrayNode(std::vector<std::unique_ptr<ExprNode>> elements)
        : elements_(std::move(elements)) {}

    const std::vector<std::unique_ptr<ExprNode>> &elements() const {
        return elements_;
    }

    const std::string to_string() const override {
        std::ostringstream ss;
        for (size_t i = 0; i < elements_.size(); i++) {
            if (i != 0) {
                ss << " ";
            }
            ss << elements_[i]->to_string();
        }
        return std::format("({})", ss.str());
    }
};

// ##############
// # STATEMENTS #
// ##############

class StmtNode : public ASTNode {};

// #######################
// # STATEMENTS -> BLOCK #
// #######################

class BlockNode : public StmtNode {
  private:
    std::vector<std::unique_ptr<StmtNode>> body_;

  public:
    BlockNode(std::vector<std::unique_ptr<StmtNode>> body)
        : body_(std::move(body)) {}

    const std::vector<std::unique_ptr<StmtNode>> &body() const { return body_; }

    const std::string to_string() const override {
        std::ostringstream ss;
        for (size_t i = 0; i < body_.size(); i++) {
            if (i != 0) {
                ss << " ";
            }
            ss << body_[i]->to_string();
        }
        return std::format("({})", ss.str());
    }
};

// ####################
// # STATEMENTS -> IF #
// ####################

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
    const bool has_else() const { return or_else_.has_value(); }
    const StmtNode &or_else() {
        assert(or_else_);
        return **or_else_;
    }

    const std::string to_string() const override {
        if (or_else_.has_value()) {
            return std::format("(if {} {} {})", test_->to_string(),
                               then_->to_string(),
                               or_else_->get()->to_string());
        } else {
            return std::format("(if {} {})", test_->to_string(),
                               then_->to_string());
        }
    }
};

// #######################
// # STATEMENTS -> WHILE #
// #######################

class WhileNode : public StmtNode {
  private:
    std::unique_ptr<ExprNode> test_;
    std::unique_ptr<StmtNode> body_;

  public:
    WhileNode(std::unique_ptr<ExprNode> test, std::unique_ptr<StmtNode> body)
        : test_(std::move(test)), body_(std::move(body)) {}

    const ExprNode &test() const { return *test_; }
    const StmtNode &body() const { return *body_; }

    const std::string to_string() const override {
        return std::format("(while {} {})", test_->to_string(),
                           body_->to_string());
    }
};

} // namespace eta
#endif
