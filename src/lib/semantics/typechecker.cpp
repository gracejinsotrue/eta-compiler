#include "typechecker.hpp"
#include "ast.hpp"
#include <cassert>
#include <format>
#include <memory>

namespace eta {

void TypeChecker::error(const location_t &loc, const std::string &msg) {
    throw SemanticError(loc, msg);
}

// =========== Expression visitors ===========

void TypeChecker::visit(NumNode &node) { node.type = Int::make(); }
void TypeChecker::visit(BoolNode &node) { node.type = Bool::make(); }
void TypeChecker::visit(CharNode &node) { node.type = Int::make(); }
void TypeChecker::visit(StrNode &node) { node.type = Array::make(Int::make()); }

void TypeChecker::visit(IdNode &node) {
    if (node.name() == "_") {
        node.type = Unit::make();
        return;
    }
    IType *t = current_ctx_->lookup(node.name());
    if (!t) {
        error(node.loc, "Name " + node.name() + " cannot be resolved");
    }
    if (auto *ft = dynamic_cast<Function *>(t)) {
        node.type = ft->clone();
    }
    error(node.loc, node.name() + " is not a variable");
}

void TypeChecker::visit(BinaryExprNode &node) {
    node.left().accept(*this);
    node.right().accept(*this);
    IType *lt = node.left().type.get();
    IType *rt = node.right().type.get();

    switch (node.op()) {
    case BinOp::PLUS: {
        if (lt->equals(*Int::make()) && rt->equals(*Int::make())) {
            node.type = Int::make();
        } else if (const auto *l = dynamic_cast<Array *>(lt);
                   l && l->equals(*rt)) {
            node.type = l->clone();
        } else {
            if (dynamic_cast<Array *>(lt) || dynamic_cast<Array *>(rt)) {
                if (!lt->equals(*rt)) {
                    error(node.loc, "Cannot concatenate " + lt->to_string() +
                                        " and " + rt->to_string());
                }
            }
            error(node.loc, "Operands of + must be int or matching arrays");
        }
        return;
    }
    case BinOp::MINUS:
    case BinOp::TIMES:
    case BinOp::HIGH_MULT:
    case BinOp::DIV:
    case BinOp::MOD: {
        const std::string fail_with =
            "Operands of " + binop_tostring(node.op()) + " must be int";
        if (!lt->equals(*Int::make()))
            error(node.left().loc, fail_with);
        if (!rt->equals(*Int::make()))
            error(node.right().loc, fail_with);
        node.type = Int::make();
        return;
    }
    case BinOp::LT:
    case BinOp::LEQ:
    case BinOp::GT:
    case BinOp::GEQ: {
        if (!lt->equals(*Int::make())) {
            error(node.left().loc,
                  "Operands of " + binop_tostring(node.op()) + " must be int");
        }
        if (!rt->equals(*Int::make())) {
            error(node.right().loc,
                  "Operands of " + binop_tostring(node.op()) + " must be int");
        }
        node.type = Bool::make();
        return;
    }
    case BinOp::EQ:
    case BinOp::NEQ: {
        if (lt->equals(*Int::make()) && rt->equals(*Int::make())) {
            node.type = Bool::make();
        } else if (lt->equals(*Bool::make()) && rt->equals(*Bool::make())) {
            node.type = Bool::make();
        } else if (const auto *l = dynamic_cast<Array *>(lt);
                   l && lt->equals(*rt)) {
            node.type = Bool::make();
        } else {
            error(node.right().loc,
                  "Operands of " + binop_tostring(node.op()) +
                      " must be the same type (int, bool, or array)");
        }
        return;
    }
    case BinOp::AND:
    case BinOp::OR: {
        const std::string fail_with =
            "Operands of " + binop_tostring(node.op()) + " must be bool";
        if (!lt->equals(*Bool::make()))
            error(node.left().loc, fail_with);
        if (!rt->equals(*Bool::make()))
            error(node.right().loc, fail_with);
        node.type = Bool::make();
        return;
    }
    }
}

void TypeChecker::visit(UnaryExprNode &node) {
    node.operand().accept(*this);
    IType *t = node.operand().type.get();
    switch (node.op()) {
    case UnOp::UMINUS:
        if (!t->equals(*Int::make())) {
            error(node.operand().loc, "Operand of - must be int");
        }
        node.type = Int::make();
        return;
    case UnOp::NOT:
        if (!t->equals(*Bool::make())) {
            error(node.operand().loc, "Operand of ! must be bool");
        }
        node.type = Bool::make();
        return;
    case UnOp::LENGTH:
        if (dynamic_cast<Array *>(t) == nullptr) {
            error(node.operand().loc, "Operand of length must be an array");
        }
        node.type = Int::make();
        return;
    }
}

void TypeChecker::visit(FunctionCallNode &node) {
    IType *ft = current_ctx_->lookup(node.id().name());
    if (!ft)
        error(node.id().loc,
              "Name " + node.id().name() + " cannot be resolved");
    Function *f = dynamic_cast<Function *>(ft);
    if (f == nullptr)
        error(node.id().loc, node.id().name() + " is not a function");

    auto params = f->param_types();
    auto &args = node.args();
    if (args.size() != params->size()) {
        error(node.loc, "Expected " + std::to_string(params->size()) +
                            " arguments, but found " +
                            std::to_string(args.size()));
    }

    for (size_t i = 0; i < args.size(); i++) {
        ExprNode *a_node = args[i].get();
        a_node->accept(*this);
        IType *a_type = a_node->type.get();
        if (!a_type->equals(*params->at(i)))
            error(args[i]->loc, "Expected " + params->at(i)->to_string() +
                                    ", but found " + a_type->to_string());
    }

    node.type = f->return_type()->clone();
}

void TypeChecker::visit(ArrayNode &node) {
    auto &elems = node.elements();
    if (elems.empty()) {
        node.type = Array::make(
            Int::make()); // TODO: this should be the Any type eventually
        return;
    }
    elems[0]->accept(*this);
    IType *init_t = elems[0]->type.get();
    for (size_t i = 1; i < elems.size(); i++) {
        elems[i]->accept(*this);
        if (!elems[i]->type.get()->equals(*init_t))
            error(elems[i]->loc, "Expected " + init_t->to_string() +
                                     ", but found " +
                                     elems[i]->type.get()->to_string());
    }
    node.type = Array::make(init_t->clone());
}

void TypeChecker::visit(SubscriptExprNode &node) {
    node.accept(*this);
    node.index().accept(*this);
    Array *arr_t = dynamic_cast<Array *>(node.type.get());
    if (arr_t == nullptr)
        error(node.arr().loc,
              "Expected an array type, but found " + arr_t->to_string());
    if (!node.index().type.get()->equals(*Int::make()))
        error(node.index().loc, "Array index must be int");
    node.type = arr_t->element_type()->clone();
}

// =========== Annotation visitors (set result_) ===========

void TypeChecker::visit(IntAnnotationNode &node) { node.type = Int::make(); }
void TypeChecker::visit(BoolAnnotationNode &node) { node.type = Bool::make(); }
void TypeChecker::visit(ArrayAnnotationNode &node) {
    node.inner_annotation().accept(*this);
    if (node.has_size()) {
        node.size().accept(*this);
        if (!node.size().type->equals(*Int::make()))
            error(node.size().loc, "Array size must be int");
    }
    node.type = Array::make(node.inner_annotation().type->clone());
}

// =========== Lvalue visitors ===========

void TypeChecker::visit(IdLvalNode &node) {
    if (node.id().name() == "_") {
        node.type = Unit::make();
        return;
    }
    IType *t = current_ctx_->lookup(node.id().name());
    if (!t)
        error(node.id().loc,
              "Name " + node.id().name() + " cannot be resolved");
    if (dynamic_cast<Function *>(t))
        error(node.id().loc, node.id().name() + " is not a variable");
    node.type = t->clone();
}

void TypeChecker::visit(SubscriptLvalNode &node) {
    node.arr().accept(*this);
    node.index().accept(*this);
    Array *arr_t = dynamic_cast<Array *>(node.arr().type.get());
    if (arr_t == nullptr)
        error(node.arr().loc,
              "Expected an array type, but found " + arr_t->to_string());
    IType *idx_t = node.index().type.get();
    if (!idx_t->equals(*Int::make()))
        error(node.index().loc, "Array index must be int");
    node.type = arr_t->element_type()->clone();
}

// =========== Statement visitors ===========

void TypeChecker::visit(BlockNode &node) {
    Context *outer = current_ctx_;
    current_ctx_ = current_ctx_->make_child();

    auto &stmts = node.body();
    if (stmts.empty()) {
        node.type = Unit::make();
        current_ctx_ = outer;
        return;
    }

    for (size_t i = 0; i < stmts.size() - 1; i++) {
        stmts[i]->accept(*this);
        if (stmts[i]->type->equals(*Void::make()))
            error(stmts[i + 1]->loc, "Unreachable statement");
    }

    stmts.back()->accept(*this);
    node.type = stmts.back()->type->clone();
    current_ctx_ = outer;
}

void TypeChecker::visit(IfNode &node) {
    node.test().accept(*this);
    node.then().accept(*this);
    if (!node.test().type->equals(*Bool::make()))
        error(node.test().loc, "Condition must be bool");

    if (!node.has_else()) {
        node.type = Unit::make();
        return;
    }

    node.or_else().accept(*this);
    IType *then_t = node.then().type.get(), *else_t = node.then().type.get();
    if (then_t->equals(*Void::make()) && else_t->equals(*Void::make())) {
        node.type = Void::make();
    } else {
        node.type = Unit::make();
    }
}

void TypeChecker::visit(WhileNode &node) {
    node.test().accept(*this);
    if (!node.test().type->equals(*Bool::make())) {
        error(node.test().loc, "Condition must be bool");
    }
    node.body().accept(*this);
    node.type = Unit::make();
}

void TypeChecker::visit(ReturnNode &node) {
    auto &vals = node.values();

    if (vals.size() != current_return_types_.size())
        error(node.loc,
              "Expected " + std::to_string(current_return_types_.size()) +
                  " return values, but found " + std::to_string(vals.size()));

    for (size_t i = 0; i < vals.size(); i++) {
        vals[i]->accept(*this);
        IType *val_t = vals[i]->type.get();
        if (!val_t->equals(*current_return_types_[i])) {
            error(vals[i]->loc, "Expected " +
                                    current_return_types_[i]->to_string() +
                                    ", but found " + val_t->to_string());
        }
    }
    node.type = Void::make();
}

Function *TypeChecker::check_fn_call(FunctionCallNode *call) {
    IType *ft_raw = current_ctx_->lookup(call->id().name());
    if (!ft_raw)
        error(call->id().loc,
              "Name " + call->id().name() + " cannot be resolved");
    Function *ft = dynamic_cast<Function *>(ft_raw);
    if (!ft)
        error(call->id().loc, call->id().name() + " is not a function");

    auto params = ft->param_types();
    auto &args = call->args();
    if (args.size() != params->size()) {
        error(call->loc, "Expected " + std::to_string(params->size()) +
                             " arguments, but found " +
                             std::to_string(args.size()));
    }
    for (size_t i = 0; i < args.size(); i++) {
        args[i]->accept(*this);
        if (!args[i]->type->equals(*params->at(i))) {
            error(args[i]->loc, "Expected " + params->at(i)->to_string() +
                                    ", but found " +
                                    args[i]->type->to_string());
        }
    }
    return ft;
}

void TypeChecker::visit(AssignmentNode &node) {
    auto &lhs = node.lhs();
    auto &rhs = node.init_vals();

    if (auto *call = dynamic_cast<FunctionCallNode *>(rhs[0].get());
        rhs.size() == 1 && call != nullptr) {
        // MultiAssignCall inference rule
        Function *ft = check_fn_call(call);
        auto ret = ft->return_type();
        auto ret_elems = ret->element_types();

        if (ret_elems->size() != lhs.size())
            error(lhs[0]->loc, std::format("Inconsistent number of values to "
                                           "unpack, expected {}, got {}",
                                           lhs.size(), ret_elems->size()));

        // so far: we know gamma |- e_i : t_i forall i in 1..m
        // now: we have to check that every lhs matches the return value
        // types
        for (size_t i = 0; i < lhs.size(); i++) {
            auto *lval = lhs[i].get();
            lval->accept(*this);
            IType *expect_t = ret_elems->at(i).get();

            if (auto *decl = dynamic_cast<DeclNode *>(lval)) {
                IType *dt = decl->annotation().type.get();
                if (!dt->equals(*expect_t)) {
                    error(decl->loc, "Expected " + expect_t->to_string() +
                                         ", but found " + dt->to_string());
                }
                if (current_ctx_->contains_local(decl->id().name())) {
                    error(decl->loc, "Duplicate variable " + decl->id().name());
                }
                current_ctx_->insert(decl->id().name(), dt);
            } else if (auto *idlv = dynamic_cast<IdLvalNode *>(lval)) {
                if (idlv->id().name() == "_")
                    continue;
                IType *vt = current_ctx_->lookup(idlv->id().name());
                if (!vt)
                    error(idlv->id().loc,
                          "Name " + idlv->id().name() + " cannot be resolved");
                if (!vt->equals(*expect_t)) {
                    error(idlv->loc, "Expected " + expect_t->to_string() +
                                         ", but found " + vt->to_string());
                }
            } else if (auto *sub = dynamic_cast<SubscriptLvalNode *>(lval)) {
                IType *lval_t = sub->type.get();
                if (!lval_t->equals(*expect_t)) {
                    error(sub->loc, "Expected " + expect_t->to_string() +
                                        ", but found " + lval_t->to_string());
                }
            }
        }
        node.type = Unit::make();
    } else {
        // MultiAssign inference rule
        if (rhs.size() != lhs.size()) {
            location_t err_loc = rhs.empty() ? lhs[0]->loc : rhs[0]->loc;
            error(err_loc,
                  "Inconsistent number of values to unpack, expected " +
                      std::to_string(lhs.size()) + " got " +
                      std::to_string(rhs.size()));
        }

        for (size_t i = 0; i < lhs.size(); i++) {
            auto *lval = lhs[i].get();
            lval->accept(*this);
            rhs.at(i)->accept(*this);
            IType *expect_t = rhs.at(i)->type.get();

            if (auto *decl = dynamic_cast<DeclNode *>(lval)) {
                IType *dt = decl->annotation().type.get();
                if (!dt->equals(*expect_t)) {
                    error(decl->loc, "Expected " + expect_t->to_string() +
                                         ", but found " + dt->to_string());
                }
                current_ctx_->insert(decl->id().name(), dt);
            } else if (auto *idlv = dynamic_cast<IdLvalNode *>(lval)) {
                if (idlv->id().name() == "_")
                    continue;
                IType *vt = current_ctx_->lookup(idlv->id().name());
                if (!vt)
                    error(idlv->id().loc,
                          "Name " + idlv->id().name() + " cannot be resolved");
                if (!vt->equals(*expect_t)) {
                    error(idlv->loc, "Expected " + expect_t->to_string() +
                                         ", but found " + vt->to_string());
                }
            } else if (auto *sub = dynamic_cast<SubscriptLvalNode *>(lval)) {
                IType *lval_t = sub->type.get();
                if (!lval_t->equals(*expect_t)) {
                    error(sub->loc, "Expected " + expect_t->to_string() +
                                        ", but found " + lval_t->to_string());
                }
            }
        }
        node.type = Unit::make();
    }
}

void TypeChecker::visit(CallStmtNode &node) {
    auto &call = node.call();
    Type *ft = current_ctx_->lookup(call.id().name());
    if (!ft) {
        Type *it = interface_ctx_->lookup(call.id().name());
        if (it != nullptr) {
            ft = it;
        } else {
            error(call.id().loc,
                  "Name " + call.id().name() + " cannot be resolved");
        }
    }
    if (ft->kind != TypeKind::Function) {
        error(call.id().loc, call.id().name() + " is not a function");
    }

    auto params = ft->params();
    assert(params);

    auto &args = call.args();
    if (args.size() != params->size()) {
        error(call.loc, "Expected " + std::to_string(params->size()) +
                            " arguments, but found " +
                            std::to_string(args.size()));
    }
    for (size_t i = 0; i < args.size(); i++) {
        Type at = check_expr(*args[i]);
        if (!at.equals((*params)[i])) {
            error(args[i]->loc, "Expected " + (*params)[i].to_string() +
                                    ", but found " + at.to_string());
        }
    }
    stmt_result_ = Type::make_unit();
}

void TypeChecker::visit(DeclNode &node) {
    if (current_ctx_->contains_local(node.id().name())) {
        error(node.loc, "Duplicate variable " + node.id().name());
    }
    Type t = annotation_to_type(node.annotation());
    check_annotation_sizes(node.annotation());
    current_ctx_->insert(node.id().name(), t);
    stmt_result_ = Type::make_unit();
}

void TypeChecker::visit(GlobalDeclNode &node) {
    const bool dup_symbol = current_ctx_->contains_local(node.id().name());
    const std::string name = node.id().name();

    Type t = annotation_to_type(node.annotation());
    if (dup_symbol) {
        error(node.loc, "Duplicate variable " + name);
    }
    if (node.has_init_val()) {
        auto &init = node.init_val();
        Type it = check_expr(init);
        if (!it.equals(t)) {
            error(init.loc,
                  "Cannot assign " + it.to_string() + " to " + t.to_string());
        }
    }
    current_ctx_->insert(node.id().name(), t);
}

void TypeChecker::visit(UseNode &node) {
    auto eti_name = node.id().name();
    eta::InterfaceNode *inode =
        eta::LibCache::get_instance().load(eti_name + ".eti");
    in_interface_ = true;
    current_eti_ = eti_name;
    inode->accept(*this);
    current_eti_ = current_eti_.empty();
    in_interface_ = false;
}

void TypeChecker::visit(FunctionDefNode &node) {
    Context *outer = current_ctx_;
    current_ctx_ = current_ctx_->make_child();

    for (auto &param : node.params()) {
        if (outer->contains_local(param->id().name()) ||
            current_ctx_->contains_local(param->id().name())) {
            error(param->loc,
                  "Parameter " + param->id().name() + " shadows existing name");
        }
        Type pt = annotation_to_type(param->annotation());
        current_ctx_->insert(param->id().name(), pt);
    }

    current_return_types_.clear();
    for (auto &rt : node.ret_annotations()) {
        current_return_types_.push_back(annotation_to_type(*rt));
    }
    in_function_ = !current_return_types_.empty();

    Type body_type = check_stmt(node.body());

    if (in_function_ && body_type.kind != TypeKind::Void) {
        error(node.body().loc, "Missing return");
    }

    in_function_ = false;
    current_ctx_ = outer;
}

// clang-format off
template <typename T>
requires requires(T t) {
    { t.params() } -> std::same_as<std::vector<std::unique_ptr<DeclNode>> &>;
    { t.ret_annotations() } -> std::same_as<std::vector<std::unique_ptr<AnnotationNode>> &>;
}
static inline Type build_fn_type(T &fnode) {
    std::vector<Type> param_types;
    for (auto &p : fnode.params()) {
        param_types.push_back(annotation_to_type(p->annotation()));
    }
    std::vector<Type> ret_types;
    for (auto &r : fnode.ret_annotations()) {
        ret_types.push_back(annotation_to_type(*r));
    }
    Type fn_type =
        Type::make_function(param_types, Type::make_tuple(ret_types));
    return fn_type;
}
// clang-format on

void TypeChecker::visit(MethodDeclNode &node) {
    auto name = node.id().name();
    Type fn_type = build_fn_type(node);
    const bool exists = interface_ctx_->contains_local(name);
    // if this is a non-matching redefinition of name (e.g. it was defined
    // in another eti file with a different signature), then throw an error
    if (exists && !fn_type.equals(*interface_ctx_->lookup(name))) [[unlikely]] {
        error(node.loc,
              std::format("Redeclaration of {} in {}.eti with different function type",
                          node.id().name(), current_eti_));
    }

    // otherwise, we add it to the interface context if its not there
    if (!exists)
        interface_ctx_->insert(name, fn_type);
}
void TypeChecker::visit(InterfaceNode &node) {
    for (const auto &decl : node.methods()) {
        decl->accept(*this);
    }
}

void TypeChecker::visit(ProgramNode &node) {
    // First thing we need to do is load the uses
    for (auto &use : node.uses()) {
        use->accept(*this);
    }

    // First Pass
    for (auto &decl : node.decls()) {
        if (auto *fn = dynamic_cast<FunctionDefNode *>(decl.get())) {
            if (current_ctx_->contains_local(fn->id().name())) {
                error(fn->id().loc, "Duplicate function " + fn->id().name());
            }
            Type fn_type = build_fn_type(*fn);
            const auto itype = interface_ctx_->lookup(fn->id().name());
            if (itype != nullptr && !fn_type.equals(*itype)) {
                error(
                    fn->id().loc,
                    std::format(
                        "Function does not match definition defined in {}.eti",
                        current_eti_));
            }
            current_ctx_->insert(fn->id().name(), fn_type);
        } else if (auto *gd = dynamic_cast<GlobalDeclNode *>(decl.get())) {
            if (current_ctx_->contains_local(gd->id().name())) {
                error(gd->id().loc, "Duplicate global " + gd->id().name());
            }
            Type gt = annotation_to_type(gd->annotation());
            current_ctx_->insert(gd->id().name(), gt);
        }
    }

    // Second Pass
    for (auto &decl : node.decls()) {
        if (auto *fn = dynamic_cast<FunctionDefNode *>(decl.get())) {
            fn->accept(*this);
        } else if (auto *gd = dynamic_cast<GlobalDeclNode *>(decl.get())) {
            if (gd->has_init_val()) {
                Type gt = annotation_to_type(gd->annotation());
                Type it = check_expr(gd->init_val());
                if (!it.equals(gt)) {
                    error(gd->init_val().loc, "Cannot assign " +
                                                  it.to_string() + " to " +
                                                  gt.to_string());
                }
            }
        }
    }
}

void TypeChecker::check(ProgramNode &program) { program.accept(*this); }

} // namespace eta
