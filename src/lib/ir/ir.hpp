/**
 * This class defines IR nodes, both high-level and canonical.
 * Canonical IR nodes are same as high-level, except:
 * 1. ESeq and ECall should not exist in canonical form.
 * 2. SCall is added to the canonical statements.
 */

#ifndef __IR_AST_HPP__
#define __IR_AST_HPP__

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "backend-utils/fresh_gen.hpp"
#include "visitor.hpp"
#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace eta::canon {
class BasicBlock;
}

namespace eta::ir {

#define WITH_ACCEPT_IR()                                                       \
  void accept(Visitor &visitor) override { visitor.visit(*this); }

template <typename T>
concept JoinableElement = std::constructible_from<std::string, T>
                          || std::integral<T> || requires(T t) {
                               { *t } -> std::convertible_to<std::string>;
                             } || requires(T t) {
                               {
                                 t->to_string(0)
                               } -> std::convertible_to<std::string>;
                             };
template <typename R>
concept Joinable
    = std::ranges::random_access_range<R> && std::ranges::sized_range<R>
      && JoinableElement<std::ranges::range_value_t<R>>;

/** Join a vector-like object whose elements can be directly
 * converted to a string, or can be converted to a string
 * when dereferenced. */
template <Joinable R>
std::string join(R &&iterable, std::string delim = ",", size_t depth = 0) {
  std::ostringstream os;
  for (size_t i = 0; i < iterable.size(); i++) {
    if (i > 0)
      os << delim;
    if constexpr (std::constructible_from<std::string, decltype(iterable[i])>) {
      os << std::string(iterable[i]);
    } else if constexpr (std::integral<
                             std::remove_cvref_t<decltype(iterable[i])>>) {
      os << std::to_string(iterable[i]);
    } else if constexpr (requires { iterable[i]->to_string(0); }) {
      os << iterable[i]->to_string(depth);
    } else if constexpr (requires { *iterable[i]; }) {
      if (iterable[i])
        os << std::string(*iterable[i]);
    }
  }
  return os.str();
};

class Node {
public:
  virtual ~Node() = default;

  virtual void accept(Visitor &visitor) = 0;

  /** Perform a runtime check to see if the current ir::Node can be casted to
   * the target subtype T
   */
  template <typename T>
    requires(std::derived_from<T, Node>)
  bool is() const {
    return dynamic_cast<const T *>(this) != nullptr;
  }

  /** Downcast cast a unique_ptr holding an arbitrary ir::Node to
   * a specific ir::Node subtype.
   *
   * Creates a new unique_ptr holding the specified type, releasing the
   * original unique_ptr.
   *
   * Only use this when you know for certain that this cast is safe.
   */
  template <typename T, typename U>
    requires(std::derived_from<T, Node> && std::derived_from<U, Node>)
  static std::unique_ptr<T> take_as(std::unique_ptr<U> &ptr) {
    return std::unique_ptr<T>(static_cast<T *>(ptr.release()));
  }

  virtual std::string to_string(size_t depth = 0);
};

template <typename T> T *as(ir::Node *n) {
  static_assert(std::is_base_of_v<ir::Node, T>);
  return dynamic_cast<T *>(n);
};

template <typename T> T *as(ir::Node &n) {
  static_assert(std::is_base_of_v<ir::Node, T>);
  return dynamic_cast<T *>(&n);
};

// Base class for all IR expressions (nodes that produce a value).
class Expr : public Node {
public:
  virtual bool is_const() const { return false; }
  virtual bool is_temp() const { return false; }
  virtual bool is_mem() const { return false; }
  virtual bool is_binop() const { return false; }
  virtual bool is_eseq() const { return false; }
  virtual bool is_name() const { return false; }
  virtual Const *get_const() { return nullptr; }
  virtual Temp *get_temp() { return nullptr; }
  virtual Mem *get_mem() { return nullptr; }
  virtual BinOp *get_binop() { return nullptr; }
  virtual ESeq *get_eseq() { return nullptr; }
};

// Base class for all IR statements (nodes executed for side effects).
class Stmt : public Node {
private:
  canon::BasicBlock *parent_block_;
  std::list<std::unique_ptr<Stmt>>::iterator block_pos_;

public:
  canon::BasicBlock &parent() {
    if (!parent_block_)
      throw std::runtime_error("This stmt has no parent");
    return *parent_block_;
  }
  void set_parent(canon::BasicBlock &block) { parent_block_ = &block; }
  void set_pos(std::list<std::unique_ptr<Stmt>>::iterator it) {
    block_pos_ = it;
  }
  std::list<std::unique_ptr<Stmt>>::iterator get_pos() { return block_pos_; }

