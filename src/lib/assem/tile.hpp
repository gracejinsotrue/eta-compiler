#pragma once

#include "ir/ir.hpp"
#include "assembly.hpp"
#include <concepts>
#include <vector>
#include <functional>

namespace eta::codegen {

struct TileResult {
    std::vector<Instruction> instrs;
    std::optional<std::string> result_reg = std::nullopt;
    std::vector<ir::Expr*> open_leaves;  // exprs still needing tiling
};

// A tile for Stmt-rooted patterns (Move, CJump, SCall, ...)
struct StmtTile {
    int cost;
    std::string name; // for debugging
    std::function<std::optional<TileResult>(ir::Stmt&)> try_match;
};

// A tile for Expr-rooted patterns (used when an expr appears as a value)
struct ExprTile {
    int cost;
    std::string name;
    std::function<std::optional<TileResult>(ir::Expr&)> try_match;
};


// Matchers.
// Each function, which we call "matcher", returns a lambda.
// Matcher returns true if an IR Node n can be down casted
// into a subclass IR node. As a side effect, it places the
// pointer to that IR node inside the given argument `ir::Expr*& out`.
// Otherwise, it returns false.

inline auto expr(ir::Expr*& out) {
    return [&out](ir::Node* n) -> bool {
        if (auto* e = as<ir::Expr>(n)) { out = e; return true; }
        return false;
    };
};


inline auto temp(ir::Temp*& out) {
    return [&out](ir::Node* n) -> bool {
        if (auto* t = as<ir::Temp>(n)) { out = t; return true; }
        return false;
    };
};

// Matches a Const and binds it
inline auto const_(ir::Const*& out) {
    return [&out](ir::Node* n) -> bool {
        if (auto* c = as<ir::Const>(n)) { out = c; return true; }
        return false;
    };
};

inline auto name(ir::Name*& out){
    return [&out](ir::Node* n) -> bool {
        if(auto* t = as<ir::Name>(n)) { out = t; return true; }
        return false;
    };
};

// Some IR nodes can have complex subtrees.
// Therefore, the matcher takes in other matchers for the subtrees.

// Matches a Mem(expr_matcher)
template<typename E>
inline auto mem(E expr_match) {
    return [expr_match](ir::Node* n) -> bool {
        if (auto* m = as<ir::Mem>(n)) {
            return expr_match(&m->expr());
        }
        return false;
    };
};

// Matches a BinOp(op, left_matcher, right_matcher)
template<typename L, typename R>
inline auto binop(ir::OpType op, L left_match, R right_match) {
    return [op, left_match, right_match](ir::Node* n) -> bool {
        if (auto* b = as<ir::BinOp>(n)) {
            return b->op_type() == op && left_match(&b->left()) && right_match(&b->right());
        }
        return false;
    };
};

// Matches a Move(dest_matcher, src_matcher)
template<typename D, typename S>
inline auto move(D dest_match, S src_match) {
    return [dest_match, src_match](ir::Node* n) -> bool {
        if (auto* m = as<ir::Move>(n)) {
            return dest_match(&m->dest()) && src_match(&m->source());
        }
        return false;
    };
};

template<typename E>
inline auto jump(E expr_match) {
    return [expr_match](ir::Node* n) -> bool {
        if(auto* jmp = as<ir::Jump>(n)){
            return expr_match(&jmp->label_dest());
        }
        return false;
    };
};


/* Matches `root`*/
template<typename M>
inline bool match(ir::Node* root, M matcher) {
    return matcher(root);
};

}