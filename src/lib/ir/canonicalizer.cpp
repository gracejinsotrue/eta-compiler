#include "canonicalizer.hpp"
#include "builder.hpp"
#include "backend-utils/fresh_gen.hpp"

using namespace eta::ir::builder;

namespace eta::ir {
    Canonicalizer::Canonicalizer() {};

    void Canonicalizer::visit(CompUnit& node){

    }

    void Canonicalizer::visit(Const& node) {
        result_ = make_expr(const_(node.value()));
    }

    void Canonicalizer::visit(Name& node){
        result_ = make_expr(name(node.name()));
    }

    void Canonicalizer::visit(Temp& node){
        result_ = make_expr(temp(node.name()));
    }

    void Canonicalizer::visit(Mem& node){
        auto subexpr = lower_expr(node.expr());
        result_ = Result{
            std::move(subexpr.stmts), 
            mem(std::move(subexpr.expr))
        };
    }

    void Canonicalizer::visit(Jump& node) {
        auto subexpr = lower_expr(node.label_dest()); 
        std::vector<std::unique_ptr<Stmt>> stmts = std::move(subexpr.stmts);
        stmts.push_back(jump(std::move(subexpr.expr)));
        result_ = Result{std::move(stmts), nullptr};
    }

    void Canonicalizer::visit(CJump& node){
        auto subexpr = lower_expr(node.test());
        std::vector<std::unique_ptr<Stmt>> stmts = std::move(subexpr.stmts);
        stmts.push_back(cjump(std::move(subexpr.expr), node.label_t(), node.label_f()));
        result_ = Result{std::move(stmts), nullptr};
    }

    void Canonicalizer::visit(ESeq& node){
        auto substmt = lower_stmt(node.stmt());
        auto subexpr = lower_expr(node.expr()); 
        result_ = combine(std::move(substmt), std::move(subexpr));
    }

    void Canonicalizer::visit(ECall& node){
        std::vector<std::unique_ptr<Stmt>> stmts;
        std::vector<std::unique_ptr<Expr>> new_args;

        auto unroll = [&](Expr& e){
            auto subexpr = lower_expr(e);
            stmts.insert(
                stmts.end(), 
                std::make_move_iterator(subexpr.stmts.begin()), 
                std::make_move_iterator(subexpr.stmts.end())
            );
            std::string tmp = VarGen::make_temp();
            stmts.push_back(mov(temp(tmp), std::move(subexpr.expr)));
            new_args.push_back(temp(tmp));
        };

        unroll(node.target());
        for(auto &arg : node.args()){
            unroll(*arg);
        }

        auto new_target = std::move(new_args.front());
        new_args.erase(new_args.begin());

        stmts.push_back(scall(node.nrets(), std::move(new_target), std::move(new_args)));

        result_ = Result{std::move(stmts), temp("_RV1")};
    }
}