  virtual bool is_terminator() const { return false; }
  // virtual bool is_phi() const { return false; }
  // virtual bool is_label() const { return false; }
  // virtual bool is_move() const {return false;}
  // virtual Jump* get_jump() { return nullptr; }
  // virtual CJump* get_cjump() { return nullptr; }
  // virtual Return2* get_return() { return nullptr; }
  // virtual Label* get_label() { return nullptr; }
  // virtual Phi* get_phi() { return nullptr; }
  // virtual Move* get_move() { return nullptr; }
};

// Expressions

// An integer constant value.
class Const : public Expr {
private:
  uint64_t value_;

public:
  Const(uint64_t value) : value_(value) {};
  uint64_t value() { return value_; }
  std::string to_string(size_t depth = 0) override;
  bool is_const() const override { return true; }
  Const *get_const() override { return this; }
  static std::unique_ptr<Const> make(uint64_t value) {
    return std::make_unique<Const>(value);
  }
  WITH_ACCEPT_IR()
};

// A temporary register (abstract machine register identified by name).
class Temp : public Expr {
private:
  temp::Temp tmp;

public:
  Temp(temp::Temp t) : tmp(t) {};
  temp::Temp &value() { return tmp; }
  void change_value(temp::Temp t) { tmp = t; }
  void set_subscript(uint64_t s) { tmp.subscript = s; }
  bool is_temp() const override { return true; }
  bool is_special() { return tmp.is_special(); }
  Temp *get_temp() override { return this; }
  std::string to_string(size_t depth = 0) override;
  static std::unique_ptr<Temp> make(temp::Temp t) {
    return std::make_unique<Temp>(t);
  }
  WITH_ACCEPT_IR()
};

// A memory access: loads from or stores to the address given by the inner
// expression.
class Mem : public Expr {
private:
  std::unique_ptr<Expr> expr_;

public:
  Mem(std::unique_ptr<Expr> expr) : expr_(std::move(expr)) {};
  Expr &expr() { return *expr_; }
  // expr ptr returns reference so folding can swap the node out if needed
  std::unique_ptr<Expr> &expr_ptr() { return expr_; }
  std::string to_string(size_t depth = 0) override;
  bool is_mem() const override { return true; }
  Mem *get_mem() override { return this; }
  void change_address(std::unique_ptr<Expr> e) { expr_ = std::move(e); }
  static std::unique_ptr<Mem> make(decltype(expr_) expr) {
    return std::make_unique<Mem>(std::move(expr));
  }
  WITH_ACCEPT_IR()
};

// A symbolic name (label reference), used to refer to a code or data label as a
// value.
class Name : public Expr {
private:
  temp::Label lbl_;

public:
  Name(temp::Label l) : lbl_(l) {};
  std::string name() { return lbl_.name; }
  temp::Label label() { return lbl_; }
  std::string to_string(size_t depth = 0) override;
  bool is_name() const override { return true; }
  static std::unique_ptr<Name> make(temp::Label name) {
    return std::make_unique<Name>(name);
  }
  WITH_ACCEPT_IR()
};

// Binary operator types for BinOp nodes.
enum class OpType {
  ADD,
  SUB,
  MUL,
  HMUL,
  MOD,
  AND,
  DIV,
  OR,
  XOR,
  LSHIFT,
  RSHIFT,
  ARSHIFT,
  EQ,
  NEQ,
  LT,
  ULT,
  GT,
  LEQ,
  GEQ
};

static inline OpType convert_op(ast::BinOp op) {
  using ast::BinOp;
  switch (op) {
  case BinOp::PLUS:
    return OpType::ADD;
  case BinOp::MINUS:
    return OpType::SUB;
  case BinOp::TIMES:
    return OpType::MUL;
  case BinOp::HIGH_MULT:
    return OpType::HMUL;
  case BinOp::DIV:
    return OpType::DIV;
  case BinOp::MOD:
    return OpType::MOD;
  case BinOp::EQ:
    return OpType::EQ;
  case BinOp::NEQ:
    return OpType::NEQ;
  case BinOp::LT:
    return OpType::LT;
  case BinOp::LEQ:
    return OpType::LEQ;
  case BinOp::GEQ:
    return OpType::GEQ;
  case BinOp::GT:
    return OpType::GT;
  case BinOp::AND:
    return OpType::AND;
  case BinOp::OR:
    return OpType::OR;
  default:
    throw std::runtime_error(
        "Unidentified binary operation in IR generation. ");
  }
}

// clang-format off
static inline std::string optype_tostring(OpType op) {
  switch (op) {
    case OpType::ADD: return "ADD";
    case OpType::SUB: return "SUB";
    case OpType::MUL: return "MUL";
    case OpType::HMUL: return "HMUL";
    case OpType::DIV: return "DIV";
    case OpType::MOD: return "MOD";
    case OpType::AND: return "AND";
    case OpType::OR: return "OR";
    case OpType::XOR: return "XOR";
    case OpType::LSHIFT: return "LSHIFT";
    case OpType::RSHIFT: return "RSHIFT";
    case OpType::ARSHIFT: return "ARSHIFT";
    case OpType::EQ: return "EQ";
    case OpType::NEQ: return "NEQ";
    case OpType::LT: return "LT";
    case OpType::ULT: return "ULT";
    case OpType::GT: return "GT";
    case OpType::LEQ: return "LEQ";
    case OpType::GEQ: return "GEQ";
    default: std::unreachable();
  }
}
// clang-format on

// A binary operation: applies an operator to two expression operands.
class BinOp : public Expr {
private:
  OpType op_type_;
  std::unique_ptr<Expr> left_;
  std::unique_ptr<Expr> right_;

public:
  BinOp(OpType op_type, std::unique_ptr<Expr> left, std::unique_ptr<Expr> right)
      : op_type_(op_type), left_(std::move(left)), right_(std::move(right)) {};
  OpType op_type() { return op_type_; }
  Expr &left() { return *left_; }
  Expr &right() { return *right_; }

