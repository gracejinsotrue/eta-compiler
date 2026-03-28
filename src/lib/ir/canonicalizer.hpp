#include "visitor.hpp"
#include "ir.hpp"
#include "node_factory.hpp"
#include "context.hpp"
#include <memory>
#include <vector>
#include <unordered_map>

using namespace eta::ir::node_factory;

namespace eta::ir {

// s; e (s = sequence of lowered IR statements, e = lowered IR expression)
struct Result {
    std::vector<std::unique_ptr<Stmt>> stmts;
    std::unique_ptr<Expr> expr;
};

class Canonicalizer : public Visitor {
private:
    Result result_;

    // ------------------------------------------
    // Helpers
    // ------------------------------------------

    /* Returns a Result (.;e) */
    Result make_expr(std::unique_ptr<Expr> e) {
        return Result{{}, std::move(e)};
    }

    /* Returns ss';e' where a = (s;.) and b = (s';e') 
     * Discards a's subexpression.
    */
    Result combine(Result a, Result b) {
        std::vector<std::unique_ptr<Stmt>> stmts;
        stmts.reserve(a.stmts.size() + b.stmts.size());

        stmts.insert(stmts.end(),
                    std::make_move_iterator(a.stmts.begin()),
                    std::make_move_iterator(a.stmts.end()));

        stmts.insert(stmts.end(),
                    std::make_move_iterator(b.stmts.begin()),
                    std::make_move_iterator(b.stmts.end()));

        return Result{std::move(stmts), std::move(b.expr)};
    }


    Result lower_expr(Expr &e) {
        e.accept(*this);
        return std::move(result_);
    }

    Result lower_stmt(Stmt &s){
        s.accept(*this);
        return std::move(result_);
    }

    bool is_commutative(const Expr& e) {
        return dynamic_cast<const Const*>(&e) ||
            dynamic_cast<const Name*>(&e) ||
            dynamic_cast<const Temp*>(&e);
    };

    std::vector<std::unique_ptr<Stmt>> lower_function(Stmt& function_body) {
        function_body.accept(*this);
        return std::move(result_.stmts);
    }


public:
    Canonicalizer() = default;

    /**
     * Constructs a canonical IR tree.
     * Canonical IR has no ESeq nodes and all CALL expressions are moved to the top level.
     * Creates copies of IR nodes from high-IR.
     * Does not do reordering / basic block thingy.
     */
    std::unique_ptr<CompUnit> canonicalize(CompUnit& root);

    void visit(Const &node) override;
    void visit(Temp &node) override;
    void visit(Mem &node) override;
    void visit(Name &node) override;
    void visit(BinOp &node) override;
    void visit(ESeq &node) override;
    void visit(ECall &node) override;
    void visit(ExpStmt &node) override;
    void visit(Move &node) override;
    void visit(CJump &node) override;
    void visit(Jump &node) override;
    void visit(Label &node) override;
    void visit(Return &node) override;
    void visit(Return2 &node) override;
    void visit(SSeq &node) override;
    void visit(SCall &node) override;
    void visit(FuncDecl &node) override;
    void visit(Data &node) override;
    void visit(CompUnit &node) override;
};

} // namespace eta::ir