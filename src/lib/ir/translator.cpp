#include "translator.hpp"
#include "ast/ast.hpp"
#include "ir.hpp"
#include "type.hpp"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <format>
#include <iostream>
#include <iterator>
#include <memory>
#include <ranges>
#include <sstream>
#include <string_view>
#include <utility>

namespace eta::ir {

// Encode identifier characters according to the Eta ABI:
// '_' -> "__" and '\'' -> "$1".
std::string encode_abi_identifier(std::string_view name) {
  std::string encoded;
  for (char c : name) {
    if (c == '_') {
      encoded += "__";
    } else if (c == '\'') {
      encoded += "$1";
    } else {
      encoded.push_back(c);
    }
  }
  return encoded;
}

// Place all user-defined locals in a dedicated namespace so they never
// collide with ABI temps such as _ARG1/_RV1 or runtime helper labels.
std::string mangle_local_name(std::string_view name) {
  std::string mangled = "__local_";
  for (unsigned char c : std::string(name)) {
    if (std::isalnum(c)) {
      mangled.push_back(static_cast<char>(c));
    } else {
      mangled += std::format("_x{:02x}_", c);
    }
  }
  return mangled;
}

// Global variables use the ABI-prescribed symbol namespace.
std::string mangle_global_name(std::string_view name) {
  return std::format("_V{}", encode_abi_identifier(name));
}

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
  name << encode_abi_identifier(id.name());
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

std::vector<std::unique_ptr<Stmt>> flatten_sseq(SSeq *seq) {
  std::vector<std::unique_ptr<Stmt>> flat;
  for (auto &stmt : seq->stmts()) {
    if (stmt->is<SSeq>()) {
      auto inner_flat = flatten_sseq(Node::take_as<SSeq>(stmt).get());
      flat.insert(flat.end(), std::make_move_iterator(inner_flat.begin()),
                  std::make_move_iterator(inner_flat.end()));
    } else {
      flat.emplace_back(std::move(stmt));
    }
  }
  return flat;
}

IRTranslator::IRTranslator(Context *context) : context(context) {}

std::unique_ptr<Temp> IRTranslator::make_tempvar(std::optional<size_t> at_idx) {
  if (at_idx.has_value()) {
    return std::make_unique<Temp>(std::format("t{}", at_idx.value()));
  }
  return std::make_unique<Temp>(std::format("t{}", tempvar_idx++));
}

std::unique_ptr<Label> IRTranslator::make_unique_label() {
  return std::make_unique<Label>(std::format("_l{}", label_idx++));
}

std::unique_ptr<SSeq> IRTranslator::pop_seq() {
  auto seq = std::make_unique<SSeq>(std::move(stmts));
  stmts.clear();
  return seq;
}

void IRTranslator::maybe_gen_seq_tempvar() {
  if (result->is<SSeq>()) {
    // in this case, we know we've just completed instructions that assign
    // the expression output to the most recent tempvar
    stmts.emplace_back(Node::take_as<SSeq>(result));
    result = make_tempvar(tempvar_idx - 1);
  }
}

std::unique_ptr<SSeq> IRTranslator::transform_condition(ast::Expr &cond,
                                                        std::string lt,
                                                        std::string lf) {
  if (auto *bl = dynamic_cast<ast::Bool *>(&cond)) {
    if (bl->value() == true) {
      stmts.emplace_back(std::make_unique<Jump>(std::make_unique<Name>(lt)));
    } else {
      stmts.emplace_back(std::make_unique<Jump>(std::make_unique<Name>(lf)));
    }
  } else if (auto *neg = dynamic_cast<ast::UnaryExpr *>(&cond);
             neg != nullptr && neg->op() == ast::UnOp::NOT) {
    return transform_condition(neg->operand(), std::move(lf), std::move(lt));
  } else if (auto *bin = dynamic_cast<ast::BinaryExpr *>(&cond);
             bin != nullptr
             && (bin->op() == ast::BinOp::AND || bin->op() == ast::BinOp::OR)) {
    if (bin->op() == ast::BinOp::AND) {
      std::unique_ptr<Label> l1 = make_unique_label();
      stmts.emplace_back(transform_condition(bin->left(), l1->name(), lf));
      stmts.emplace_back(std::move(l1));
      stmts.emplace_back(transform_condition(bin->right(), lt, lf));
    } else if (bin->op() == ast::BinOp::OR) {
      std::unique_ptr<Label> l1 = make_unique_label();
      stmts.emplace_back(transform_condition(bin->left(), lt, l1->name()));
      stmts.emplace_back(std::move(l1));
      stmts.emplace_back(transform_condition(bin->right(), lt, lf));
    }
  } else {
    cond.accept(*this);
    std::unique_ptr<Expr> cond_val = resolve_expr();
    stmts.emplace_back(std::make_unique<CJump>(std::move(cond_val), lt, lf));
  }
  return pop_seq();
}

std::unique_ptr<Expr> IRTranslator::resolve_expr(bool forward_stmts) {
  if (forward_stmts) {
    maybe_gen_seq_tempvar();
  }
  std::unique_ptr<Expr> expr;
  if (lval_expr) {
    expr = std::move(lval_expr);
    lval_expr = nullptr;
  } else {
    expr = Node::take_as<Expr>(result);
  }
  return expr;
}

void IRTranslator::visit_call(ast::FunctionCall &node) {
  std::vector<std::unique_ptr<Expr>> args;
  for (auto &a : node.args()) {
    a->accept(*this);
    std::unique_ptr<Expr> arg = resolve_expr();
    args.emplace_back(Node::take_as<Expr>(arg));
  }

  Function *ft = static_cast<Function *>(context->lookup(node.id().name()));
  size_t num_retvals = ft->num_returns();
  stmts.emplace_back(std::make_unique<SCall>(
      num_retvals,
      std::make_unique<Name>(mangle_fname(
          node.id(),
          static_cast<Function *>(context->lookup(node.id().name())))),
      std::move(args)));
  for (size_t i = 0; i < num_retvals; i++) {
    stmts.emplace_back(std::make_unique<Move>(
        make_tempvar(), std::make_unique<Temp>(std::format("_RV{}", i + 1))));
  }
  result = pop_seq();
}

std::unique_ptr<SSeq>
IRTranslator::generate_array(std::vector<ast::Expr *> elements) {
  std::vector<std::unique_ptr<Expr>> alloc_args;
  alloc_args.emplace_back(Const::make(elements.size() * 8 + 8));
  stmts.emplace_back(
      SCall::make(1, Name::make("_eta_alloc"), std::move(alloc_args)));
  stmts.emplace_back(Move::make(make_tempvar(), Temp::make("_RV1")));
  size_t start_tmpvar = tempvar_idx - 1;
  stmts.emplace_back(Move::make(Mem::make(make_tempvar(start_tmpvar)),
                                Const::make(elements.size())));
  for (size_t i = 0; i < elements.size(); i++) {
    elements[i]->accept(*this);
    // If this is an lval, then resolve_expr will return the appropriate Mem or
    // Temp. If it's not an lval, then resolve_expr will return the result of
    // the visitor, which is the value
    std::unique_ptr<Expr> elem_val = resolve_expr();
    stmts.emplace_back(Move::make(
        Mem::make(BinOp::make(OpType::ADD, make_tempvar(start_tmpvar),
                              Const::make((i + 1) * 8))),
        std::move(elem_val)));
  }
  stmts.emplace_back(Move::make(
      make_tempvar(),
      BinOp::make(OpType::ADD, make_tempvar(start_tmpvar), Const::make(8))));
  return pop_seq();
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
  root_->constants().emplace(data_name, Data(data_name, data));
  string_const_idx += 1;

  size_t raw_tidx = tempvar_idx;
  stmts.emplace_back(std::make_unique<Move>(make_tempvar(),
                                            std::make_unique<Name>(data_name)));
  stmts.emplace_back(std::make_unique<Move>(
      make_tempvar(),
      std::make_unique<BinOp>(OpType::ADD, make_tempvar(raw_tidx),
                              std::make_unique<Const>(8))));
  result = pop_seq();
};

void IRTranslator::visit(ast::Id &node) {
  if (glob_names.contains(node.name())) {
    result = std::make_unique<Mem>(
        std::make_unique<Name>(mangle_global_name(node.name())));
  } else {
    result = std::make_unique<Temp>(mangle_local_name(node.name()));
  }
};

void IRTranslator::visit(ast::BinaryExpr &node) {
  node.left().accept(*this);
  std::unique_ptr<Expr> le = resolve_expr();
  node.right().accept(*this);
  std::unique_ptr<Expr> re = resolve_expr();

  switch (node.op()) {
  case ast::BinOp::PLUS: {
    // Not an array concatenation, just a normal addition
    if (!dynamic_cast<Array *>(node.left().type.get())) {
      result = BinOp::make(OpType::ADD, std::move(le), std::move(re));
      return;
    }

    // they have to both be arrays now, guaranteed by type checker
    // Save base pointers into temps
    stmts.emplace_back(Move::make(make_tempvar(), std::move(le)));
    size_t tl = tempvar_idx - 1;

    stmts.emplace_back(Move::make(make_tempvar(), std::move(re)));
    size_t tr = tempvar_idx - 1;

    // Read lengths: length is at base - 8
    stmts.emplace_back(Move::make(
        make_tempvar(),
        Mem::make(BinOp::make(OpType::SUB, make_tempvar(tl), Const::make(8)))));
    size_t l_len = tempvar_idx - 1;

    stmts.emplace_back(Move::make(
        make_tempvar(),
        Mem::make(BinOp::make(OpType::SUB, make_tempvar(tr), Const::make(8)))));
    size_t r_len = tempvar_idx - 1;

    // Allocate (l_len + r_len) * 8 + 8 bytes
    std::vector<std::unique_ptr<Expr>> alloc_args;
    alloc_args.emplace_back(
        BinOp::make(OpType::ADD, Const::make(8),
                    BinOp::make(OpType::MUL,
                                BinOp::make(OpType::ADD, make_tempvar(l_len),
                                            make_tempvar(r_len)),
                                Const::make(8))));
    stmts.emplace_back(
        SCall::make(1, Name::make("_eta_alloc"), std::move(alloc_args)));
    stmts.emplace_back(Move::make(make_tempvar(), Temp::make("_RV1")));
    size_t base = tempvar_idx - 1;

    // Store total length at alloc base
    stmts.emplace_back(Move::make(
        Mem::make(make_tempvar(base)),
        BinOp::make(OpType::ADD, make_tempvar(l_len), make_tempvar(r_len))));

    // --- Loop 1: copy left array ---
    // i = 0
    stmts.emplace_back(Move::make(make_tempvar(), Const::make(0)));
    size_t i_id = tempvar_idx - 1;

    auto lhead_a = make_unique_label();
    auto lok_a = make_unique_label();
    auto ldone_a = make_unique_label();
    std::string lhead_a_name = lhead_a->name();

    stmts.emplace_back(std::move(lhead_a));
    stmts.emplace_back(CJump::make(
        BinOp::make(OpType::LT, make_tempvar(i_id), make_tempvar(l_len)),
        lok_a->name(), ldone_a->name()));
    stmts.emplace_back(std::move(lok_a));

    // new[(i+1)*8] = left[i*8]
    // dest is MEM(base + (i+1)*8), src is MEM(tl + i*8)
    stmts.emplace_back(Move::make(
        Mem::make(
            BinOp::make(OpType::ADD, make_tempvar(base),
                        BinOp::make(OpType::MUL,
                                    BinOp::make(OpType::ADD, make_tempvar(i_id),
                                                Const::make(1)),
                                    Const::make(8)))),
        Mem::make(BinOp::make(
            OpType::ADD, make_tempvar(tl),
            BinOp::make(OpType::MUL, make_tempvar(i_id), Const::make(8))))));

    // i = i + 1
    stmts.emplace_back(Move::make(
        make_tempvar(i_id),
        BinOp::make(OpType::ADD, make_tempvar(i_id), Const::make(1))));
    stmts.emplace_back(Jump::make(Name::make(lhead_a_name)));
    stmts.emplace_back(std::move(ldone_a));

    // --- Loop 2: copy right array ---
    // j = 0
    stmts.emplace_back(Move::make(make_tempvar(), Const::make(0)));
    size_t j_id = tempvar_idx - 1;

    auto lhead_b = make_unique_label();
    auto lok_b = make_unique_label();
    auto ldone_b = make_unique_label();
    std::string lhead_b_name = lhead_b->name();

    stmts.emplace_back(std::move(lhead_b));
    stmts.emplace_back(CJump::make(
        BinOp::make(OpType::LT, make_tempvar(j_id), make_tempvar(r_len)),
        lok_b->name(), ldone_b->name()));
    stmts.emplace_back(std::move(lok_b));

    // new[(l_len + j + 1)*8] = right[j*8]
    stmts.emplace_back(Move::make(
        Mem::make(
            BinOp::make(OpType::ADD, make_tempvar(base),
                        BinOp::make(OpType::MUL,
                                    BinOp::make(OpType::ADD,
                                                BinOp::make(OpType::ADD,
                                                            make_tempvar(l_len),
                                                            make_tempvar(j_id)),
                                                Const::make(1)),
                                    Const::make(8)))),
        Mem::make(BinOp::make(
            OpType::ADD, make_tempvar(tr),
            BinOp::make(OpType::MUL, make_tempvar(j_id), Const::make(8))))));

    // j = j + 1
    stmts.emplace_back(Move::make(
        make_tempvar(j_id),
        BinOp::make(OpType::ADD, make_tempvar(j_id), Const::make(1))));
    stmts.emplace_back(Jump::make(Name::make(lhead_b_name)));
    stmts.emplace_back(std::move(ldone_b));

    // Result = base + 8 (pointer to element 0)
    stmts.emplace_back(
        Move::make(make_tempvar(), BinOp::make(OpType::ADD, make_tempvar(base),
                                               Const::make(8))));

    result = pop_seq();
    return;
  }
  case ast::BinOp::MINUS: {
    result = BinOp::make(OpType::SUB, std::move(le), std::move(re));
    return;
  }
  case ast::BinOp::TIMES: {
    result = BinOp::make(OpType::MUL, std::move(le), std::move(re));
    return;
  }
  case ast::BinOp::HIGH_MULT: {
    result = BinOp::make(OpType::HMUL, std::move(le), std::move(re));
    return;
  }
  case ast::BinOp::DIV: {
    result = BinOp::make(OpType::DIV, std::move(le), std::move(re));
    return;
  }
  case ast::BinOp::MOD: {
    result = BinOp::make(OpType::MOD, std::move(le), std::move(re));
    return;
  }
  case ast::BinOp::EQ: {
    result = BinOp::make(OpType::EQ, std::move(le), std::move(re));
    return;
  }
  case ast::BinOp::NEQ: {
    result = BinOp::make(OpType::NEQ, std::move(le), std::move(re));
    return;
  }
  case ast::BinOp::LT: {
    result = BinOp::make(OpType::LT, std::move(le), std::move(re));
    return;
  }
  case ast::BinOp::LEQ: {
    result = BinOp::make(OpType::LEQ, std::move(le), std::move(re));
    return;
  }
  case ast::BinOp::GEQ: {
    result = BinOp::make(OpType::GEQ, std::move(le), std::move(re));
    return;
  }
  case ast::BinOp::GT: {
    result = BinOp::make(OpType::GT, std::move(le), std::move(re));
    return;
  }
  case ast::BinOp::AND: {
    // Short-circuit: e1 & e2
    // MOVE(t, 0); CJUMP(e1, l1, lf); LABEL(l1); CJUMP(e2, l2, lf);
    // LABEL(l2); MOVE(t, 1); LABEL(lf); result = TEMP(t)
    auto t = make_tempvar();
    size_t t_idx = tempvar_idx - 1;
    auto l1 = make_unique_label();
    auto l2 = make_unique_label();
    auto lf = make_unique_label();

    stmts.emplace_back(Move::make(make_tempvar(t_idx), Const::make(0)));
    stmts.emplace_back(
        transform_condition(node.left(), l1->name(), lf->name()));
    stmts.emplace_back(std::move(l1));
    stmts.emplace_back(
        transform_condition(node.right(), l2->name(), lf->name()));
    stmts.emplace_back(std::move(l2));
    stmts.emplace_back(Move::make(make_tempvar(t_idx), Const::make(1)));
    stmts.emplace_back(std::move(lf));
    result = pop_seq();
    return;
  }
  case ast::BinOp::OR: {

    // Short-circuit: e1 | e2
    // MOVE(t, 1); CJUMP(e1, lt, l1); LABEL(l1); CJUMP(e2, lt, l2);
    // LABEL(l2); MOVE(t, 0); LABEL(lt); result = TEMP(t)
    auto t = make_tempvar();
    size_t t_idx = tempvar_idx - 1;
    auto l1 = make_unique_label();
    auto l2 = make_unique_label();
    auto lt = make_unique_label();

    stmts.emplace_back(Move::make(make_tempvar(t_idx), Const::make(1)));
    stmts.emplace_back(
        transform_condition(node.left(), lt->name(), l1->name()));
    stmts.emplace_back(std::move(l1));
    stmts.emplace_back(
        transform_condition(node.right(), lt->name(), l2->name()));
    stmts.emplace_back(std::move(l2));
    stmts.emplace_back(Move::make(make_tempvar(t_idx), Const::make(0)));
    stmts.emplace_back(std::move(lt));
    result = pop_seq();
    return;
  }
  }
};

void IRTranslator::visit(ast::UnaryExpr &node) {
  node.operand().accept(*this);
  std::unique_ptr<Expr> operand = resolve_expr();
  switch (node.op()) {
  case ast::UnOp::UMINUS: {
    result = std::make_unique<BinOp>(OpType::SUB, std::make_unique<Const>(0),
                                     std::move(operand));
    return;
  }
  case ast::UnOp::NOT: {
    result = std::make_unique<BinOp>(OpType::XOR, std::move(operand),
                                     std::make_unique<Const>(1));
    return;
  }
  case ast::UnOp::LENGTH: {
    result = Mem::make(
        BinOp::make(OpType::SUB, std::move(operand), Const::make(8)));
    return;
  }
  default:
    std::unreachable();
  }
};

void IRTranslator::visit(ast::FunctionCall &node) {
  // function calls actually have the exact same behavior as a call stmt, except
  // they actually set their retval count
  visit_call(node);
};

void IRTranslator::visit(ast::Array &node) {
  std::vector<ast::Expr *> elements;
  elements.reserve(node.elements().size());
  std::transform(
      node.elements().begin(), node.elements().end(),
      std::back_inserter(elements),
      [](const std::unique_ptr<ast::Expr> &ele) { return ele.get(); });
  result = generate_array(elements);
};

void IRTranslator::visit(ast::Block &node) {
  for (auto &stmt : node.body()) {
    stmt->accept(*this);

    if (result->is<Stmt>()) {
      stmts.push_back(Node::take_as<Stmt>(result));
    }
    // else: bare declaration like "x:int" — nothing to emit
  }
  result = pop_seq();
};

void IRTranslator::visit(ast::If &node) {
  auto lt = make_unique_label();
  auto lf = make_unique_label();
  auto ldone = make_unique_label();
  stmts.emplace_back(transform_condition(node.test(), lt->name(), lf->name()));
  stmts.emplace_back(std::move(lt));
  node.then().accept(*this);
  stmts.emplace_back(Node::take_as<Stmt>(result));
  stmts.emplace_back(
      std::make_unique<Jump>(std::make_unique<Name>(ldone->name())));
  stmts.emplace_back(std::move(lf));
  if (node.has_else()) {
    node.or_else().accept(*this);
    stmts.emplace_back(Node::take_as<Stmt>(result));
  }
  stmts.emplace_back(std::move(ldone));
  result = pop_seq();
};

void IRTranslator::visit(ast::While &node) {
  auto lh = make_unique_label();
  auto lh_ptr = lh.get();
  auto lt = make_unique_label();
  auto lf = make_unique_label();
  stmts.emplace_back(std::move(lh));
  stmts.emplace_back(transform_condition(node.test(), lt->name(), lf->name()));
  stmts.emplace_back(std::move(lt));
  node.body().accept(*this);
  stmts.emplace_back(Node::take_as<Stmt>(result));
  stmts.emplace_back(
      std::make_unique<Jump>(std::make_unique<Name>(lh_ptr->name())));
  stmts.emplace_back(std::move(lf));
  result = pop_seq();
};

void IRTranslator::visit(ast::SubscriptExpr &node) {
  node.arr().accept(*this);
  std::unique_ptr<Expr> base = resolve_expr();
  stmts.emplace_back(std::make_unique<Move>(make_tempvar(), std::move(base)));
  const size_t base_id = tempvar_idx - 1;

  node.index().accept(*this);
  std::unique_ptr<Expr> idx = resolve_expr();
  stmts.emplace_back(std::make_unique<Move>(make_tempvar(), std::move(idx)));
  const size_t index_id = tempvar_idx - 1;

  stmts.emplace_back(std::make_unique<Move>(
      make_tempvar(),
      std::make_unique<Mem>(std::make_unique<BinOp>(
          OpType::SUB, make_tempvar(base_id), Const::make(8)))));
  const size_t len_id = tempvar_idx - 1;

  auto lok = make_unique_label();
  auto lerr = make_unique_label();
  stmts.emplace_back(std::make_unique<CJump>(
      std::make_unique<BinOp>(OpType::ULT, make_tempvar(index_id),
                              make_tempvar(len_id)),
      lok->name(), lerr->name()));
  stmts.emplace_back(std::move(lerr));
  stmts.emplace_back(SCall::make(0, Name::make("_eta_out_of_bounds"), {}));
  stmts.emplace_back(std::move(lok));
  lval_expr = Mem::make(BinOp::make(
      OpType::ADD,
      BinOp::make(OpType::MUL, make_tempvar(index_id), Const::make(8)),
      make_tempvar(base_id)));
  result = pop_seq();
};

void IRTranslator::visit(ast::IntAnnotation &node) { std::unreachable(); };
void IRTranslator::visit(ast::BoolAnnotation &node) { std::unreachable(); };
void IRTranslator::visit(ast::ArrayAnnotation &node) { std::unreachable(); };

void IRTranslator::visit(ast::IdLval &node) {
  node.id().accept(*this);
  // no assignment to result here bc its already what it needs to be
};

void IRTranslator::visit(ast::SubscriptLval &node) {
  node.arr().accept(*this);
  std::unique_ptr<Expr> base = resolve_expr();
  stmts.emplace_back(Move::make(make_tempvar(), std::move(base)));
  size_t ta = tempvar_idx - 1;
  node.index().accept(*this);
  stmts.emplace_back(Move::make(make_tempvar(), Node::take_as<Expr>(result)));
  size_t ti = tempvar_idx - 1;
  auto lok = make_unique_label(), lerr = make_unique_label();
  stmts.emplace_back(CJump::make(
      BinOp::make(OpType::ULT, make_tempvar(ti),
                  Mem::make(BinOp::make(OpType::SUB, make_tempvar(ta),
                                        Const::make(8)))),
      lok->name(), lerr->name()));
  stmts.emplace_back(std::move(lerr));
  stmts.emplace_back(SCall::make(0, Name::make("_eta_out_of_bounds"), {}));
  stmts.emplace_back(std::move(lok));
  lval_expr = Mem::make(BinOp::make(
      OpType::ADD, BinOp::make(OpType::MUL, make_tempvar(ti), Const::make(8)),
      make_tempvar(ta)));
  result = pop_seq();
};

void IRTranslator::visit(ast::Return &node) {
  for (size_t i = 0; i < node.values().size(); i++) {
    auto &ret = node.values()[i];
    ret->accept(*this);
    std::unique_ptr<Expr> val = resolve_expr();
    stmts.push_back(std::make_unique<Move>(
        std::make_unique<Temp>(std::format("_RV{}", i + 1)), std::move(val)));
  }
  stmts.emplace_back(std::make_unique<Return>());
  result = pop_seq();
};

void IRTranslator::visit(ast::Assignment &node) {
  if (node.has_init_vals()) {
    // Check if the single RHS is a multi-return function call
    if (node.init_vals().size() == 1) {
      auto *fnode
          = dynamic_cast<ast::FunctionCall *>(node.init_vals()[0].get());
      if (fnode) {
        Function *ft
            = static_cast<Function *>(context->lookup(fnode->id().name()));
        if (ft->num_returns() > 1 || node.lhs().size() > 1) {
          fnode->accept(*this);
          stmts.emplace_back(Node::take_as<Stmt>(result));
          for (size_t j = 0; j < ft->num_returns(); j++) {
            node.lhs()[j]->accept(*this);
            stmts.emplace_back(std::make_unique<Move>(
                Node::take_as<Expr>(result),
                make_tempvar(tempvar_idx - ft->num_returns() + j)));
          }
          result = pop_seq();
          return;
        }
      }
    }

    // General case: evaluate ALL RHS values into temps first, then assign.
    // This is required because "the expressions on the right-hand side are
    // all evaluated before any assignments" (Eta spec Section 3.1).
    std::vector<size_t> rhs_temps;
    for (size_t i = 0; i < node.init_vals().size(); i++) {
      node.init_vals()[i]->accept(*this);
      auto rval = resolve_expr();
      stmts.emplace_back(Move::make(make_tempvar(), std::move(rval)));
      rhs_temps.push_back(tempvar_idx - 1);
    }

    // Now perform all assignments
    for (size_t i = 0; i < node.lhs().size(); i++) {
      node.lhs()[i]->accept(*this);
      std::unique_ptr<Expr> dest = resolve_expr();
      stmts.emplace_back(
          std::make_unique<Move>(std::move(dest), make_tempvar(rhs_temps[i])));
    }
  }
  result = pop_seq();
};

void IRTranslator::visit(ast::CallStmt &node) { visit_call(node.call()); };

void IRTranslator::visit(ast::GlobalDecl &node) {
  std::string data_name = mangle_global_name(node.id().name());
  glob_names.insert(node.id().name());
  if (node.has_init_val()) {
    // Global init values are literals (int, bool, or char).
    // We need to evaluate them to get the constant value, handling
    // negated literals like -10 (which is UnaryExpr(UMINUS, Num(10))).
    ast::Expr &init = node.init_val();
    uint64_t val = 0;
    if (auto *num = dynamic_cast<ast::Num *>(&init)) {
      val = num->value();
    } else if (auto *bl = dynamic_cast<ast::Bool *>(&init)) {
      val = bl->value() ? 1 : 0;
    } else if (auto *ch = dynamic_cast<ast::Char *>(&init)) {
      val = ch->value();
    } else if (auto *un = dynamic_cast<ast::UnaryExpr *>(&init);
               un && un->op() == ast::UnOp::UMINUS) {
      if (auto *inner = dynamic_cast<ast::Num *>(&un->operand())) {
        val = static_cast<uint64_t>(-static_cast<int64_t>(inner->value()));
      }
    }
    root_->data().emplace(data_name, Data(data_name, {val}));
  }
};

void IRTranslator::visit(ast::Use &node) { std::unreachable(); };

void IRTranslator::visit(ast::Decl &node) {
  // Check if this is a sized array declaration like x:int[67] or x:int[3][4]
  std::vector<ast::Expr *> sizes;
  ast::Annotation *ann = &node.annotation();
  while (auto *arr_ann = dynamic_cast<ast::ArrayAnnotation *>(ann)) {
    if (arr_ann->has_size()) {
      sizes.push_back(&arr_ann->size());
      ann = &arr_ann->inner_annotation();
    } else {
      break; // no more sized dimensions
    }
  }
  // If it is a sized array declaration, we need to generate IR to allocate the
  // array
  if (!sizes.empty()) {
    generate_sized_array_alloc(sizes, 0);
    stmts.emplace_back(
        Move::make(Temp::make(mangle_local_name(node.id().name())),
                   make_tempvar(tempvar_idx - 1)));
    result = pop_seq();
  } else {
    // Produce TEMP(_x) — needed when Decl is an Assignment LHS
    node.id().accept(*this);
  }
}

void IRTranslator::generate_sized_array_alloc(std::vector<ast::Expr *> &sizes,
                                              size_t dim) {

  // Evaluate size for this dimension
  sizes[dim]->accept(*this);
  auto sz = resolve_expr();
  stmts.emplace_back(Move::make(make_tempvar(), std::move(sz)));
  size_t sz_id = tempvar_idx - 1;

  // Allocate size * 8 + 8 bytes
  std::vector<std::unique_ptr<Expr>> alloc_args;
  alloc_args.emplace_back(BinOp::make(
      OpType::ADD, Const::make(8),
      BinOp::make(OpType::MUL, make_tempvar(sz_id), Const::make(8))));
  stmts.emplace_back(
      SCall::make(1, Name::make("_eta_alloc"), std::move(alloc_args)));
  stmts.emplace_back(Move::make(make_tempvar(), Temp::make("_RV1")));
  size_t raw_base = tempvar_idx - 1;

  // Store length at base
  stmts.emplace_back(
      Move::make(Mem::make(make_tempvar(raw_base)), make_tempvar(sz_id)));

  // Pointer to element 0 = base + 8
  stmts.emplace_back(Move::make(
      make_tempvar(),
      BinOp::make(OpType::ADD, make_tempvar(raw_base), Const::make(8))));
  size_t ptr_id = tempvar_idx - 1;

  // If there are more sized dimensions, loop to allocate inner arrays
  if (dim + 1 < sizes.size()) {
    stmts.emplace_back(Move::make(make_tempvar(), Const::make(0)));
    size_t i_id = tempvar_idx - 1;

    auto lhead = make_unique_label();
    auto lbody = make_unique_label();
    auto ldone = make_unique_label();
    std::string lhead_name = lhead->name();

    stmts.emplace_back(std::move(lhead));
    stmts.emplace_back(CJump::make(
        BinOp::make(OpType::LT, make_tempvar(i_id), make_tempvar(sz_id)),
        lbody->name(), ldone->name()));
    stmts.emplace_back(std::move(lbody));

    // Recursively allocate the inner array
    generate_sized_array_alloc(sizes, dim + 1);
    size_t inner_ptr = tempvar_idx - 1;

    // outer[i] = inner pointer
    stmts.emplace_back(Move::make(
        Mem::make(BinOp::make(
            OpType::ADD, make_tempvar(ptr_id),
            BinOp::make(OpType::MUL, make_tempvar(i_id), Const::make(8)))),
        make_tempvar(inner_ptr)));

    // i = i + 1
    stmts.emplace_back(Move::make(
        make_tempvar(i_id),
        BinOp::make(OpType::ADD, make_tempvar(i_id), Const::make(1))));
    stmts.emplace_back(Jump::make(Name::make(lhead_name)));
    stmts.emplace_back(std::move(ldone));
  }

  // Ensure tempvar_idx - 1 always holds the result pointer
  stmts.emplace_back(Move::make(make_tempvar(), make_tempvar(ptr_id)));
}

void IRTranslator::visit(ast::FunctionDef &node) {
  Function *ft = static_cast<Function *>(context->lookup(node.id().name()));
  std::string fname = mangle_fname(node.id(), ft);
  node.body().accept(*this); // always a Block

  // generate preamble for arguments
  for (size_t i = 0; i < node.params().size(); i++) {
    stmts.emplace_back(std::make_unique<Move>(
        std::make_unique<Temp>(
            mangle_local_name(node.params()[i]->id().name())),
        std::make_unique<Temp>(std::format("_ARG{}", i + 1))));
  }

  // add actual body
  stmts.emplace_back(Node::take_as<SSeq>(result));

  // insert an implicit Return if there's not already one there
  auto &body_stmts = node.body().body();
  if (body_stmts.empty()
      || !dynamic_cast<ast::Return *>(body_stmts.back().get())) {
    stmts.emplace_back(std::make_unique<Return>());
  }

  result = std::make_unique<FuncDecl>(
      fname, std::make_unique<SSeq>(flatten_sseq(pop_seq().get())));
};

void IRTranslator::visit(ast::MethodDecl &node) { std::unreachable(); };
void IRTranslator::visit(ast::Interface &node) { std::unreachable(); };

void IRTranslator::visit(ast::Program &node) {
  root_ = std::make_unique<eta::ir::CompUnit>(node.loc.get_filename());
  for (auto &decl : node.decls()) {
    decl->accept(*this);
    if (auto *fn = dynamic_cast<ast::FunctionDef *>(decl.get())) {
      root_->functions().emplace(fn->id().name(),
                                 Node::take_as<FuncDecl>(result));
    }
  }
};

std::unique_ptr<eta::ir::CompUnit>
IRTranslator::translate(eta::ast::Program &node) {
  node.accept(*this);
  return std::move(root_);
}

} // namespace eta::ir