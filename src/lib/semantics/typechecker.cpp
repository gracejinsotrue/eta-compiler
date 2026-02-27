#include "typechecker.hpp"
#include "ast.hpp"
#include <cassert>
#include <cstdint>
#include <format>
#include <variant>

namespace eta {

// =====================================================================
// Helpers
// =====================================================================

void TypeChecker::error(const location_t &loc, const std::string &msg) {
    throw SemanticError(loc, msg);
}

[[nodiscard]] Context *TypeChecker::context() { return root_ctx_.get(); }

// Visit an expression node and return its type via result_.
Type TypeChecker::check_expr(ASTNode &node) {
    node.accept(*this);
    return result_;
}

// Visit a statement node and return its statement-result type (unit or void)
// via stmt_result_.
Type TypeChecker::check_stmt(StmtNode &node) {
    node.accept(*this);
    return stmt_result_;
}

// Convert a type annotation AST node (int, bool, t[]) into a Type value.
static inline Type annotation_to_type(AnnotationNode &ann) {
    if (dynamic_cast<IntAnnotationNode *>(&ann)) {
        return Type::make_int();
    }
    if (dynamic_cast<BoolAnnotationNode *>(&ann)) {
        return Type::make_bool();
    }
    if (auto *arr = dynamic_cast<ArrayAnnotationNode *>(&ann)) {
        Type inner = annotation_to_type(arr->inner_type());
        return Type::make_array(inner);
    }
    assert(false && "Unknown annotation type");
    return Type::make_int();
}

// Recursively walk array annotations and type-check any dimension-size
// expressions (e.g. the `n` in `int[n][]`), ensuring they are int.
void TypeChecker::check_annotation_sizes(AnnotationNode &ann) {
    if (auto *arr = dynamic_cast<ArrayAnnotationNode *>(&ann)) {
        if (arr->has_size()) {
            Type sz = check_expr(arr->size());
            if (!sz.equals(Type::make_int())) {
                error(arr->size().loc, "Array size must be int");
            }
        }
        check_annotation_sizes(arr->inner_type());
    }
}

// =====================================================================
// Expression visitors
//
// Each expression visitor sets result_ to the type of the expression.
// =====================================================================

// Bare integer literal: valid only if it fits in a signed 64-bit int
// (i.e. <= INT64_MAX). The negated case (-literal) is handled specially
// in visit(UnaryExprNode) to allow -2^63.
void TypeChecker::visit(NumNode &node) {
    if (node.value() > static_cast<uint64_t>(INT64_MAX)) {
        error(node.loc, "Integer literal out of bounds");
    }
    result_ = Type::make_int();
    node.type = &result_;
}

void TypeChecker::visit(BoolNode &node) {
    result_ = Type::make_bool();
    node.type = &result_;
}

void TypeChecker::visit(CharNode &node) {
    result_ = Type::make_int();
    node.type = &result_;
}

void TypeChecker::visit(StrNode &node) {
    result_ = Type::make_array(Type::make_int());
    node.type = &result_;
}

void TypeChecker::visit(IdNode &node) {
    if (node.name() == "_") {
        result_ = Type::make_unit();
        return;
    }
    Type *t = current_ctx_->lookup(node.name());
    if (!t) {
        error(node.loc, "Name " + node.name() + " cannot be resolved");
    }
    if (t->kind == TypeKind::Function) {
        error(node.loc, node.name() + " is not a variable");
    }
    result_ = *t;
    node.type = &result_;
}

void TypeChecker::visit(BinaryExprNode &node) {
    Type lt = check_expr(node.left());
    Type rt = check_expr(node.right());

    switch (node.op()) {
    case BinOp::PLUS: {
        if (lt.equals(Type::make_int()) && rt.equals(Type::make_int())) {
            result_ = Type::make_int();
        } else if (lt.kind == TypeKind::Array && rt.kind == TypeKind::Array &&
                   lt.is_compatible(rt)) {
            result_ = Type::resolve_compatible(lt, rt);
        } else {
            if (lt.kind == TypeKind::Array || rt.kind == TypeKind::Array) {
                if (!lt.is_compatible(rt)) {
                    error(node.loc, "Cannot concatenate " + lt.to_string() +
                                        " and " + rt.to_string());
                }
            }
            error(node.loc, "Operands of + must be int or matching arrays");
        }
        break;
    }
    case BinOp::MINUS:
    case BinOp::TIMES:
    case BinOp::HIGH_MULT:
    case BinOp::DIV:
    case BinOp::MOD: {
        if (!lt.equals(Type::make_int())) {
            error(node.left().loc,
                  "Operands of " + binop_tostring(node.op()) + " must be int");
        }
        if (!rt.equals(Type::make_int())) {
            error(node.right().loc,
                  "Operands of " + binop_tostring(node.op()) + " must be int");
        }
        result_ = Type::make_int();
        break;
    }
    case BinOp::LT:
    case BinOp::LEQ:
    case BinOp::GT:
    case BinOp::GEQ: {
        if (!lt.equals(Type::make_int())) {
            error(node.left().loc,
                  "Operands of " + binop_tostring(node.op()) + " must be int");
        }
        if (!rt.equals(Type::make_int())) {
            error(node.right().loc,
                  "Operands of " + binop_tostring(node.op()) + " must be int");
        }
        result_ = Type::make_bool();
        break;
    }
    case BinOp::EQ:
    case BinOp::NEQ: {
        if (lt.equals(Type::make_int()) && rt.equals(Type::make_int())) {
            result_ = Type::make_bool();
        } else if (lt.equals(Type::make_bool()) &&
                   rt.equals(Type::make_bool())) {
            result_ = Type::make_bool();
        } else if (lt.kind == TypeKind::Array && rt.kind == TypeKind::Array &&
                   lt.is_compatible(rt)) {
            result_ = Type::make_bool();
        } else {
            error(node.right().loc,
                  "Operands of " + binop_tostring(node.op()) +
                      " must be the same type (int, bool, or array)");
        }
        break;
    }
    case BinOp::AND:
    case BinOp::OR: {
        if (!lt.equals(Type::make_bool())) {
            error(node.left().loc,
                  "Operands of " + binop_tostring(node.op()) + " must be bool");
        }
        if (!rt.equals(Type::make_bool())) {
            error(node.right().loc,
                  "Operands of " + binop_tostring(node.op()) + " must be bool");
        }
        result_ = Type::make_bool();
        break;
    }
    }
    node.type = &result_;
}

// Special-case: when the operand of UMINUS is a NumNode, we bypass the
// normal NumNode visitor (which rejects values > INT64_MAX) and instead
// allow values up to 2^63 (the absolute value of INT64_MIN). This lets
// -9223372036854775808 parse correctly as INT64_MIN while still rejecting
// bare 9223372036854775808 and -9223372036854775809.
void TypeChecker::visit(UnaryExprNode &node) {
    if (node.op() == UnOp::UMINUS) {
        if (auto *num = dynamic_cast<NumNode *>(&node.operand())) {
            constexpr uint64_t abs_int64_min =
                static_cast<uint64_t>(INT64_MAX) + 1;
            if (num->value() > abs_int64_min) {
                error(num->loc, "Integer literal out of bounds");
            }
            result_ = Type::make_int();
            num->type = &result_;
            node.type = &result_;
            return;
        }
    }

    Type t = check_expr(node.operand());
    switch (node.op()) {
    case UnOp::UMINUS:
        if (!t.equals(Type::make_int())) {
            error(node.operand().loc, "Operand of - must be int");
        }
        result_ = Type::make_int();
        break;
    case UnOp::NOT:
        if (!t.equals(Type::make_bool())) {
            error(node.operand().loc, "Operand of ! must be bool");
        }
        result_ = Type::make_bool();
        break;
    case UnOp::LENGTH:
        if (t.kind != TypeKind::Array) {
            error(node.operand().loc, "Operand of length must be an array");
        }
        result_ = Type::make_int();
        break;
    }
    node.type = &result_;
}

// Type-check a function call used as an *expression* (i.e. its return value
// is consumed). Resolves the callee from context or interface, verifies
// argument count and types, then sets result_ to the return type. For
// single-return functions the result is unwrapped from the tuple.
void TypeChecker::visit(FunctionCallNode &node) {
    Type *ft = current_ctx_->lookup(node.id().name());
    if (!ft) {
        Type *it = interface_ctx_->lookup(node.id().name());
        if (it != nullptr) {
            ft = it;
        } else {
            error(node.id().loc,
                  "Name " + node.id().name() + " cannot be resolved");
        }
    }
    if (ft->kind != TypeKind::Function) {
        error(node.id().loc, node.id().name() + " is not a function");
    }

    auto params = ft->params();
    auto ret = ft->return_type();
    assert(params && ret);

    auto &args = node.args();
    if (args.size() != params->size()) {
        error(node.loc, "Expected " + std::to_string(params->size()) +
                            " arguments, but found " +
                            std::to_string(args.size()));
    }

    for (size_t i = 0; i < args.size(); i++) {
        Type at = check_expr(*args[i]);
        if (!at.is_compatible((*params)[i])) {
            error(args[i]->loc, "Expected " + (*params)[i].to_string() +
                                    ", but found " + at.to_string());
        }
    }

    auto ret_elements = ret->elements();
    assert(ret_elements);
    if (ret_elements->size() == 1) {
        result_ = (*ret_elements)[0];
    } else if (ret_elements->size() == 0) {
        result_ = Type::make_tuple({});
    } else {
        result_ = *ret;
    }
    node.type = &result_;
}

// Array literal {e1, ..., en}. Empty literals get type any[] (compatible
// with any array type). Non-empty literals infer the element type from the
// first element and require all others to be compatible; the resolved type
// is the most concrete common type across elements (e.g. mixing any[] and
// int[] yields int[]).
void TypeChecker::visit(ArrayNode &node) {
    auto &elems = node.elements();
    if (elems.empty()) {
        result_ = Type::make_array(Type::make_any());
        node.type = &result_;
        return;
    }
    Type elem_type = check_expr(*elems[0]);
    for (size_t i = 1; i < elems.size(); i++) {
        Type t = check_expr(*elems[i]);
        if (!t.is_compatible(elem_type)) {
            error(elems[i]->loc, "Expected " + elem_type.to_string() +
                                     ", but found " + t.to_string());
        }
        elem_type = Type::resolve_compatible(elem_type, t);
    }
    result_ = Type::make_array(elem_type);
    node.type = &result_;
}

void TypeChecker::visit(SubscriptExprNode &node) {
    Type arr_t = check_expr(node.arr());
    if (arr_t.kind != TypeKind::Array) {
        error(node.arr().loc,
              "Expected an array type, but found " + arr_t.to_string());
    }
    Type idx_t = check_expr(node.index());
    if (!idx_t.equals(Type::make_int())) {
        error(node.index().loc, "Array index must be int");
    }
    result_ = *arr_t.element_type();
    node.type = &result_;
}

// =========== Annotation visitors (set result_) ===========

void TypeChecker::visit(IntAnnotationNode &) { result_ = Type::make_int(); }

void TypeChecker::visit(BoolAnnotationNode &) { result_ = Type::make_bool(); }

void TypeChecker::visit(ArrayAnnotationNode &node) {
    Type inner = annotation_to_type(node.inner_type());
    if (node.has_size()) {
        Type sz = check_expr(node.size());
        if (!sz.equals(Type::make_int())) {
            error(node.size().loc, "Array size must be int");
        }
    }
    result_ = Type::make_array(inner);
}

// =========== Lvalue visitors ===========

void TypeChecker::visit(IdLvalNode &node) {
    if (node.id().name() == "_") {
        result_ = Type::make_unit();
        return;
    }
    Type *t = current_ctx_->lookup(node.id().name());
    if (!t) {
        error(node.id().loc,
              "Name " + node.id().name() + " cannot be resolved");
    }
    if (t->kind == TypeKind::Function) {
        error(node.id().loc, node.id().name() + " is not a variable");
    }
    result_ = *t;
}

void TypeChecker::visit(SubscriptLvalNode &node) {
    Type arr_t = check_expr(node.arr());
    if (arr_t.kind != TypeKind::Array) {
        error(node.arr().loc,
              "Expected an array type, but found " + arr_t.to_string());
    }
    Type idx_t = check_expr(node.index());
    if (!idx_t.equals(Type::make_int())) {
        error(node.index().loc, "Array index must be int");
    }
    result_ = *arr_t.element_type();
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
        stmt_result_ = Type::make_unit();
        current_ctx_ = outer;
        return;
    }