  std::unique_ptr<Expr> &left_ptr() { return left_; }
  std::unique_ptr<Expr> &right_ptr() { return right_; }

  void set_left(std::unique_ptr<Expr> l) { left_ = std::move(l); }
  void set_right(std::unique_ptr<Expr> r) { right_ = std::move(r); }
  void swap_left_right() {
    auto tmp = std::move(left_);
    left_ = std::move(right_);
    right_ = std::move(tmp);
  }

  bool is_binop() const override { return true; }
  BinOp *get_binop() override { return this; }

  std::string to_string(size_t depth) override;
  static std::unique_ptr<BinOp> make(OpType op_type, decltype(left_) left,
                                     decltype(right_) right) {
    return std::make_unique<BinOp>(op_type, std::move(left), std::move(right));
  }
  WITH_ACCEPT_IR()
};

// An expression sequence: executes a statement for its side effects, then
// evaluates the expression to produce a value. Eliminated during
// lowering/canonicalization.
class ESeq : public Expr {
private:
  std::unique_ptr<Stmt> stmt_;
  std::unique_ptr<Expr> expr_;

public:
  ESeq(std::unique_ptr<Stmt> stmt, std::unique_ptr<Expr> expr)
      : stmt_(std::move(stmt)), expr_(std::move(expr)) {}
  Stmt &stmt() { return *stmt_; }
  Expr &expr() { return *expr_; }
  bool is_eseq() const override { return true; }
  ESeq *get_eseq() override { return this; }
  std::string to_string(size_t depth = 0) override;
  WITH_ACCEPT_IR()
};

/** An intermediate representation for a function call CALL(e_target, e_1, ...,
 * e_n) */
class ECall : public Expr {
private:
  std::unique_ptr<Expr> target_;
  std::vector<std::unique_ptr<Expr>> args_;
  uint64_t n_rets_;

public:
  ECall(std::unique_ptr<Expr> target, std::vector<std::unique_ptr<Expr>> args,
        uint64_t rets)
      : target_(std::move(target)), args_(std::move(args)), n_rets_(rets) {};
  Expr &target() { return *target_; }
  std::unique_ptr<Expr> &target_ptr() { return target_; }
  std::vector<std::unique_ptr<Expr>> &args() { return args_; }
  uint64_t nrets() { return n_rets_; }

