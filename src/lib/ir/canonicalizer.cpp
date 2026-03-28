#include "canonicalizer.hpp"
#include "node_factory.hpp"
#include "backend-utils/fresh_gen.hpp"

using namespace eta::ir::node_factory;

namespace eta::ir {

    std::unique_ptr<CompUnit> Canonicalizer::canonicalize(CompUnit& root) {
        std::unique_ptr<CompUnit> new_root = std::make_unique<CompUnit>(root.name());
        new_root->constants() = root.constants(); //deep copy
        new_root->data() = root.data(); //deep copy

        for (auto& [og_name, old_decl] : root.functions()){
            std::vector<std::unique_ptr<Stmt>> lowered_stmts = lower_function(old_decl->body());
            auto sseq = std::make_unique<SSeq>(std::move(lowered_stmts));
            auto new_decl = std::make_unique<FuncDecl>(old_decl->name(), std::move(sseq));
            new_root->functions().emplace(og_name, std::move(new_decl));
        }

        return new_root;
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
        auto name_lowered = lower_expr(node.target()); // e0
        auto stmts = std::move(name_lowered.stmts);

        std::vector<std::unique_ptr<Expr>> new_args; // e1..en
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

        for(auto &arg : node.args()){
            unroll(*arg);
        }

        stmts.push_back(scall(node.nrets(), std::move(name_lowered.expr), std::move(new_args)));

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

    /** TODO: There are rooms for optimizing moves if we know e1 and e2 commutes. */
    void Canonicalizer::visit(Move &node) {
        auto subdest = lower_expr(node.dest());
        auto subsrc = lower_expr(node.source()); 

        if (auto* temp_node = dynamic_cast<Temp*>(subdest.expr.get())) {
            auto stmts = std::move(subdest.stmts);
            stmts.insert(stmts.end(), 
                        std::make_move_iterator(subsrc.stmts.begin()), 
                        std::make_move_iterator(subsrc.stmts.end()));
            
            stmts.push_back(mov(temp(temp_node->name()), std::move(subsrc.expr)));
            result_ = Result{std::move(stmts), nullptr};

        } else if (auto* mem_node = dynamic_cast<Mem*>(subdest.expr.get())) {
            if(subsrc.stmts.empty()){ 
                auto stmts = std::move(subdest.stmts);
                stmts.push_back(mov(std::move(subdest.expr), std::move(subsrc.expr)));
                result_ = Result{std::move(stmts), nullptr};
            } else { 
                auto stmts = std::move(subdest.stmts);
                std::string t = VarGen::make_temp();
                stmts.push_back(mov(temp(t), std::move(mem_node->expr_ptr()))); 
                
                stmts.insert(stmts.end(),
                            std::make_move_iterator(subsrc.stmts.begin()), 
                            std::make_move_iterator(subsrc.stmts.end()));

                stmts.push_back(mov(mem(temp(t)), std::move(subsrc.expr)));
                result_ = Result{std::move(stmts), nullptr};
            }
        } else {
            throw std::runtime_error("Move destination must be Temp or Mem: " + node.to_string());
        }
    }

    void Canonicalizer::visit(Return2 &node) {
        std::vector<std::unique_ptr<Stmt>> final_stmts;
        std::vector<std::unique_ptr<Expr>> clean_exprs;

        for (auto& expr : node.exprs()) {
            auto sub = lower_expr(*expr);
            final_stmts.insert(final_stmts.end(), 
                            std::make_move_iterator(sub.stmts.begin()), 
                            std::make_move_iterator(sub.stmts.end()));
            clean_exprs.push_back(std::move(sub.expr));
        }

        final_stmts.push_back(return_(std::move(clean_exprs)));
        result_ = Result{std::move(final_stmts), nullptr};
    }


    //TODO: support different ops.
    void Canonicalizer::visit(BinOp &node) {
        if(is_commutative(node.left()) && is_commutative(node.right())){
            auto sub_left = lower_expr(node.left());
            auto sub_right = lower_expr(node.right());
            auto stmts = std::move(sub_left.stmts);
            stmts.insert(
                stmts.end(), 
                std::make_move_iterator(sub_right.stmts.begin()), 
                std::make_move_iterator(sub_right.stmts.end())
            );
            result_ = Result{std::move(stmts), binop(node.op_type(), std::move(sub_left.expr), std::move(sub_right.expr))};
            return;
        } else {
            auto sub_left = lower_expr(node.left());
            auto sub_right = lower_expr(node.right());
            auto stmts = std::move(sub_left.stmts);
            std::string t = VarGen::make_temp();
            stmts.push_back(mov(temp(t), std::move(sub_left.expr)));
            stmts.insert(
                stmts.end(), 
                std::make_move_iterator(sub_right.stmts.begin()), 
                std::make_move_iterator(sub_right.stmts.end())
            );
            result_ = Result{std::move(stmts), binop(node.op_type(), temp(t), std::move(sub_right.expr))};
        }
    };

    //Not used:
    void Canonicalizer::visit(Return &node) { throw std::runtime_error("Lowering Return unimplemented"); };
    void Canonicalizer::visit(SCall &node) { throw std::runtime_error("Lowering SCall unimplemented"); };
    void Canonicalizer::visit(FuncDecl &node) { throw std::runtime_error("Lowering FuncDecl unimplemented"); };
    void Canonicalizer::visit(Data &node) { throw std::runtime_error("Lowering Data unimplemented"); };
    void Canonicalizer::visit(CompUnit &node) { throw std::runtime_error("Lowering CompUnit unimplemented"); };
}