    for (size_t i = 0; i < stmts.size() - 1; i++) {
        Type st = check_stmt(*stmts[i]);
        if (st.kind == TypeKind::Void) {
            error(stmts[i + 1]->loc, "Unreachable statement");
        }
    }
    stmt_result_ = check_stmt(*stmts.back());
    current_ctx_ = outer;
}

// IF / IFELSE rules: guard must be bool. Without else → unit.
// With else → lub(then_type, else_type): void only if both branches void.
void TypeChecker::visit(IfNode &node) {
    Type cond = check_expr(node.test());
    if (!cond.equals(Type::make_bool())) {
        error(node.test().loc, "Condition must be bool");
    }

    Context *outer = current_ctx_;
    current_ctx_ = current_ctx_->make_child();
    check_stmt(node.then());
    Type then_type = stmt_result_;
    current_ctx_ = outer;

    if (!node.has_else()) {
        stmt_result_ = Type::make_unit();
        return;
    }

    current_ctx_ = current_ctx_->make_child();
    check_stmt(node.or_else());
    Type else_type = stmt_result_;
    current_ctx_ = outer;

    stmt_result_ = Type::resolve_statement_type(then_type, else_type);
}

// WHILE rule: guard must be bool, always produces unit (loop may not run).
void TypeChecker::visit(WhileNode &node) {
    Type cond = check_expr(node.test());
    if (!cond.equals(Type::make_bool())) {
        error(node.test().loc, "Condition must be bool");
    }
    Context *outer = current_ctx_;
    current_ctx_ = current_ctx_->make_child();
    check_stmt(node.body());
    Type then_type = stmt_result_;
    current_ctx_ = outer;
    
    stmt_result_ = Type::make_unit();
}

