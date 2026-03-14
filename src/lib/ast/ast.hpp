#ifndef __AST_HPP__
#define __AST_HPP__

#include "location_t.hpp"
#include "type.hpp"
#include "visitor.hpp"
#include <cassert>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#define WITH_ACCEPT()                                                          \
  void accept(Visitor &visitor) { visitor.visit(*this); }

namespace eta::ast {

class Node {
public:
  std::unique_ptr<IType> type = nullptr;
  location_t loc;

  virtual ~Node() = default;

  virtual void accept(Visitor &visitor) = 0;
};

// ###############
// # EXPRESSIONS #
// ###############

class Expr : public Node {};

class Literal : public Expr {};

// Example: 42, 0, 100
class Num : public Literal {
private:
  uint64_t value_;

public:
  explicit Num(uint64_t value) : value_(value) {};
  uint64_t value() { return value_; }
  WITH_ACCEPT()
};

// Example: true, false
class Bool : public Literal {
private:
  bool value_;

public:
  explicit Bool(bool value) : value_(value) {};
  bool value() { return value_; }
  WITH_ACCEPT()
};

// Example: 'a', '\n', '0'
class Char : public Literal {
private:
  uint64_t value_; // Display form (e.g. "\\n", "\\t") matching lexer output

public:
  explicit Char(uint64_t value) : value_(value) {};
  uint64_t &value() { return value_; }
  WITH_ACCEPT()
};

// Example: "hello", "world\n"
class Str : public Literal {
private:
  std::vector<uint64_t> value_;

public:
  explicit Str(std::vector<uint64_t> value) : value_(value) {};
  std::vector<uint64_t> value() { return value_; }
  WITH_ACCEPT()
};

// Example: x, foo, myVar
// Note: Id is used for both variable and function names
class Id : public Expr {
private:
  std::string name_;

public:
  explicit Id(std::string name) : name_(name) {}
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

// Example: x + 1, a * b, i < n, flag & true
class BinaryExpr : public Expr {
private:
  BinOp op_;
  std::unique_ptr<Expr> left_;
  std::unique_ptr<Expr> right_;

public:
  BinaryExpr(BinOp op, std::unique_ptr<Expr> left, std::unique_ptr<Expr> right)
      : op_(op), left_(std::move(left)), right_(std::move(right)) {}

  BinOp op() { return op_; }
  Expr &left() { return *left_; }
  Expr &right() { return *right_; }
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

// Example: -x, !flag, length(arr) 
// Note: length(arr) is represented as a UnaryExpr with op_ = LENGTH and operand_ = arr
class UnaryExpr : public Expr {
private:
  UnOp op_;
  std::unique_ptr<Expr> operand_;

public:
  UnaryExpr(UnOp op, std::unique_ptr<Expr> operand)
      : op_(op), operand_(std::move(operand)) {}

  UnOp op() { return op_; }
  Expr &operand() const { return *operand_; }
  WITH_ACCEPT()
};

// Example: foo(1, 2), println("hi"), gcd(a, b)
class FunctionCall : public Expr {
private:
  std::unique_ptr<Id> id_;
  std::vector<std::unique_ptr<Expr>> args_;

public:
  FunctionCall(std::unique_ptr<Id> id, std::vector<std::unique_ptr<Expr>> args)
      : id_(std::move(id)), args_(std::move(args)) {};

  Id &id() { return *id_; }
  std::vector<std::unique_ptr<Expr>> &args() { return args_; }
  WITH_ACCEPT()
};

// Example: {1, 2, 3}, {"hello", "world"}
class Array : public Expr {
private:
  std::vector<std::unique_ptr<Expr>> elements_;

public:
  Array(std::vector<std::unique_ptr<Expr>> elements)
      : elements_(std::move(elements)) {}

  std::vector<std::unique_ptr<Expr>> &elements() { return elements_; }
  WITH_ACCEPT()
};

// Example: arr[0], matrix[i], getName()[0]
class SubscriptExpr : public Expr {
private:
  std::unique_ptr<Expr> arr_;
  std::unique_ptr<Expr> index_;

public:
  SubscriptExpr(std::unique_ptr<Expr> arr, std::unique_ptr<Expr> index)
      : arr_(std::move(arr)), index_(std::move(index)) {}

  Expr &arr() { return *arr_; }
  Expr &index() { return *index_; }
  WITH_ACCEPT()
};

// #########
// # TYPES #
// #########

// Type annotations used in declarations
class Annotation : public Node {};

// Example: int (as in x: int)
class IntAnnotation : public Annotation {
  WITH_ACCEPT()
};

// Example: bool (as in flag: bool)
class BoolAnnotation : public Annotation {
  WITH_ACCEPT()
};

// Example: int[], bool[], int[5], int[][] (nested arrays)
/*
int[5][8] = 
ArrayAnnotation(
  ArrayAnnotation(
      inner = IntAnnot,
      size = 8
  ),
  size = 5
)
*/
class ArrayAnnotation : public Annotation {
private:
  std::unique_ptr<Annotation> inner_annotation_;
  std::optional<std::unique_ptr<Expr>> size_;

public:
  ArrayAnnotation(std::unique_ptr<Annotation> inner_annotation,
                  std::optional<std::unique_ptr<Expr>> size = std::nullopt)
      : inner_annotation_(std::move(inner_annotation)), size_(std::move(size)) {
  }

