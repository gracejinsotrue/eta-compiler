#include "typechecker.hpp"
#include "ast.hpp"
#include <cassert>
#include <cstdint>
#include <format>
#include <memory>

namespace eta {

// =====================================================================
// Helpers
// =====================================================================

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
    if (dynamic_cast<Function *>(t)) {
        error(node.loc, node.name() + " is not a variable");
    }
    node.type = t->clone();
}

void TypeChecker::visit(BinaryExprNode &node) {
    node.left().accept(*this);
    node.right().accept(*this);
    IType *lt = node.left().type.get();
    IType *rt = node.right().type.get();


        //     } else if (lt.kind == TypeKind::Array && rt.kind == TypeKind::Array &&
        //            lt.is_compatible(rt)) {
        //     result_ = Type::resolve_compatible(lt, rt);
        // } else {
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
            //     } else if (lt.kind == TypeKind::Array && rt.kind == TypeKind::Array &&
            //        lt.is_compatible(rt)) {
            // result_ = Type::make_bool();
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

// Special-case: when the operand of UMINUS is a NumNode, we bypass the
// normal NumNode visitor (which rejects values > INT64_MAX) and instead
// allow values up to 2^63 (the absolute value of INT64_MIN). This lets
// -9223372036854775808 parse correctly as INT64_MIN while still rejecting
// bare 9223372036854775808 and -9223372036854775809.
void TypeChecker::visit(UnaryExprNode &node) {
    node.operand().accept(*this);
    IType *t = node.operand().type.get();
    //     if (node.op() == UnOp::UMINUS) {
    //     if (auto *num = dynamic_cast<NumNode *>(&node.operand())) {
    //         constexpr uint64_t abs_int64_min =
    //             static_cast<uint64_t>(INT64_MAX) + 1;
    //         if (num->value() > abs_int64_min) {
    //             error(num->loc, "Integer literal out of bounds");
    //         }
    //         result_ = Type::make_int();
    //         num->type = &result_;
    //         node.type = &result_;
    //         return;
    //     }
    // }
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

// Type-check a function call used as an *expression* (i.e. its return value
// is consumed). Resolves the callee from context or interface, verifies
// argument count and types, then sets result_ to the return type. For
// single-return functions the result is unwrapped from the tuple.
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

        //     Type at = check_expr(*args[i]);
        // if (!at.is_compatible((*params)[i])) {
        //     error(args[i]->loc, "Expected " + (*params)[i].to_string() +
        //                             ", but found " + at.to_string());
        // }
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

// Array literal {e1, ..., en}. Empty literals get type any[] (compatible
// with any array type). Non-empty literals infer the element type from the
// first element and require all others to be compatible; the resolved type
// is the most concrete common type across elements (e.g. mixing any[] and
// int[] yields int[]).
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
        //         Type t = check_expr(*elems[i]);
        // if (!t.is_compatible(elem_type)) {
        //     error(elems[i]->loc, "Expected " + elem_type.to_string() +
        //                              ", but found " + t.to_string());
        // }
        // elem_type = Type::resolve_compatible(elem_type, t);
        elems[i]->accept(*this);
        if (!elems[i]->type.get()->equals(*init_t))
            error(elems[i]->loc, "Expected " + init_t->to_string() +
                                     ", but found " +
                                     elems[i]->type.get()->to_string());
    }
    node.type = Array::make(init_t->clone());
}