// RETURN rule: number and types of returned expressions must match the
// enclosing function's declared return types. Always produces void.
void TypeChecker::visit(ReturnNode &node) {
    auto &vals = node.values();

    if (vals.size() != current_return_types_.size()) {
        error(node.loc,
              "Expected " + std::to_string(current_return_types_.size()) +
                  " return values, but found " + std::to_string(vals.size()));
    }

    for (size_t i = 0; i < vals.size(); i++) {
        Type vt = check_expr(*vals[i]);
        if (!vt.is_compatible(current_return_types_[i])) {
            error(vals[i]->loc, "Expected " +
                                    current_return_types_[i].to_string() +
                                    ", but found " + vt.to_string());
        }
    }
    stmt_result_ = Type::make_void();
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
//   Case 2 (single-assign from call): single RHS that is a function call,
//       exactly 1 LHS
//       e.g.  x:int = f()   or   _ = f()
//       The function must return exactly 1 value. Also covers discarding
//       a single return value with _.
//
//   Case 3 (simple single-assign): 1 LHS, 1 RHS (not a function call)
//       e.g.  x:int = 3+4   or   a[i] = 0   or   _ = expr
//       Spec rules: VARINIT, ASSIGN, ARRASSIGN (all subsumed by
//       MULTIASSIGN with n=1).
//
//   Case 4 (MULTIASSIGN): n LHS, n RHS expressions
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

    // -----------------------------------------------------------------
    // When the RHS is a single expression, check if it's a function call
    // so we can apply MULTIASSIGNCALL or single-assign-from-call rules.
    // -----------------------------------------------------------------
    if (rhs.size() == 1) {
        auto *call = dynamic_cast<FunctionCallNode *>(rhs[0].get());

        // =============================================================
        // Case 1: MULTIASSIGNCALL — multiple LHS, single function call
        //   e.g.  x:int, y:bool = f(args)
        // =============================================================
        if (call && lhs.size() > 1) {
            Type *ft = current_ctx_->lookup(call->id().name());
            if (!ft) {
                error(call->id().loc,
                      "Name " + call->id().name() + " cannot be resolved");
            }
            if (ft->kind != TypeKind::Function) {
                error(call->id().loc, call->id().name() + " is not a function");
            }

            auto params = ft->params();
            auto ret = ft->return_type();
            assert(params && ret);

            // Check argument count and types
            auto &args = call->args();
            if (args.size() != params->size()) {
                error(call->loc, "Expected " + std::to_string(params->size()) +
                                     " arguments, but found " +
                                     std::to_string(args.size()));
            }
            for (size_t i = 0; i < args.size(); i++) {
                Type at = check_expr(*args[i]);
                if (!at.is_compatible((*params)[i])) {
                    error(args[i]->loc, "Expected " + (*params)[i].to_string() +
                                            ", but found " + at.to_string());
                }
            }

            // Return arity must match number of LHS destinations
            auto ret_elems = ret->elements();
            assert(ret_elems);

            if (ret_elems->size() != lhs.size()) {
                error(lhs[0]->loc, "Mismatched number of values");
            }

            // New declarations go into a child scope so that IdLvalNode
            // and SubscriptLvalNode lookups resolve against the original
            // context (before this statement), not against freshly declared
            // names from earlier LHS positions in the same multi-assign.
            Context *orig = current_ctx_;
            Context *decl_ctx = current_ctx_->make_child();
            for (size_t i = 0; i < lhs.size(); i++) {
                Type expected = (*ret_elems)[i];
                if (auto *decl = dynamic_cast<DeclNode *>(lhs[i].get())) {
                    Type dt = annotation_to_type(decl->type());
                    if (!dt.is_compatible(expected)) {
                        error(decl->loc, "Expected " + expected.to_string() +
                                             ", but found " + dt.to_string());
                    }
                    if (orig->contains(decl->id().name()) ||
                        decl_ctx->contains_local(decl->id().name())) {
                        error(decl->loc,
                              "Duplicate variable " + decl->id().name());
                    }
                    check_annotation_sizes(decl->type());
                    decl_ctx->insert(decl->id().name(), dt);
                } else if (auto *idlv =
                               dynamic_cast<IdLvalNode *>(lhs[i].get())) {
                    if (idlv->id().name() == "_")
                        continue;
                    Type *vt = orig->lookup(idlv->id().name());
                    if (!vt) {
                        error(idlv->id().loc, "Name " + idlv->id().name() +
                                                  " cannot be resolved");
                    }
                    if (!vt->is_compatible(expected)) {
                        error(idlv->loc, "Expected " + expected.to_string() +
                                             ", but found " + vt->to_string());
                    }
                } else if (auto *sub = dynamic_cast<SubscriptLvalNode *>(
                               lhs[i].get())) {
                    sub->accept(*this);
                    Type lval_t = result_;
                    if (!lval_t.is_compatible(expected)) {
                        error(sub->loc, "Expected " + expected.to_string() +
                                            ", but found " +
                                            lval_t.to_string());
                    }
                }
            }
            current_ctx_ = decl_ctx;
            stmt_result_ = Type::make_unit();
            return;
        }

        // =============================================================
        // Case 2: single LHS, single function call
        //   e.g.  x:int = f()   or   x = f()   or   _ = f()
        //   Function must return exactly 1 value.
        // =============================================================
        if (lhs.size() == 1 && call) {
            Type *ft = current_ctx_->lookup(call->id().name());
            if (!ft) {
                error(call->id().loc,
                      "Name " + call->id().name() + " cannot be resolved");
            }
            if (ft->kind != TypeKind::Function) {
                error(call->id().loc, call->id().name() + " is not a function");
            }

            auto params = ft->params();
            auto ret = ft->return_type();
            assert(params && ret);

            // Check argument count and types
            auto &args = call->args();
            if (args.size() != params->size()) {
                error(call->loc, "Expected " + std::to_string(params->size()) +
                                     " arguments, but found " +
                                     std::to_string(args.size()));
            }
            for (size_t i = 0; i < args.size(); i++) {
                Type at = check_expr(*args[i]);
                if (!at.is_compatible((*params)[i])) {
                    error(args[i]->loc, "Expected " + (*params)[i].to_string() +
                                            ", but found " + at.to_string());
                }
            }

            auto ret_elems = ret->elements();
            assert(ret_elems);

            // Dispatch on destination kind
            if (auto *decl = dynamic_cast<DeclNode *>(lhs[0].get())) {
                // x:t = f()
                Type dt = annotation_to_type(decl->type());
                if (ret_elems->size() != 1) {
                    error(call->loc,
                          " inconsistent number of values to unpack, expected "
                          "1 got " +
                              std::to_string(ret_elems->size()));
                }
                if (!dt.is_compatible((*ret_elems)[0])) {
                    error(decl->loc, "Cannot assign " +
                                         (*ret_elems)[0].to_string() + " to " +
                                         dt.to_string());
                }
                if (current_ctx_->contains(decl->id().name())) {
                    error(decl->loc, "Duplicate variable " + decl->id().name());
                }
                check_annotation_sizes(decl->type());
                current_ctx_->insert(decl->id().name(), dt);
            } else if (auto *idlv = dynamic_cast<IdLvalNode *>(lhs[0].get())) {
                // x = f()  or  _ = f()
                // Arity check must happen before the _ early-return so that
                // `_ = proc()` (0 returns) and `_ = multi()` (2+ returns)
                // are correctly rejected.
                if (ret_elems->size() != 1) {
                    error(call->loc, "Mismatched number of values");
                }
                if (idlv->id().name() == "_") {
                    stmt_result_ = Type::make_unit();
                    return;
                }
                Type *vt = current_ctx_->lookup(idlv->id().name());
                if (!vt) {
                    error(idlv->id().loc,
                          "Name " + idlv->id().name() + " cannot be resolved");
                }
                if (!vt->is_compatible((*ret_elems)[0])) {
                    error(idlv->loc, "Cannot assign " +
                                         (*ret_elems)[0].to_string() + " to " +
                                         vt->to_string());
                }
            } else if (auto *sub =
                           dynamic_cast<SubscriptLvalNode *>(lhs[0].get())) {
                // a[i] = f()
                sub->accept(*this);
                Type lval_t = result_;
                if (ret_elems->size() != 1) {
                    error(call->loc,
                          " inconsistent number of values to unpack, expected "
                          "1 got " +
                              std::to_string(ret_elems->size()));
                }
                if (!lval_t.is_compatible((*ret_elems)[0])) {
                    error(sub->loc, "Cannot assign " +
                                        (*ret_elems)[0].to_string() + " to " +
                                        lval_t.to_string());
                }
            }
            stmt_result_ = Type::make_unit();
            return;
        }
    }

    // =================================================================
    // Case 3: simple single assignment (1 LHS, 1 RHS, RHS not a call)
    //   e.g.  x:int = 3+4   or   x = expr   or   a[i] = 0
    //   Covers VARINIT, ASSIGN, ARRASSIGN from the spec.
    // =================================================================
    if (rhs.size() == 1 && lhs.size() == 1) {
        if (auto *decl = dynamic_cast<DeclNode *>(lhs[0].get())) {
            // x:t = expr
            if (current_ctx_->contains(decl->id().name())) {
                error(decl->loc, "Duplicate variable " + decl->id().name());
            }
            Type dt = annotation_to_type(decl->type());
            Type rhs_t = check_expr(*rhs[0]);
            if (!dt.is_compatible(rhs_t)) {
                error(rhs[0]->loc, "Cannot assign " + rhs_t.to_string() +
                                       " to " + dt.to_string());
            }
            check_annotation_sizes(decl->type());
            current_ctx_->insert(decl->id().name(), dt);
        } else if (auto *idlv = dynamic_cast<IdLvalNode *>(lhs[0].get())) {
            // x = expr  or  _ = expr
            if (idlv->id().name() == "_") {
                check_expr(*rhs[0]);
                stmt_result_ = Type::make_unit();
                return;
            }
            Type *vt = current_ctx_->lookup(idlv->id().name());
            if (!vt) {
                error(idlv->id().loc,
                      "Name " + idlv->id().name() + " cannot be resolved");
            }
            Type rhs_t = check_expr(*rhs[0]);
            if (!vt->is_compatible(rhs_t)) {
                error(rhs[0]->loc, "Cannot assign " + rhs_t.to_string() +
                                       " to " + vt->to_string());
            }
        } else if (auto *sub =
                       dynamic_cast<SubscriptLvalNode *>(lhs[0].get())) {
            // a[i] = expr
            sub->accept(*this);
            Type lval_t = result_;
            Type rhs_t = check_expr(*rhs[0]);
            if (!lval_t.is_compatible(rhs_t)) {
                error(rhs[0]->loc, "Cannot assign " + rhs_t.to_string() +
                                       " to " + lval_t.to_string());
            }
        }
        stmt_result_ = Type::make_unit();
        return;
    }

    // =================================================================
    // Case 4: MULTIASSIGN — n LHS, n RHS expressions
    //   e.g.  x, y = y, x   or   a:int, b:int = 1, 2
    //   All RHS expressions are evaluated first, then each (dest, type)
    //   pair is checked.
    // =================================================================
    if (rhs.size() != lhs.size()) {
        location_t err_loc = rhs.empty() ? lhs[0]->loc : rhs[0]->loc;
        error(err_loc, " inconsistent number of values to unpack, expected " +
                           std::to_string(lhs.size()) + " got " +
                           std::to_string(rhs.size()));
    }

    // Evaluate all RHS types upfront (spec: "all evaluated before any
    // assignments", important for swaps like x, y = y, x)
    std::vector<Type> rhs_types;
    for (size_t i = 0; i < rhs.size(); i++) {
        rhs_types.push_back(check_expr(*rhs[i]));
    }

    // New declarations go into a child scope so that IdLvalNode and
    // SubscriptLvalNode lookups resolve against the original context
    // (before this statement), not against freshly declared names from
    // earlier LHS positions in the same multi-assign.
    Context *orig = current_ctx_;
    Context *decl_ctx = current_ctx_->make_child();
    for (size_t i = 0; i < lhs.size(); i++) {
        if (auto *decl = dynamic_cast<DeclNode *>(lhs[i].get())) {
            Type dt = annotation_to_type(decl->type());
            if (!dt.is_compatible(rhs_types[i])) {
                error(decl->loc, "Cannot assign " + rhs_types[i].to_string() +
                                     " to " + dt.to_string());
            }
            if (orig->contains(decl->id().name()) ||
                decl_ctx->contains_local(decl->id().name())) {
                error(decl->loc, "Duplicate variable " + decl->id().name());
            }
            check_annotation_sizes(decl->type());
            decl_ctx->insert(decl->id().name(), dt);
        } else if (auto *idlv = dynamic_cast<IdLvalNode *>(lhs[i].get())) {
            if (idlv->id().name() == "_")
                continue;
            Type *vt = orig->lookup(idlv->id().name());
            if (!vt) {
                error(idlv->id().loc,
                      "Name " + idlv->id().name() + " cannot be resolved");
            }
            if (!vt->is_compatible(rhs_types[i])) {
                error(lhs[i]->loc, "Cannot assign " + rhs_types[i].to_string() +
                                       " to " + vt->to_string());
            }
        } else if (auto *sub =
                       dynamic_cast<SubscriptLvalNode *>(lhs[i].get())) {
            sub->accept(*this);
            Type lval_t = result_;
            if (!lval_t.is_compatible(rhs_types[i])) {
                error(sub->loc, "Cannot assign " + rhs_types[i].to_string() +
                                    " to " + lval_t.to_string());
            }
        }
    }
    current_ctx_ = decl_ctx;
    stmt_result_ = Type::make_unit();
}

