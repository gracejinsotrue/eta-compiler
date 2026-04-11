#ifndef __IR_BUILDER_HPP__
#define __IR_BUILDER_HPP__

#include "ir.hpp" // Replace with your actual IR header file
#include "backend-utils/fresh_gen.hpp"
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace eta::ir::node_factory {

// ==========================================
// EXPRESSIONS (Return std::unique_ptr<Expr>)
// ==========================================

// Note the underscore to avoid the C++ 'const' keyword!
inline std::unique_ptr<Expr> const_(uint64_t value) {
  return std::make_unique<eta::ir::Const>(value);
}

inline std::unique_ptr<Expr> temp_(temp::Temp tmp) {
  return std::make_unique<eta::ir::Temp>(tmp);
}

inline std::unique_ptr<Expr> name(const std::string &n) {
  return std::make_unique<eta::ir::Name>(n);
}

inline std::unique_ptr<Expr> mem(std::unique_ptr<Expr> expr) {
  return std::make_unique<eta::ir::Mem>(std::move(expr));
}

inline std::unique_ptr<Expr> binop(OpType op, std::unique_ptr<Expr> left,
                                   std::unique_ptr<Expr> right) {
  return std::make_unique<eta::ir::BinOp>(op, std::move(left),
                                          std::move(right));
}

// Standard Math/Logic shortcuts
inline std::unique_ptr<Expr> add(std::unique_ptr<Expr> l,
                                 std::unique_ptr<Expr> r) {
  return binop(OpType::ADD, std::move(l), std::move(r));
}
inline std::unique_ptr<Expr> mul(std::unique_ptr<Expr> l,
                                 std::unique_ptr<Expr> r) {
  return binop(OpType::MUL, std::move(l), std::move(r));
}
inline std::unique_ptr<Expr> sub(std::unique_ptr<Expr> l,
                                 std::unique_ptr<Expr> r) {
  return binop(OpType::SUB, std::move(l), std::move(r));
}

inline std::unique_ptr<Expr> ecall(std::unique_ptr<Expr> target,
                                   std::vector<std::unique_ptr<Expr>> args,
                                   uint64_t rets) {
  return std::make_unique<eta::ir::ECall>(std::move(target), std::move(args),
                                          rets);
}

inline std::unique_ptr<Expr> eseq(std::unique_ptr<Stmt> stmt,
                                  std::unique_ptr<Expr> expr) {
  return std::make_unique<eta::ir::ESeq>(std::move(stmt), std::move(expr));
}

// ==========================================
// STATEMENTS (Return std::unique_ptr<Stmt>)
// ==========================================

inline std::unique_ptr<Stmt> mov(std::unique_ptr<Expr> dest,
                                 std::unique_ptr<Expr> src) {
  return std::make_unique<eta::ir::Move>(std::move(dest), std::move(src));
}

inline std::unique_ptr<Stmt> jump(std::unique_ptr<Expr> target) {
  return std::make_unique<eta::ir::Jump>(std::move(target));
}

inline std::unique_ptr<Stmt>
cjump(std::unique_ptr<Expr> cond, temp::Label true_label,
      std::optional<temp::Label> false_label = std::nullopt) {
  return std::make_unique<eta::ir::CJump>(std::move(cond), true_label,
                                          false_label);
}

inline std::unique_ptr<Stmt> label(const std::string &n) {
  return std::make_unique<eta::ir::Label>(n);
}

inline std::unique_ptr<Stmt> label(temp::Label l) {
  return std::make_unique<eta::ir::Label>(l);
}

inline std::unique_ptr<Stmt> scall(uint64_t n, std::unique_ptr<Expr> target,
                                   std::vector<std::unique_ptr<Expr>> args) {
  return std::make_unique<eta::ir::SCall>(n, std::move(target),
                                          std::move(args));
}

inline std::unique_ptr<Stmt> expstmt(std::unique_ptr<Expr> expr) {
  return std::make_unique<eta::ir::ExpStmt>(std::move(expr));
}

// Note the underscore to avoid the C++ 'return' keyword!
inline std::unique_ptr<Stmt>
return_(std::vector<std::unique_ptr<Expr>> returns) {
  // Depending on your IR, this might be Return or Return2
  return std::make_unique<eta::ir::Return2>(std::move(returns));
}

// Helper to construct an SSeq from an existing vector (for loops, arrays,
// blocks)
inline std::unique_ptr<Stmt> seq(std::vector<std::unique_ptr<Stmt>> stmts) {
  if (stmts.size() == 1) {
    return std::move(stmts.front()); // Optional optimization: avoid wrapping
                                     // single statements
  }
  return std::make_unique<eta::ir::SSeq>(std::move(stmts));
}

// Variadic template for static, known sequences (assignments, bounds checks,
// etc.)
template <typename... Stmts>
inline std::unique_ptr<Stmt> seq(Stmts &&...stmts) {
  std::vector<std::unique_ptr<Stmt>> vec;
  // C++17 fold expression to push all arguments into the vector
  (vec.push_back(std::forward<Stmts>(stmts)), ...);

  return std::make_unique<eta::ir::SSeq>(std::move(vec));
}

} // namespace eta::ir::node_factory

#endif // __IR_BUILDER_HPP__