void TypeChecker::visit(SubscriptExprNode &node) {
    node.arr().accept(*this);
    node.index().accept(*this);
    Array *arr_t = dynamic_cast<Array *>(node.arr().type.get());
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

// =====================================================================
// Statement visitors
//
// Each statement visitor sets stmt_result_ to either unit (normal
// completion) or void (control never falls through, e.g. return).

// =====================================================================

// SEQ / EMPTY rules: open a child scope, check statements sequentially,
// error if a void-typed statement is followed by another (unreachable).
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

// IF / IFELSE rules: guard must be bool. Without else → unit.
// With else → lub(then_type, else_type): void only if both branches void.
void TypeChecker::visit(IfNode &node) {
    node.test().accept(*this);
    node.then().accept(*this);
    if (!node.test().type->equals(*Bool::make()))
        error(node.test().loc, "Condition must be bool");

    //         }

    // Context *outer = current_ctx_;
    // current_ctx_ = current_ctx_->make_child();
    // check_stmt(node.then());
    // Type then_type = stmt_result_;
    // current_ctx_ = outer;
    if (!node.has_else()) {
        node.type = Unit::make();
        return;
    }

    node.or_else().accept(*this);
    //     current_ctx_ = current_ctx_->make_child();
    // check_stmt(node.or_else());
    // Type else_type = stmt_result_;
    // current_ctx_ = outer;
    IType *then_t = node.then().type.get(), *else_t = node.then().type.get();
    if (then_t->equals(*Void::make()) && else_t->equals(*Void::make())) {
        node.type = Void::make();
    } else {
        node.type = Unit::make();
    }
}

// WHILE rule: guard must be bool, always produces unit (loop may not run).
void TypeChecker::visit(WhileNode &node) {
    node.test().accept(*this);
    if (!node.test().type->equals(*Bool::make()))
        error(node.test().loc, "Condition must be bool");
    node.body().accept(*this);
    node.type = Unit::make();
}

// RETURN rule: number and types of returned expressions must match the
// enclosing function's declared return types. Always produces void.
void TypeChecker::visit(ReturnNode &node) {
    auto &vals = node.values();

    if (vals.size() != current_return_types_.size())
        error(node.loc,
              "Expected " + std::to_string(current_return_types_.size()) +
                  " return values, but found " + std::to_string(vals.size()));

    for (size_t i = 0; i < vals.size(); i++) {
        //         Type vt = check_expr(*vals[i]);
        // if (!vt.is_compatible(current_return_types_[i])) {
        vals[i]->accept(*this);
        IType *val_t = vals[i]->type.get();
        if (!val_t->equals(*current_return_types_[i]))
            error(vals[i]->loc, "Expected " +
                                    current_return_types_[i]->to_string() +
                                    ", but found " + val_t->to_string());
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
    if (args.size() != params->size())
        error(call->loc, "Expected " + std::to_string(params->size()) +
                             " arguments, but found " +
                             std::to_string(args.size()));
    for (size_t i = 0; i < args.size(); i++) {
        args[i]->accept(*this);
        if (!args[i]->type->equals(*params->at(i)))
            error(args[i]->loc, "Expected " + params->at(i)->to_string() +
                                    ", but found " +
                                    args[i]->type->to_string());
    }
    return ft;
}

// TODO: equals should implement is_compatible
bool TypeChecker::check_assignment(ASTNode *node, IType *expect_t) {
    if (auto *decl = dynamic_cast<DeclNode *>(node)) {
        IType *dt = decl->annotation().type.get();
        if (!dt->equals(*expect_t))
            error(decl->loc, "Expected " + expect_t->to_string() +
                                 ", but found " + dt->to_string());
    } else if (auto *idlv = dynamic_cast<IdLvalNode *>(node)) {
        if (idlv->id().name() == "_")
            return false;
        IType *vt = current_ctx_->lookup(idlv->id().name());
        if (!vt)
            error(idlv->id().loc,
                  "Name " + idlv->id().name() + " cannot be resolved");
        if (!vt->equals(*expect_t))
            error(idlv->loc, "Expected " + expect_t->to_string() +
                                 ", but found " + vt->to_string());
    } else if (auto *sub = dynamic_cast<SubscriptLvalNode *>(node)) {
        IType *lval_t = sub->type.get();
        if (!lval_t->equals(*expect_t))
            error(sub->loc, "Expected " + expect_t->to_string() +
                                ", but found " + lval_t->to_string());
    }
    return true;
}

// =====================================================================
// AssignmentNode
//
// Handles all forms of assignment and variable initialization in Eta.
// The LHS is a vector of destinations (DeclNode, IdLvalNode, or
// SubscriptLvalNode) and the RHS is a vector of expressions.
//
// There are four cases, tried in order:
//
//   Case 1 (MULTIASSIGNCALL): single RHS that is a function call, 2+ LHS
//       e.g.  x:int, y:int = f(a, b)
//       Spec rule: MULTIASSIGNCALL — return arity must match LHS count.
//
//   Case 2 (MULTIASSIGN): n LHS, n RHS expressions
//       e.g.  x, y = y, x   or   a:int, b:int = 1, 2
//       Spec rule: MULTIASSIGN — counts must match, types pairwise
//       compatible.
//
// Each destination (d) is one of:
//   - DeclNode   (x:t)       → new variable, insert into context
//   - IdLvalNode (x or _)    → existing variable or wildcard discard
//   - SubscriptLvalNode (a[i]) → array element assignment
// =====================================================================
void TypeChecker::visit(AssignmentNode &node) {
    auto &lhs = node.lhs();
    auto &rhs = node.init_vals();

    write_ctx_ = std::make_unique<Context>(nullptr);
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

            if (!check_assignment(lval, expect_t))
                continue;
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

            if (!check_assignment(lval, expect_t))
                continue;
        }
        node.type = Unit::make();
    }
    current_ctx_->merge(std::move(write_ctx_));
    write_ctx_ = nullptr;
//     current_ctx_ = decl_ctx;
//     stmt_result_ = Type::make_unit();
// >>>>>>> feat/fix-multi-assign
}