// PRCALL rule: a standalone call statement. Only procedures (functions
// with empty return type) are allowed here; calling a function that
// returns values as a bare statement is an error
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
    auto ret = ft->return_type();
    assert(params && ret);

    auto ret_elems = ret->elements();
    assert(ret_elems);
    if (!ret_elems->empty()) {
        error(call.id().loc, call.id().name() + " is not a procedure");
    }

    auto &args = call.args();
    if (args.size() != params->size()) {
        error(call.loc, "Expected " + std::to_string(params->size()) +
                            " arguments, but found " +
                            std::to_string(args.size()));
    }
    for (size_t i = 0; i < args.size(); i++) {
        Type at = check_expr(*args[i]);
        if (!at.is_compatible((*params)[i])) {
            error(args[i]->loc, "Expected " + (*params)[i].to_string() +
                                    ", but found " + at.to_string());
        }
    }
    stmt_result_ = Type::make_unit();
}

// VARDECL / ARRAYDECL rule: bare declaration without initialization
// (e.g. `x:int` or `a:int[n][]`). Inserts the variable into the context.
void TypeChecker::visit(DeclNode &node) {
    if (current_ctx_->contains(node.id().name())) {
        error(node.loc, "Duplicate variable " + node.id().name());
    }
    Type t = annotation_to_type(node.type());
    check_annotation_sizes(node.type());
    current_ctx_->insert(node.id().name(), t);
    stmt_result_ = Type::make_unit();
}