  void set_target(std::unique_ptr<Expr> e) { target_ = std::move(e); }
  void set_arg(size_t i, std::unique_ptr<Expr> e) {
    args_.at(i) = std::move(e);
  }
  std::string to_string(size_t depth = 0) override;
  WITH_ACCEPT_IR()
};

class ExpStmt : public Stmt {
private:
  std::unique_ptr<Expr> expr_;

public:
  ExpStmt(std::unique_ptr<Expr> expr) : expr_(std::move(expr)) {}
  Expr &expr() { return *expr_; }
  std::string to_string(size_t depth = 0) override;
  WITH_ACCEPT_IR()
};

// Statements

// Moves (assigns) the value of the source expression into the destination.
// The destination is typically a Temp or Mem node.
class Move : public Stmt {
private:
  std::unique_ptr<Expr> dest_;
  std::unique_ptr<Expr> source_;

public:
  Move(std::unique_ptr<Expr> dest, std::unique_ptr<Expr> source)
      : dest_(std::move(dest)), source_(std::move(source)) {}
  Expr &dest() { return *dest_; }
  Expr &source() { return *source_; }

  std::unique_ptr<Expr> &dest_ptr() { return dest_; }
  std::unique_ptr<Expr> &source_ptr() { return source_; }

  // bool is_move() const override { return true; }
  // Move* get_move() override { return this; }
  void change_source(std::unique_ptr<Expr> src) { source_ = std::move(src); }

  std::string to_string(size_t depth = 0) override;
  static std::unique_ptr<Move> make(decltype(dest_) dest,
                                    decltype(source_) source) {
    return std::make_unique<Move>(std::move(dest), std::move(source));
  }
  WITH_ACCEPT_IR()
};

// A label marker in the code: defines a named target for jumps.
class Label : public Stmt {
private:
  temp::Label lbl_;

public:
  Label(temp::Label l) : lbl_(l) {};
  Label(std::string name) : lbl_(temp::Label::make(name)) {};
  std::string name() { return lbl_.name; }
  temp::Label inner() { return lbl_; }
  bool is_label() const { return true; }
  Label *get_label() { return this; }
  std::string to_string(size_t depth = 0) override;
  static std::unique_ptr<Label> make(std::string name) {
    return std::make_unique<Label>(name);
  }
  WITH_ACCEPT_IR()
};

// A conditional jump: evaluates the test expression and jumps to label_t if
// true, or label_f (if present) if false. Falls through if label_f is absent.
class CJump : public Stmt {
private:
  std::unique_ptr<Expr> test_;
  temp::Label label_t_;
  std::optional<temp::Label> label_f_;

public:
  CJump(std::unique_ptr<Expr> test, temp::Label label_t,
        std::optional<temp::Label> label_f)
      : test_(std::move(test)), label_t_(label_t), label_f_(label_f) {};
  Expr &test() {
    return *test_;
  } // ts stores conditional expression to determine which branch to jump to
  std::unique_ptr<Expr> &test_ptr() {
    return test_;
  } // okay so we need reference to this information
  temp::Label label_t() { return label_t_; }
  std::optional<temp::Label> &label_f() { return label_f_; }
  void change_test(std::unique_ptr<Expr> e) { test_ = std::move(e); }
  void change_label_t(temp::Label new_label) { label_t_ = new_label; }
  void change_label_f(temp::Label new_label) { label_f_.emplace(new_label); }