  Annotation &inner_annotation() { return *inner_annotation_; }
  bool has_size() { return size_.has_value(); }
  Expr &size() { return **size_; }
  WITH_ACCEPT()
};

// ###########
// # LVALUES #
// ###########

class Lval : public Node {};

// Example: x (on the left side of assignment, as in x = 5)
class IdLval : public Lval {
private:
  std::unique_ptr<Id> id_;

public:
  IdLval(std::unique_ptr<Id> id) : id_(std::move(id)) {}
  Id &id() { return *id_; }
  WITH_ACCEPT()
};

// Example: arr[0] (on the left side, as in arr[0] = 5), g1()[0] = 3
class SubscriptLval : public Lval {
private:
  // This is an ASTNode instead
  // of LvalNode because g1()[0] = RHS is legal
  std::unique_ptr<Node> arr_;
  std::unique_ptr<Expr> index_;
  std::optional<std::unique_ptr<Expr>> size_;

public:
  SubscriptLval(std::unique_ptr<Node> arr, std::unique_ptr<Expr> index,
                std::optional<std::unique_ptr<Expr>> size)
      : arr_(std::move(arr)), index_(std::move(index)), size_(std::move(size)) {
  }

  Node &arr() { return *arr_; }
  Expr &index() { return *index_; }
  // Returns the size specified by this subscript lval, if it exists. It is on
  // the caller to ensure it exists with has_size().
  Expr &size() { return *size_->get(); }

  inline bool has_size() { return size_.has_value(); }
  WITH_ACCEPT()
};

// ##############
// # STATEMENTS #
// ##############

class Stmt : public Node {};

// Example: { s1; s2; s3 } — a sequence of statements wrapped in braces
class Block : public Stmt {
private:
  std::vector<std::unique_ptr<Stmt>> body_;

public:
  Block(std::vector<std::unique_ptr<Stmt>> body) : body_(std::move(body)) {}

  std::vector<std::unique_ptr<Stmt>> &body() { return body_; }
  WITH_ACCEPT()
};

// Example: if (x > 0) { ... } else { ... }
class If : public Stmt {
private:
  std::unique_ptr<Expr> test_;
  std::unique_ptr<Stmt> then_;
  std::optional<std::unique_ptr<Stmt>> or_else_;

public:
  If(std::unique_ptr<Expr> test, std::unique_ptr<Stmt> then,
     std::optional<std::unique_ptr<Stmt>> or_else)
      : test_(std::move(test)), then_(std::move(then)),
        or_else_(std::move(or_else)) {}

  Expr &test() { return *test_; }
  Stmt &then() { return *then_; }
  // Returns the else branch for the if-statement. It is on the caller to
  // ensure that this exists with has_else().
  Stmt &or_else() {
    assert(or_else_);
    return **or_else_;
  }

  bool has_else() { return or_else_.has_value(); }
  WITH_ACCEPT()
};

// Example: while (i < n) { ... }
class While : public Stmt {
private:
  std::unique_ptr<Expr> test_;
  std::unique_ptr<Stmt> body_;

public:
  While(std::unique_ptr<Expr> test, std::unique_ptr<Stmt> body)
      : test_(std::move(test)), body_(std::move(body)) {}

  Expr &test() { return *test_; }
  Stmt &body() { return *body_; }
  WITH_ACCEPT()
};

// Example: return x, return a, b (multiple return values)
class Return : public Stmt {
private:
  std::vector<std::unique_ptr<Expr>> values_;

public:
  Return(std::vector<std::unique_ptr<Expr>> values)
      : values_(std::move(values)) {}

  std::vector<std::unique_ptr<Expr>> &values() { return values_; }
  WITH_ACCEPT()
};

// Example: x = 5, a, b = swap(b, a), x: int = 3, x: int[] = {1, 2}
class Assignment : public Stmt {
private:
  std::vector<std::unique_ptr<Node>> lhs_;
  std::vector<std::unique_ptr<Expr>> init_vals_;

public:
  Assignment(std::vector<std::unique_ptr<Node>> lhs,
             std::vector<std::unique_ptr<Expr>> init_vals)
      : lhs_(std::move(lhs)), init_vals_(std::move(init_vals)) {}

  std::vector<std::unique_ptr<Node>> &lhs() { return lhs_; }
  std::vector<std::unique_ptr<Expr>> &init_vals() { return init_vals_; }

