#ifndef __TRANSLATOR_HPP__
#define __TRANSLATOR_HPP__

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "backend-utils/fresh_gen.hpp"
#include "context.hpp"
#include "ir.hpp"
#include <format>

namespace eta::ir {

/**
 * A class that mangles names and caches global names (glob var, functions).
 */
class Mangler {
  std::unordered_map<std::string, std::string> mangled_names_;

public:
  Mangler() {}

  /* Mangles name of global variable (e.g., a_b  -->  _Va__b) and returns it*/
  std::string mangle_glob_var(std::string name) {
    std::ostringstream s;
    s << "_V";
    for (const auto &c : name) {
      if (c == '_') {
        s << "__";
      } else {
        s << c;
      }
    }
    std::string r = s.str();
    mangled_names_[name] = r;
    return r;
  }

  /* Mangles id and returns it*/
  std::string mangle_idname(std::string name) {
    return std::format("_{}", name);
  }

  /* Mangles function name and returns it. */
  std::string mangle_function(std::string original, Context &ctx) {
    if (mangled_names_.contains(original)) {
      return mangled_names_[original];
    } else {
      auto *ptr = ctx.lookup(original);
      if (!ptr)
        throw std::runtime_error("Context does not have type info for: "
                                 + original);
      const Function &type_info = *static_cast<Function *>(ptr);
      std::string mname = mangle_fname(original, type_info);
      mangled_names_[original] = mname;
      return mname;
    }
  }

  std::string mangle_arg(int n) { return std::format("_ARG{}", n); }

private:
  std::string encode_id(const std::string &name) {
    std::ostringstream out;
    for (char c : name) {
      if (c == '_') {
        out << "__";
      } else if (c == '\'') {
        out << "$1";
      } else {
        out << c;
      }
    }
    return out.str();
  }

  void encode_type(const IType &type, std::ostringstream &out) {
    if (dynamic_cast<const Int *>(&type)) {
      out << "i";
    } else if (dynamic_cast<const Bool *>(&type)) {
      out << "b";
    } else if (const auto *arr = dynamic_cast<const Array *>(&type)) {
      out << "a";
      encode_type(*arr->element_type(), out);
    } else if (const auto *t = dynamic_cast<const Tuple *>(&type)) {
      out << "t";
      out << t->element_types()->size();
      for (const auto &ele_t : *t->element_types()) {
        encode_type(*ele_t.get(), out);
      }
    }
  }

  std::string mangle_fname(const std::string &name, const Function &sig) {
    std::ostringstream out;
    out << "_I" << encode_id(name) << "_";

    const auto &rets = *sig.return_type();
    if (const auto *t = dynamic_cast<const Tuple *>(&rets)) { // returns
      if (t->element_types()->empty()) {
        out << "p";
      } else {
        encode_type(rets, out);
      }
    } else {
      encode_type(rets, out);
    }

    for (const auto &param : *sig.param_types()) { // params
      encode_type(*param, out);
    }

    return out.str();
  }
};

class IRTranslator : public ast::Visitor {
private:
  std::unique_ptr<Node> result_; // for simulating returns.
  std::unique_ptr<CompUnit> root_;
  std::unordered_map<std::string, std::string> temp_map_;
  std::unordered_map<std::string, std::string> globals_;
  Context *ctx_;
  Mangler mangler_;
  uint64_t string_const_idx = 0;

public:
  IRTranslator(Context *context);

  std::unique_ptr<CompUnit> translate(eta::ast::Program &prog);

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

private:
  std::unique_ptr<Stmt> C_trans(ast::Expr &e, std::string t, std::string f);
  std::unique_ptr<Stmt> array_alloc(std::string outer_length,
                                    std::string outer_ptr,
                                    const std::vector<std::string>& dim_temps,
                                    size_t dim_idx);
  inline std::unique_ptr<eta::ir::Expr> trans_expr(ast::Node &node) {
    // the param has to be ast expr, but our ast is weird, so sometimes it's
    // node but take
    node.accept(*this);
    if (!(*result_).is<eta::ir::Expr>()) {
      throw std::runtime_error((*result_).to_string()
                               + " is not an expression.");
    }
    return Node::take_as<eta::ir::Expr>(result_);
  }

  inline std::unique_ptr<eta::ir::Stmt> trans_stmt(ast::Node &node) {
    node.accept(*this);
    if (!(*result_).is<eta::ir::Stmt>()) {
      throw std::runtime_error((*result_).to_string() + " is not a statement.");
    }
    return Node::take_as<eta::ir::Stmt>(result_);
  }
};

} // namespace eta::ir
#endif