  bool is_terminator() const override { return true; }
  // CJump* get_cjump() override { return this; }
  std::string to_string(size_t depth = 0) override;
  static std::unique_ptr<CJump> make(decltype(test_) test, temp::Label label_t,
                                     decltype(label_f_) label_f) {
    return std::make_unique<CJump>(std::move(test), label_t,
                                   std::move(label_f));
  }
  WITH_ACCEPT_IR()
};

// An unconditional jump to the label given by the destination expression.
class Jump : public Stmt {
private:
  std::unique_ptr<Expr> label_dest_;

public:
  Jump(std::unique_ptr<Expr> label_dest) : label_dest_(std::move(label_dest)) {}
  Expr &label_dest() { return *label_dest_; }
  std::unique_ptr<Expr> &label_dest_ptr() { return label_dest_; }
  void set_dest(std::unique_ptr<Expr> dest) { label_dest_ = std::move(dest); }
  bool is_terminator() const override { return true; }
  // Jump* get_jump() override { return this; }
  std::string to_string(size_t depth = 0) override;
  static std::unique_ptr<Jump> make(decltype(label_dest_) label_dest) {
    return std::make_unique<Jump>(std::move(label_dest));
  }
  WITH_ACCEPT_IR()
};
// A return statement: exits the current function.
class Return : public Stmt {
public:
  Return() {};
  std::string to_string(size_t depth = 0) override;
  WITH_ACCEPT_IR()
};

class Return2 : public Stmt {
private:
  std::vector<std::unique_ptr<Expr>> exprs_;

public:
  Return2() {};
  Return2(std::vector<std::unique_ptr<Expr>> exprs)
      : exprs_(std::move(exprs)) {};
  std::string to_string(size_t depth = 0) override;
  std::vector<std::unique_ptr<Expr>> &exprs() { return exprs_; };
  bool is_terminator() const override { return true; };
  // Return2* get_return() override { return this; }
  void set_value(size_t i, std::unique_ptr<Expr> e) {
    exprs_.at(i) = std::move(e);
  }
  WITH_ACCEPT_IR()
};

// A sequence of statements executed in order.
class SSeq : public Stmt {
private:
  std::vector<std::unique_ptr<Stmt>> stmts_;

public:
  SSeq(std::vector<std::unique_ptr<Stmt>> stmts) : stmts_(std::move(stmts)) {};
  SSeq(std::list<std::unique_ptr<Stmt>> stmts)
      : stmts_(std::make_move_iterator(stmts.begin()),
               std::make_move_iterator(stmts.end())) {};
  std::vector<std::unique_ptr<Stmt>> &stmts() { return stmts_; }
  std::string to_string(size_t depth = 0) override;
  WITH_ACCEPT_IR()
};

/*
A function call as a statement (called for side effects). Tracks the number
of return values (n_rets) for multi-return functions.
*/
class SCall : public Stmt {
private:
  std::unique_ptr<Expr> target_;
  std::vector<std::unique_ptr<Expr>> args_;
  uint64_t n_rets_;

public:
  SCall(uint64_t n_rets, std::unique_ptr<Expr> target, decltype(args_) args)
      : target_(std::move(target)), args_(std::move(args)), n_rets_(n_rets) {}
  Expr &target() { return *target_; }
  std::unique_ptr<Expr> &target_ptr() { return target_; }
  decltype(args_) &args() { return args_; }
  uint64_t n_rets() { return n_rets_; }