  bool has_init_vals() { return !init_vals_.empty(); }
  WITH_ACCEPT()
};

/** Procedure call as a statement (e.g. print("hi");). Printed as (id args), not
 * (= _ (id args)). */
class CallStmt : public Stmt {
private:
  std::unique_ptr<FunctionCall> call_;

public:
  explicit CallStmt(std::unique_ptr<FunctionCall> call)
      : call_(std::move(call)) {}

  FunctionCall &call() { return *call_; }
  WITH_ACCEPT()
};

// Example: x: int = 5, arr: int[] = {1, 2} (top-level global declarations)
class GlobalDecl : public Node {
private:
  std::unique_ptr<Id> id_;
  std::unique_ptr<Annotation> annotation_;
  std::optional<std::unique_ptr<Expr>> init_val_;

public:
  GlobalDecl(std::unique_ptr<Id> id, std::unique_ptr<Annotation> annotation,
             std::optional<std::unique_ptr<Expr>> init_val)
      : id_(std::move(id)), annotation_(std::move(annotation)),
        init_val_(std::move(init_val)) {}

  Id &id() { return *id_; }
  Annotation &annotation() { return *annotation_; }
  // Returns the initialiser value for this GlobalDeclNode, if it exists. It's
  // on the caller to ensure this via has_init_val().
  Expr &init_val() { return *init_val_->get(); }

  inline bool has_init_val() { return init_val_.has_value(); }
  WITH_ACCEPT()
};

// ##############
// # STANDALONE #
// ##############

// Example: use io, use conv
class Use : public Node {
private:
  std::unique_ptr<Id> id_;

public:
  Use(std::unique_ptr<Id> id) : id_(std::move(id)) {}

  Id &id() { return *id_; }
  WITH_ACCEPT()
};
// Note: Decl is used for both function parameters and local variable declarations
// Example: x: int, arr: int[], y: bool, z: int[5] 
// (function parameters and local variable declarations)
class Decl : public Stmt {
private:
  std::unique_ptr<Id> id_;
  std::unique_ptr<Annotation> annotation_;

public:
  Decl(std::unique_ptr<Id> id, std::unique_ptr<Annotation> annotation)
      : id_(std::move(id)), annotation_(std::move(annotation)) {}

  Id &id() { return *id_; }
  Annotation &annotation() { return *annotation_; }
  WITH_ACCEPT()
};

// ###############
// # DEFINITIONS #
// ###############

class FunctionDef : public Node {
private:
  std::unique_ptr<Id> id_;
  std::vector<std::unique_ptr<Decl>> params_;
  std::vector<std::unique_ptr<Annotation>> ret_annotations_;
  std::unique_ptr<Block> body_;

public:
  FunctionDef(std::unique_ptr<Id> id, std::vector<std::unique_ptr<Decl>> params,
              std::vector<std::unique_ptr<Annotation>> ret_annotations,
              std::unique_ptr<Block> body)
      : id_(std::move(id)), params_(std::move(params)),
        ret_annotations_(std::move(ret_annotations)), body_(std::move(body)) {}

  Id &id() { return *id_; }
  decltype(params_) &params() { return params_; }
  decltype(ret_annotations_) &ret_annotations() { return ret_annotations_; }
  Block &body() { return *body_; }
  WITH_ACCEPT()
};

/** Method signature only (for .eti interface files; no body). */
class MethodDecl : public Node {
private:
  std::unique_ptr<Id> id_;
  std::vector<std::unique_ptr<Decl>> params_;
  std::vector<std::unique_ptr<Annotation>> ret_annotations_;

public:
  MethodDecl(std::unique_ptr<Id> id, std::vector<std::unique_ptr<Decl>> params,
             std::vector<std::unique_ptr<Annotation>> ret_annotations)
      : id_(std::move(id)), params_(std::move(params)),
        ret_annotations_(std::move(ret_annotations)) {}

  Id &id() { return *id_; }
  decltype(params_) &params() { return params_; }
  decltype(ret_annotations_) &ret_annotations() { return ret_annotations_; }
  WITH_ACCEPT()
};

/** Root node for .eti interface files: list of method declarations. */
class Interface : public Node {
private:
  std::vector<std::unique_ptr<MethodDecl>> methods_;

public:
  explicit Interface(std::vector<std::unique_ptr<MethodDecl>> methods)
      : methods_(std::move(methods)) {}
  decltype(methods_) &methods() { return methods_; }
  WITH_ACCEPT()
};

class Program : public Node {
private:
  std::vector<std::unique_ptr<Use>> uses_;
  std::vector<std::unique_ptr<Node>> decls_;

public:
  Program(std::vector<std::unique_ptr<Use>> uses, decltype(decls_) decls)
      : uses_(std::move(uses)), decls_(std::move(decls)) {}
  decltype(uses_) &uses() { return uses_; }
  decltype(decls_) &decls() { return decls_; }
  WITH_ACCEPT()
};

} // namespace eta::ast
#endif
