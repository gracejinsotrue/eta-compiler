#include "canonicalizer.hpp"
#include "builder.hpp"
#include "backend-utils/fresh_gen.hpp"

using namespace eta::ir::builder;

namespace eta::ir {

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


    void Canonicalizer::visit(Label& node) {
        std::vector<std::unique_ptr<Stmt>> stmts;
        stmts.push_back(label(node.name()));
        result_ = Result{std::move(stmts), nullptr};
    }


    void Canonicalizer::visit(ExpStmt& node) {
        auto subexpr = lower_expr(node.expr());
        result_ = Result{std::move(subexpr.stmts), nullptr};
    }

    void Canonicalizer::visit(SSeq& node) {
        std::vector<std::unique_ptr<Stmt>> stmts;
        
        for (auto& stmt : node.stmts()) {
            auto substmt = lower_stmt(*stmt);
            stmts.insert(
                stmts.end(), 
                std::make_move_iterator(substmt.stmts.begin()), 
                std::make_move_iterator(substmt.stmts.end())
            );
        }
        
        // Return the flattened list of statements
        result_ = Result{std::move(stmts), nullptr};
    }

    void Canonicalizer::visit(Move &node) {
        auto subsrc = lower_expr(node.source()); //s2;e2
        auto& dest = node.dest();
        if(dynamic_cast<Mem*>(&dest)){
            if(subsrc.stmts.empty()){ //move-naive
                auto subdest = lower_expr(dest);
                auto stmts = std::move(subdest.stmts);
                stmts.push_back(mov(mem(std::move(subdest.expr)), std::move(subsrc.expr)));
                result_ = Result{std::move(stmts), nullptr};
                return;
            } else { //general
                auto subdest = lower_expr(dest); //s1;e1
                auto stmts = std::move(subdest.stmts);
                std::string t = VarGen::make_temp();
                stmts.push_back(mov(temp(t), std::move(subdest.expr)));
                stmts.insert(
                    stmts.end(),
                    std::make_move_iterator(subsrc.stmts.begin()), 
                    std::make_move_iterator(subsrc.stmts.end())
                );
                stmts.push_back(mov(mem(temp(t)), std::move(subsrc.expr)));
                result_ = Result{std::move(stmts), nullptr};
                return;
            }
        } else if (auto* dest_ptr = dynamic_cast<Temp*>(&dest)){
            auto stmts = std::move(subsrc.stmts);
            stmts.push_back(mov(temp(dest_ptr->name()), std::move(subsrc.expr)));
            result_ = Result{std::move(stmts), nullptr};
            return;
        } else {
            throw std::runtime_error("Move node containis illegal dest/source expression type: " 
                + node.to_string()
            );
        }
    };


    void Canonicalizer::visit(Return2 &node) {
        std::vector<std::unique_ptr<Expr>> copies;

        for (auto& expr : node.exprs()) {
            auto sub = lower_expr(*expr);
            copies.push_back(std::move(sub.expr));
        }

        std::vector<std::unique_ptr<Stmt>> stmts;
        stmts.push_back(return_(std::move(copies)));

        result_ = Result{std::move(stmts), nullptr};
    }


    void Canonicalizer::visit(BinOp &node) {};
    void Canonicalizer::visit(Return &node) {};
    void Canonicalizer::visit(SCall &node) {};
    void Canonicalizer::visit(FuncDecl &node) {};
    void Canonicalizer::visit(Data &node) {};
    void Canonicalizer::visit(CompUnit &node) {};
}