  void set_arg(size_t i, std::unique_ptr<Expr> arg) {
    args_.at(i) = std::move(arg);
  }
  std::string to_string(size_t depth = 0) override;
  static std::unique_ptr<SCall> make(uint64_t n_rets, decltype(target_) target,
                                     decltype(args_) args) {
    return std::make_unique<SCall>(n_rets, std::move(target), std::move(args));
  }
  WITH_ACCEPT_IR()
};

class Phi : public Stmt {
public:
  temp::Temp dest_;
  std::vector<std::unique_ptr<Expr>> vars_;
  Phi(temp::Temp d, std::vector<std::unique_ptr<Expr>> v)
      : dest_(d), vars_(std::move(v)) {}
  bool is_phi() const { return true; }
  Phi *get_phi() { return this; }
  void set_oper(size_t idx, std::unique_ptr<Expr> val) {
    vars_.at(idx) = std::move(val);
  }
  void drop(size_t idx) {
    if (idx > 0 && idx < vars_.size()) {
      vars_.erase(vars_.begin() + idx);
    }
  }
  std::string to_string(size_t depth = 0) override;
  WITH_ACCEPT_IR();
};

// Top Level Nodes

// A function declaration: contains the function name and its body (a statement
// tree).
class FuncDecl : public Node {
private:
  std::string name_;
  size_t num_args_;
  std::unique_ptr<Stmt> body_;

public:
  FuncDecl(std::string name, size_t num_args, std::unique_ptr<Stmt> body)
      : name_(name), body_(std::move(body)) {}
  std::string name() { return name_; }
  Stmt &body() { return *body_; }
  std::unique_ptr<Stmt> &body_ptr() { return body_; }
  size_t num_args() { return num_args_; }
  std::string to_string(size_t depth = 0) override;
  WITH_ACCEPT_IR()
};

// A static data segment: holds a named sequence of integer values (e.g., string
// literals or global variable initializers) to be placed in the data section.
class Data : public Node {
private:
  std::string name_;
  std::vector<uint64_t> data_;

public:
  Data(std::string name, std::vector<uint64_t> data)
      : name_(name), data_(std::move(data)) {}

  std::string name() { return name_; }
  std::vector<uint64_t> &data() { return data_; }
  std::string to_string(size_t depth = 0) override;
  WITH_ACCEPT_IR()
};

// A compilation unit: the top-level IR node representing an entire source file.
// Contains function declarations, string/data constants, and global data
// segments.
class CompUnit : public Node {
private:
  std::string name_;
  // [raw function name -> FuncDecl object]
  std::unordered_map<std::string, std::unique_ptr<FuncDecl>> functions_;
  // [raw string value (string constant) | transformed global name (global
  // var) -> Data object]
  std::unordered_map<std::string, Data> constants_;
  std::unordered_map<std::string, Data> data_;

public:
  CompUnit(std::string name, decltype(functions_) functions,
           decltype(data_) data)
      : name_(name), functions_(std::move(functions)), data_(std::move(data)) {}
  CompUnit(std::string name)
      : name_(name),
        functions_(
            std::unordered_map<std::string, std::unique_ptr<FuncDecl>>()),
        constants_(std::unordered_map<std::string, Data>()),
        data_(std::unordered_map<std::string, Data>()) {};
  std::string name() { return name_; }
  decltype(functions_) &functions() { return functions_; }
  decltype(data_) &data() { return data_; }
  decltype(constants_) &constants() { return constants_; }
  std::string to_string(size_t depth = 0) override;
  WITH_ACCEPT_IR()
};

} // namespace eta::ir

#endif
