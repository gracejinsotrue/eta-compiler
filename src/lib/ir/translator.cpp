#include "translator.hpp"
#include "ast/ast.hpp"
#include "ir.hpp"
#include "type.hpp"
#include <format>
#include <iostream>
#include <memory>
#include <sstream>
#include <utility>

namespace eta::ir {

IRTranslator::IRTranslator(ast::Program *node)
    : root(std::make_unique<CompUnit>("test")), program(node) {}

std::unique_ptr<CompUnit> IRTranslator::translate() {
  program->accept(*this);
  std::cout << std::string(*root) << std::endl;
  return std::move(root);
}

void IRTranslator::visit(ast::Num &node) {
  result = std::make_unique<Const>(node.value());
};

void IRTranslator::visit(ast::Bool &node) {
  result = std::make_unique<Const>(node.value() ? 1 : 0);
};

void IRTranslator::visit(ast::Char &node) {
  auto c = std::make_unique<Const>(node.value());
  std::cout << std::string(*c) << std::endl;
  // std::vector<uint64_t> data = {node.value().size()};
  // for (const uint64_t c : node.value()) {
  //   data.push_back(c);
  // }
  // std::string data_name = std::format("char_const{}", char_const_idx);
  // root->data().emplace(node.value(), Data(data_name, data));
  // char_const_idx += 1;
  // TODO: the nodes?? arent storing??? the real value???? that makes like no
  // sense
  // result = std::make_unique<Const>(node.value());
};

void IRTranslator::visit(ast::Str &node) {
  std::vector<uint64_t> data = {node.value().size()};
  for (const uint64_t c : node.value()) {
    data.push_back(c);
  }
  std::string data_name = std::format("string_const{}", string_const_idx);
  root->constants().emplace(node.value(), Data(data_name, data));
  string_const_idx += 1;
};

void IRTranslator::visit(ast::Id &node) {
  if (glob_names.contains(node.name())) {
    result = std::make_unique<Mem>(
        std::make_unique<Name>(std::format("_{}", node.name())));
  } else {
    result = std::make_unique<Temp>(node.name());
  }
};

void IRTranslator::visit(ast::BinaryExpr &node) {};

void IRTranslator::visit(ast::UnaryExpr &node) {
  switch (node.op()) {
  case ast::UnOp::UMINUS: {
    node.operand().accept(*this);
    result = std::make_unique<BinOp>(OpType::SUB, std::make_unique<Const>(0),
                                     Node::take_as<Expr>(result));
  }
  default:
    // TODO: add the other cases
    std::unreachable();
  }
};

void IRTranslator::visit(ast::FunctionCall &node) {};

void IRTranslator::visit(ast::Array &node) {
  // build Call[_eta_alloc, node.size() + 1] (+1 to account for the array
  // length)

  // assign block at returned pointer to array size

  // assign the rest of the array after that
  // be careful here to handle nested arrays properly (i.e. check the
  // annotation nodes for a size initialiser)

  // return a reference to the location of the returned address + 8
};

void IRTranslator::visit(ast::Block &node) {
  std::vector<std::unique_ptr<Stmt>> stmts;
  for (auto &stmt : node.body()) {
    stmt->accept(*this);
    // it *should be* a reasonable assumption that all StmtNodes in a
    // BlockNode translate to an IR Stmt, so this cast *should be* safe
    stmts.push_back(Node::take_as<Stmt>(result));
  }
  result = std::make_unique<SSeq>(std::move(stmts));
};

void IRTranslator::visit(ast::If &node) {};

void IRTranslator::visit(ast::While &node) {};

void IRTranslator::visit(ast::SubscriptExpr &node) {};

void IRTranslator::visit(ast::IntAnnotation &node) { std::unreachable(); };
void IRTranslator::visit(ast::BoolAnnotation &node) { std::unreachable(); };
void IRTranslator::visit(ast::ArrayAnnotation &node) { std::unreachable(); };

void IRTranslator::visit(ast::IdLval &node) {};

void IRTranslator::visit(ast::SubscriptLval &node) {};

void IRTranslator::visit(ast::Return &node) {
  std::vector<std::unique_ptr<Expr>> ret_exprs;
  for (auto &ret : node.values()) {
    ret->accept(*this);
    ret_exprs.push_back(Node::take_as<Expr>(result));
  }
  result = std::make_unique<Return>(std::move(ret_exprs));
};

void IRTranslator::visit(ast::Assignment &node) {
  if (node.has_init_vals()) {
    for (auto &v : node.init_vals()) {
      v->accept(*this);
    }
  }
};

void IRTranslator::visit(ast::CallStmt &node) {};

void IRTranslator::visit(ast::GlobalDecl &node) {
  std::string data_name = std::format("_{}", node.id().name());
  glob_names.insert(data_name);
  if (node.has_init_val()) {
    node.init_val().accept(*this);
    root->data().emplace(
        data_name, Data(data_name, {Node::take_as<Const>(result)->value()}));
  }
};

void IRTranslator::visit(ast::Use &node) {};

void IRTranslator::visit(ast::Decl &node) {};

// Encode a single type according to the Eta ABI spec
[[nodiscard]] std::string encode_type(const IType *type) {
  std::ostringstream t_str;
  if (dynamic_cast<const Int *>(type)) {
    t_str << "i";
  } else if (dynamic_cast<const Bool *>(type)) {
    t_str << "b";
  } else if (const Array *a = dynamic_cast<const Array *>(type)) {
    t_str << "a";
    t_str << encode_type(a->element_type());
  } else if (const Tuple *t = dynamic_cast<const Tuple *>(type)) {
    t_str << "t";
    t_str << t->element_types()->size();
    for (auto &ele_t : *t->element_types()) {
      t_str << encode_type(ele_t.get());
    }
  }
  return t_str.str();
}

// Mangle a function's name according to the Eta ABI spec
[[nodiscard]] std::string mangle_fname(ast::FunctionDef &node) {
  std::ostringstream name;
  name << "_I";
  for (const auto &c : node.id().name()) {
    if (c == '_') {
      name << "__";
    } else {
      name << c;
    }
  }
  name << "_";
  Function *ft = dynamic_cast<Function *>(node.type.get());
  // we assume that the IR translator will only ever run after the typechecker
  // has already been run
  [[assume(ft != nullptr)]];
  if (ft->return_type()->equals(*Tuple::make({}))) {
    name << "p";
  } else {
    name << encode_type(ft->return_type());
  }
  for (auto &param : *ft->param_types()) {
    name << encode_type(param.get());
  }
  return name.str();
}

void IRTranslator::visit(ast::FunctionDef &node) {
  std::string fname = mangle_fname(node);
  node.body().accept(*this); // always a Block
  result = std::make_unique<FuncDecl>(fname, Node::take_as<SSeq>(result));
};

void IRTranslator::visit(ast::MethodDecl &node) { std::unreachable(); };
void IRTranslator::visit(ast::Interface &node) { std::unreachable(); };

void IRTranslator::visit(ast::Program &node) {
  for (auto &decl : node.decls()) {
    decl->accept(*this);
    if (auto *fn = dynamic_cast<ast::FunctionDef *>(decl.get())) {
      root->functions().emplace(fn->id().name(),
                                Node::take_as<FuncDecl>(result));
    }
  }
};

} // namespace eta::ir