// PRCALL rule: a standalone call statement. Only procedures (functions
// with empty return type) are allowed here; calling a function that
// returns values as a bare statement is an error
void TypeChecker::visit(CallStmtNode &node) {
    auto &call = node.call();
    call.accept(*this);
    IType *ft = current_ctx_->lookup(call.id().name());
    if (!ft)
        error(call.id().loc,
              "Name " + call.id().name() + " cannot be resolved");
    Function *f = dynamic_cast<Function *>(ft);
    if (f == nullptr)
        error(call.id().loc, call.id().name() + " is not a function");

    // }

    // auto params = ft->params();
    // auto ret = ft->return_type();
    // assert(params && ret);

    // auto ret_elems = ret->elements();
    // assert(ret_elems);
    // if (!ret_elems->empty()) {
    //     error(call.id().loc, call.id().name() + " is not a procedure");
    // }

    auto params = f->param_types();
    auto &args = call.args();
    if (args.size() != params->size()) {
        error(call.loc, "Expected " + std::to_string(params->size()) +
                            " arguments, but found " +
                            std::to_string(args.size()));
    }
    for (size_t i = 0; i < args.size(); i++) {
        args[i]->accept(*this);
        IType *arg_t = args[i]->type.get();
        if (!arg_t->equals(*params->at(i)))
            error(args[i]->loc, "Expected " + params->at(i)->to_string() +
                                    ", but found " + arg_t->to_string());
    }
    node.type = Unit::make();
}

// VARDECL / ARRAYDECL rule: bare declaration without initialization
// (e.g. `x:int` or `a:int[n][]`). Inserts the variable into the context.
void TypeChecker::visit(DeclNode &node) {
    if (current_ctx_->contains(node.id().name())) {
        error(node.loc, "Duplicate variable " + node.id().name());
    }
    node.annotation().accept(*this);
    IType *t = node.annotation().type.get();
    node.type = t->clone();
    if (write_ctx_ != nullptr) {
        write_ctx_->insert(node.id().name(), t);
    } else {
        current_ctx_->insert(node.id().name(), t);
    }
}

// Global variable declaration (at top level, outside any function).
// May optionally have an initializer (restricted to literals by the spec).
void TypeChecker::visit(GlobalDeclNode &node) {
    const bool dup_symbol = current_ctx_->contains_local(node.id().name());
    const std::string name = node.id().name();

    node.annotation().accept(*this);
    IType *t = node.annotation().type.get();
    if (dup_symbol) {
        error(node.loc, "Duplicate variable " + name);
    }
    if (node.has_init_val()) {
        auto &init = node.init_val();
        init.accept(*this);
        IType *init_t = init.type.get();
        if (!init_t->equals(*t)) {
            error(init.loc, "Cannot assign " + init_t->to_string() + " to " +
                                t->to_string());
        }
    }
    current_ctx_->insert(node.id().name(), t);
}

void TypeChecker::visit(UseNode &node) {
    auto eti_name = node.id().name();
    try {
        eta::InterfaceNode *inode =
            eta::LibCache::get_instance().load(eti_name + ".eti");
        in_interface_ = true;
        current_eti_ = eti_name;
        inode->accept(*this);
        current_eti_.clear();
        in_interface_ = false;
        current_ctx_ = interface_ctx_->make_child();
    } catch (const FileNotFoundError &e) {
        error(node.loc, "Could not find interface file " + eti_name + ".eti");
    }
}

// Type-check a function/procedure definition (second pass). Opens a child
// scope, adds parameters, then checks the body. For functions (non-empty
// return types) the body must have type void (every path must return).
// For procedures, the body may have any statement type.
void TypeChecker::visit(FunctionDefNode &node) {
    Context *outer = current_ctx_;
    current_ctx_ = current_ctx_->make_child();

    for (auto &param : node.params()) {
        // if we already know param annotation data exists from build_fn_type,
        // dont generate it
        if (param->annotation().type == nullptr) {
            param->annotation().accept(*this);
            if (outer->contains_local(param->id().name()) ||
                current_ctx_->contains_local(param->id().name())) {
                error(param->loc, "Parameter " + param->id().name() +
                                      " shadows existing name");
            }
        }
        param->type = param->annotation().type->clone();
        current_ctx_->insert(param->id().name(),
                             param->annotation().type.get());
    }

    current_return_types_.clear();
    for (auto &rt : node.ret_annotations()) {
        // if we already know retval annotation data exists from build_fn_type,
        // dont generate it
        if (rt->type == nullptr)
            rt->accept(*this);
        current_return_types_.push_back(rt->type.get());
    }
    in_function_ = !current_return_types_.empty();

    // body type data does NOT exist from build_fn_type, we need to generate it
    // manually here
    node.body().accept(*this);
    IType *body_type = node.body().type.get();

    if (const auto *body_t = dynamic_cast<Void *>(body_type);
        in_function_ && body_t == nullptr) {
        error(node.body().loc, "Missing return");
    }

    in_function_ = false;
    current_ctx_ = outer;
}

