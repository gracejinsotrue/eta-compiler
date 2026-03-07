#include "translator.hpp"
#include "ast/ast.hpp"
#include "ir.hpp"
#include "type.hpp"
#include <cstdint>
#include <format>
#include <iostream>
#include <memory>
#include <sstream>
#include <utility>

namespace eta::ir {

// Mangle an identifier name by prepending an underscore, so as to never
// conflict with reserved variable names
std::string mangle_idname(std::string name) { return std::format("_{}", name); }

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
[[nodiscard]] std::string mangle_fname(ast::Id &id, Function *ft) {
  std::ostringstream name;
  name << "_I";
  for (const auto &c : id.name()) {
    if (c == '_') {
      name << "__";
    } else {
      name << c;
    }
  }
  name << "_";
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

IRTranslator::IRTranslator(ast::Program *node, Context *context,
                           uint16_t unit_id)
    : root(std::make_unique<CompUnit>(location_t::get_filename_by_id(unit_id))),
      program(node), context(context) {}

std::unique_ptr<Temp> IRTranslator::make_tempvar(std::optional<size_t> at_idx) {
  return std::make_unique<Temp>(std::format(
      "t{}",
      at_idx.transform([](size_t i) { return i; }).value_or(tempvar_idx++)));
}

std::unique_ptr<CompUnit> IRTranslator::translate() {
  program->accept(*this);
  return std::move(root);
}

void IRTranslator::visit(ast::Num &node) {
  result = std::make_unique<Const>(node.value());
};

void IRTranslator::visit(ast::Bool &node) {
  result = std::make_unique<Const>(node.value() ? 1 : 0);
};

void IRTranslator::visit(ast::Char &node) {
  result = std::make_unique<Const>(node.value());
};

void IRTranslator::visit(ast::Str &node) {
  std::vector<uint64_t> data = {node.value().size()};
  for (const uint64_t c : node.value()) {
    data.push_back(c);
  }
  std::string data_name = std::format("string_const{}", string_const_idx);
  root->constants().emplace(data_name, Data(data_name, data));
  string_const_idx += 1;

  std::vector<std::unique_ptr<Stmt>> ref_seq;
  size_t raw_tidx = tempvar_idx;
  ref_seq.emplace_back(std::make_unique<Move>(
      make_tempvar(), std::make_unique<Name>(data_name)));
  ref_seq.emplace_back(std::make_unique<Move>(
      make_tempvar(),
      std::make_unique<BinOp>(OpType::ADD, make_tempvar(raw_tidx),
                              std::make_unique<Const>(8))));
  result = std::make_unique<SSeq>(std::move(ref_seq));
};

void IRTranslator::visit(ast::Id &node) {
  if (glob_names.contains(node.name())) {
    result = std::make_unique<Mem>(
        std::make_unique<Name>(mangle_idname(node.name())));
  } else {
    result = std::make_unique<Temp>(mangle_idname(node.name()));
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

void IRTranslator::visit_call(ast::FunctionCall &node) {
  std::vector<std::unique_ptr<Stmt>> call_body;
  std::vector<std::unique_ptr<Expr>> args;
  for (auto &a : node.args()) {
    a->accept(*this);
    auto *fnode = dynamic_cast<ast::FunctionCall *>(a.get());
    if (dynamic_cast<ast::Str *>(a.get())) {
      call_body.emplace_back(Node::take_as<SSeq>(result));
      args.emplace_back(make_tempvar(tempvar_idx - 1));
    } else if (fnode) {
      call_body.emplace_back(Node::take_as<SSeq>(result));
      args.emplace_back(make_tempvar(tempvar_idx - 1));
    } else {
      args.emplace_back(Node::take_as<Expr>(result));
    }
  }

  Function *ft = static_cast<Function *>(context->lookup(node.id().name()));
  size_t num_retvals = ft->num_returns();
  call_body.emplace_back(std::make_unique<SCall>(
      num_retvals,
      std::make_unique<Name>(mangle_fname(
          node.id(),
          static_cast<Function *>(context->lookup(node.id().name())))),
      std::move(args)));
  for (size_t i = 0; i < num_retvals; i++) {
    call_body.emplace_back(std::make_unique<Move>(
        make_tempvar(), std::make_unique<Temp>(std::format("_RV{}", i + 1))));
  }
  result = std::make_unique<SSeq>(std::move(call_body));
}

void IRTranslator::visit(ast::FunctionCall &node) {
  // function calls actually have the exact same behavior as a call stmt, except
  // they actually set their retval count
  visit_call(node);
};

void IRTranslator::visit(ast::Array &node) {
  // build Call[_eta_alloc, node.size() + 1] (+1 to account for the array
  // length)

  // assign block at returned pointer to array size

  // assign the rest of the array after that
  // be careful here to handle nested arrays properly (i.e. check the
  // annotation nodes for a size initialiser)

  // return a reference to the location of the returned address + 8
  // std::vector<std::unique_ptr<Expr>> data = {node.elements().size()};
  // for (auto &e : node.elements()) {
  //   e->accept(*this);
  //   data.emplace_back(Node::take_as<Expr>(result));
  // }
  // std::string data_name = std::format("string_const{}", string_const_idx);
  // root->constants().emplace(data_name, Data(data_name, data));
  // string_const_idx += 1;

  // std::vector<std::unique_ptr<Stmt>> ref_seq;
  // size_t raw_tidx = tempvar_idx;
  // ref_seq.emplace_back(std::make_unique<Move>(
  //     make_tempvar(), std::make_unique<Name>(data_name)));
  // ref_seq.emplace_back(std::make_unique<Move>(
  //     make_tempvar(),
  //     std::make_unique<BinOp>(OpType::ADD, make_tempvar(raw_tidx),
  //                             std::make_unique<Const>(8))));
  // result = std::make_unique<SSeq>(std::move(ref_seq));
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

void IRTranslator::visit(ast::IdLval &node) {
  node.id().accept(*this);
  // no assignment to result here bc its already what it needs to be
};

void IRTranslator::visit(ast::SubscriptLval &node) {};

void IRTranslator::visit(ast::Return &node) {
  std::vector<std::unique_ptr<Stmt>> ret_seq;
  for (size_t i = 0; i < node.values().size(); i++) {
    auto &ret = node.values()[i];
    ret->accept(*this);
    ret_seq.push_back(std::make_unique<Move>(
        std::make_unique<Temp>(std::format("_RV{}", i + 1)),
        Node::take_as<Expr>(result)));
  }
  ret_seq.emplace_back(std::make_unique<Return>());
  result = std::make_unique<SSeq>(std::move(ret_seq));
};

void IRTranslator::visit(ast::Assignment &node) {
  std::vector<std::unique_ptr<Stmt>> assignments;

  if (node.has_init_vals()) {
    for (size_t i = 0; i < node.init_vals().size(); i++) {
      auto v = node.init_vals()[i].get();
      v->accept(*this);

      auto *fnode = dynamic_cast<ast::FunctionCall *>(v);
      if (fnode) {
        Function *ft =
            static_cast<Function *>(context->lookup(fnode->id().name()));
        assignments.emplace_back(Node::take_as<Stmt>(result));
        for (size_t j = 0; j < ft->num_returns(); j++) {
          node.lhs()[j]->accept(*this);
          assignments.emplace_back(std::make_unique<Move>(
              Node::take_as<Expr>(result),
              make_tempvar(tempvar_idx - ft->num_returns())));
        }
        break; // if we're destructuring a function call, it must be the only
               // rvalue
      }
      auto rval = Node::take_as<Expr>(result);
      node.lhs()[i]->accept(*this);
      auto dest = Node::take_as<Expr>(result);
      assignments.emplace_back(
          std::make_unique<Move>(std::move(dest), std::move(rval)));
    }
  }
  result = std::make_unique<SSeq>(std::move(assignments));
};

void IRTranslator::visit(ast::CallStmt &node) { visit_call(node.call()); };

void IRTranslator::visit(ast::GlobalDecl &node) {
  std::string data_name = mangle_idname(node.id().name());
  glob_names.insert(node.id().name());
  if (node.has_init_val()) {
    node.init_val().accept(*this);
    root->data().emplace(
        data_name, Data(data_name, {Node::take_as<Const>(result)->value()}));
  }
};

void IRTranslator::visit(ast::Use &node) {};

void IRTranslator::visit(ast::Decl &node) {
  node.id().accept(*this);
  // no need to update result bc its updated in id visitor
};

void IRTranslator::visit(ast::FunctionDef &node) {
  Function *ft = static_cast<Function *>(context->lookup(node.id().name()));
  std::string fname = mangle_fname(node.id(), ft);
  node.body().accept(*this); // always a Block
  std::vector<std::unique_ptr<Stmt>> body;

  // generate preamble for arguments
  for (size_t i = 0; i < node.params().size(); i++) {
    body.emplace_back(std::make_unique<Move>(
        std::make_unique<Temp>(mangle_idname(node.params()[i]->id().name())),
        std::make_unique<Temp>(std::format("_ARG{}", i + 1))));
  }

  // add actual body
  body.emplace_back(Node::take_as<SSeq>(result));

  // insert an implicit Return if there's not already one there
  if (!dynamic_cast<ast::Return *>(node.body().body().back().get())) {
    body.emplace_back(std::make_unique<Return>());
  }

  result = std::make_unique<FuncDecl>(fname,
                                      std::make_unique<SSeq>(std::move(body)));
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