// Global variable declaration (at top level, outside any function).
// May optionally have an initializer (restricted to literals by the spec).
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
        if (!it.is_compatible(t)) {
            error(init.loc,
                  "Cannot assign " + it.to_string() + " to " + t.to_string());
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
        // Should be "contains" to check interface file
        if (outer->contains(param->id().name()) ||
            current_ctx_->contains(param->id().name())) {
            error(param->loc,
                  "Parameter " + param->id().name() + " shadows existing name");
        }
        Type pt = annotation_to_type(param->type());
        current_ctx_->insert(param->id().name(), pt);
    }

    current_return_types_.clear();
    for (auto &rt : node.ret_types()) {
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

// Build a Type::Function from a FunctionDefNode or MethodDeclNode by
// extracting parameter and return type annotations.
// clang-format off
template <typename T>
requires requires(T t) {
    { t.params() } -> std::same_as<std::vector<std::unique_ptr<DeclNode>> &>;
    { t.ret_types() } -> std::same_as<std::vector<std::unique_ptr<AnnotationNode>> &>;
}
static inline Type build_fn_type(T &fnode) {
    std::vector<Type> param_types;
    for (auto &p : fnode.params()) {
        param_types.push_back(annotation_to_type(p->type()));
    }
    std::vector<Type> ret_types;
    for (auto &r : fnode.ret_types()) {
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
              std::format(
                  "Redeclaration of {} in {}.eti with different function type",
                  node.id().name(), current_eti_));
    }

    // otherwise, we add it to the interface context if its not there
    if (!exists) {
        interface_ctx_->insert(name, fn_type);
        interface_origins_[name] = current_eti_;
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
            Type fn_type = build_fn_type(*fn);
            const auto itype = interface_ctx_->lookup(fn->id().name());
            if (itype != nullptr && !fn_type.equals(*itype)) {
                error(
                    fn->id().loc,
                    std::format(
                        "Function does not match definition defined in {}.eti",
                        interface_origins_[fn->id().name()]));
            }
            current_ctx_->insert(fn->id().name(), fn_type);
        } else if (auto *gd = dynamic_cast<GlobalDeclNode *>(decl.get())) {
            // "contains" instead of "contains_local" to check against 
            // interface file global function declarations
            if (current_ctx_->contains(gd->id().name())) {
                error(gd->id().loc, "Duplicate global " + gd->id().name());
            }
            Type gt = annotation_to_type(gd->annotation());
            current_ctx_->insert(gd->id().name(), gt);
        }
    }

    // Second pass: type-check bodies and initializers
    for (auto &decl : node.decls()) {
        if (auto *fn = dynamic_cast<FunctionDefNode *>(decl.get())) {
            fn->accept(*this);
        } else if (auto *gd = dynamic_cast<GlobalDeclNode *>(decl.get())) {
            if (gd->has_init_val()) {
                Type gt = annotation_to_type(gd->annotation());
                Type it = check_expr(gd->init_val());
                if (!it.is_compatible(gt)) {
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