template <FunctionalNode T>
std::unique_ptr<Function> TypeChecker::build_fn_type(T &fnode) {
    std::vector<std::unique_ptr<IType>> param_types;
    for (auto &p : fnode.params()) {
        p->annotation().accept(*this);
        param_types.push_back(p->annotation().type->clone());
    }
    std::vector<std::unique_ptr<IType>> ret_types;
    for (auto &r : fnode.ret_annotations()) {
        r->accept(*this);
        ret_types.push_back(r->type->clone());
    }
    std::unique_ptr<Function> fn_type = Function::make(
        std::move(param_types), Tuple::make(std::move(ret_types)));
    return fn_type;
}

void TypeChecker::visit(MethodDeclNode &node) {
    auto name = node.id().name();
    std::unique_ptr<Function> fn_type = build_fn_type(node);
    const bool exists = interface_ctx_->contains_local(name);
    // if this is a non-matching redefinition of name (e.g. it was defined
    // in another eti file with a different signature), then throw an error
    if (exists && !fn_type->equals(*interface_ctx_->lookup(name)))
        [[unlikely]] {
        error(node.loc,
              std::format(
                  "Redeclaration of {} in {}.eti with different function type",
                  node.id().name(), current_eti_));
    }
    node.type = std::move(fn_type);
    // otherwise, we add it to the interface context if its not there
    if (!exists) {
        interface_ctx_->insert(name, node.type.get());
    }
}

void TypeChecker::visit(InterfaceNode &node) {
    for (const auto &decl : node.methods()) {
        decl->accept(*this);
    }
}

// =====================================================================
// Program-level checking
//
// Three phases:
//   1. Process `use` declarations to load interface (.eti) signatures.
//   2. First pass: collect all top-level names (functions + globals) into
//      the context so that mutual recursion and forward references work.
//   3. Second pass: type-check each function body and global initializer.
// =====================================================================
void TypeChecker::visit(ProgramNode &node) {
    for (auto &use : node.uses()) {
        use->accept(*this);
    }

    // First pass: register all top-level names
    for (auto &decl : node.decls()) {
        if (auto *fn = dynamic_cast<FunctionDefNode *>(decl.get())) {
            if (current_ctx_->contains_local(fn->id().name())) {
                error(fn->id().loc, "Duplicate function " + fn->id().name());
            }
            std::unique_ptr<Function> fn_type = build_fn_type(*fn);
            const auto itype = interface_ctx_->lookup(fn->id().name());
            if (itype != nullptr && !fn_type->equals(*itype)) {
                error(
                    fn->id().loc,
                    std::format(
                        "Function does not match definition defined in {}.eti",
                        fn->id().loc.get_filename()));
            }
            fn->type = std::move(fn_type);
            current_ctx_->insert(fn->id().name(), fn->type.get());
        } else if (auto *gd = dynamic_cast<GlobalDeclNode *>(decl.get())) {
            if (current_ctx_->contains_local(gd->id().name())) {
                error(gd->id().loc, "Duplicate global " + gd->id().name());
            }
            gd->accept(*this);
            current_ctx_->insert(gd->id().name(), gd->annotation().type.get());
        }
    }

    // Second pass: type-check bodies and initializers
    for (auto &decl : node.decls()) {
        if (auto *fn = dynamic_cast<FunctionDefNode *>(decl.get())) {
            fn->accept(*this);
        } else if (auto *gd = dynamic_cast<GlobalDeclNode *>(decl.get())) {
            gd->accept(*this);
            if (gd->has_init_val()) {
                IType *g_t = gd->annotation().type.get();
                IType *i_t = gd->init_val().type.get();
                if (!g_t->equals(*i_t)) {
                    error(gd->init_val().loc, "Cannot assign " +
                                                  i_t->to_string() + " to " +
                                                  g_t->to_string());
                }
            }
        }
    }
}

void TypeChecker::check(ProgramNode &program) { program.accept(*this); }

} // namespace eta
